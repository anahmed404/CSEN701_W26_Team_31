#include "web_server.h"
#include "web_page.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <lwip/err.h>
#include <lwip/ip_addr.h>
#include <lwip/pbuf.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lwip/tcp.h"
#include "mbedtls/sha1.h"
#include "mbedtls/base64.h"

static struct tcp_pcb *ws_client = NULL;
static volatile bool shoot_requested = false;
static volatile bool code_received = false;
static volatile int received_4_digit_code = 0;
// initializations

void handle_websocket_handhsake(struct tcp_pcb *tpcb, const char *request){
    char *start_security_key_ptr = strstr(request, "Sec-WebSocket-Key: ");
    if (start_security_key_ptr != NULL) {
        start_security_key_ptr += strlen("Sec-WebSocket-Key: ");
    } else{
        return;
    }

    char client_key[32];
    if (sscanf(start_security_key_ptr, "%31[^\r\n]", client_key) != 1) {
        return;
    }
    
    char server_key[128];
    snprintf(server_key, sizeof(server_key), "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", client_key);

    unsigned char sha1_key[20];
    mbedtls_sha1((const unsigned char *)server_key, strlen(server_key), sha1_key);

    unsigned char encoded_key[64];
    size_t encoded_len = 0;
    mbedtls_base64_encode(encoded_key, sizeof(encoded_key), &encoded_len, sha1_key, 20);
    encoded_key[encoded_len] = '\0';

    char response[256];
    int resp_len = snprintf(response, sizeof(response),
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n\r\n",
        encoded_key);

    tcp_write(tpcb, response, resp_len, TCP_WRITE_FLAG_COPY);
    tcp_output(tpcb);

    if (ws_client != NULL && ws_client != tpcb) {
        tcp_arg(ws_client, NULL);
        tcp_close(ws_client);
    }
    ws_client = tpcb;
}

static bool decode_ws_frame(const uint8_t *raw, u16_t raw_len, char *out_msg, size_t max_len, bool *is_close) {
    *is_close = false;
    if (raw_len < 2) return false;

    uint8_t opcode = raw[0] & 0x0F;
    if (opcode == 0x8) {
        *is_close = true;
        return false; // Client sent a WebSocket Close frame
    }

    bool is_masked = (raw[1] & 0x80) != 0;
    uint8_t payload_len = raw[1] & 0x7F;
    if (!is_masked || payload_len >= 126) return false; // Expect masked short text frames
    if (raw_len < 6 + payload_len) return false;

    const uint8_t *mask = &raw[2];
    const uint8_t *data = &raw[6];

    size_t copy_len = (payload_len < max_len - 1) ? payload_len : max_len - 1;
    for (size_t i = 0; i < copy_len; i++) {
        out_msg[i] = (char)(data[i] ^ mask[i % 4]);
    }
    out_msg[copy_len] = '\0';
    return true;
}


static err_t on_data_received(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err){
    if(err!=ERR_OK || tpcb==NULL) return ERR_VAL;

    if(p == NULL){
        if(tpcb == ws_client) ws_client = NULL;
        tcp_close(tpcb);
        return ERR_OK;
    }

    tcp_recved(tpcb, p->tot_len);

    if(tpcb == ws_client){
        uint8_t raw[128];
        u16_t raw_len = (p->tot_len < sizeof(raw)) ? p->tot_len : sizeof(raw);
        pbuf_copy_partial(p, raw, raw_len, 0);

        char msg[128];
        bool is_close = false;
        if (decode_ws_frame(raw, raw_len, msg, sizeof(msg), &is_close)) {
            if (strcmp(msg, "SHOOT") == 0) {
                shoot_requested = true;
            } else if (strncmp(msg, "CODE:", 5) == 0) {
                received_4_digit_code = atoi(msg + 5);
                code_received = true;
            }
        } else if (is_close) {
            ws_client = NULL;
            tcp_close(tpcb);
        }
        pbuf_free(p);
        return ERR_OK;
    }

    char buf[1024];
    u16_t len = (p->tot_len < sizeof(buf) - 1) ? p->tot_len : sizeof(buf) - 1; pbuf_copy_partial(p, buf, len, 0);
    buf[len] = '\0';
    if(strstr(buf, "Upgrade: websocket") != NULL){
        handle_websocket_handhsake(tpcb, buf);
    }
    else{
        size_t html_len = sizeof(INDEX_HTML) - 1;
        char header[128];
        int hlen = snprintf(header, sizeof(header),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "Content-Length: %zu\r\n"
            "Connection: close\r\n\r\n",
            html_len);
        tcp_write(tpcb, header, hlen, TCP_WRITE_FLAG_COPY);
        tcp_write(tpcb, INDEX_HTML, html_len, 0);
        tcp_output(tpcb);
        tcp_close(tpcb);
    }

    pbuf_free(p);
    return ERR_OK;
}    

static void on_client_error(void *arg, err_t err){
    printf("Client error: %d\n", err);
    if ((struct tcp_pcb *)arg == ws_client) {
        ws_client = NULL;
    }
}

static err_t on_client_connect(void *arg, struct tcp_pcb *new_pcb, err_t err){
    if(err!=ERR_OK || new_pcb==NULL) return ERR_VAL;

    tcp_arg(new_pcb, new_pcb);
    tcp_recv(new_pcb, on_data_received);
    tcp_err(new_pcb, on_client_error);

    return ERR_OK;
}

const char *web_server_get_ip(void) {
    if (netif_default != NULL) {
        return ip4addr_ntoa(netif_ip4_addr(netif_default));
    }
    return "0.0.0.0";
}

bool init_web_server(const char *ssid, const char *password) {
    if(cyw43_arch_init()){
        printf("Failed to initialize CYW43\n");
        return false;
    }

    // uint32_t auth = (password && password[0] != '\0') ? CYW43_AUTH_WPA2_AES_PSK : CYW43_AUTH_OPEN;
    // cyw43_arch_enable_ap_mode(ssid ,password, auth);

    // printf("Access point started. SSID: %s\n", ssid);
    // printf("IP: 192.168.4.1\n");

    cyw43_arch_enable_sta_mode();
    printf("Connecting to wifi: %s\n", ssid);
    if(cyw43_arch_wifi_connect_timeout_ms(ssid, password, CYW43_AUTH_WPA2_AES_PSK, 30000)){
        printf("Failed to connect to wifi\n");
        return false;
    }
    printf("Connected to wifi. IP: %s\n", web_server_get_ip());

    cyw43_arch_lwip_begin();
    struct tcp_pcb *server_pcb = tcp_new();
    if(server_pcb == NULL){
        cyw43_arch_lwip_end();
        printf("Couldn't allocate tcp socket\n");
        return false;
    }

    err_t err = tcp_bind(server_pcb, IP_ADDR_ANY, 80);
    if(err!=ERR_OK){
        printf("Couldn't bind to port 80\n");
        tcp_close(server_pcb);
        cyw43_arch_lwip_end();
        return false;
    }

    server_pcb = tcp_listen(server_pcb);
    if(!server_pcb) {
        cyw43_arch_lwip_end();
        return false;
    }

    tcp_accept(server_pcb, on_client_connect);
    cyw43_arch_lwip_end();

    return true;
}

// Outgoing from server to client

static void send_ws_data(const char *text){
    if(!text) return;

    size_t len = strlen(text);
    if(len > 125) return;

    uint8_t frame[128];
    frame[0] = 0x81;          // FIN + Text opcode
    frame[1] = (uint8_t)len;  // Unmasked payload length
    memcpy(&frame[2], text, len);

    cyw43_arch_lwip_begin();
    if (ws_client != NULL) {
        if (tcp_write(ws_client, frame, (u16_t)(len + 2), TCP_WRITE_FLAG_COPY) == ERR_OK) {
            tcp_output(ws_client);
        }
    }
    cyw43_arch_lwip_end();
}

void web_server_send_angle(float angle){  // angle set by potentiometer

    char json_buffer[64];
    const char *json_data = "{\"type\":\"angle\",\"value\":%.1f}";
    snprintf(json_buffer, sizeof(json_buffer), json_data, angle);
    send_ws_data(json_buffer);
}


void web_server_send_tunnel_info(int tunnel, float distance_cm){

    char json_buffer[64];
    const char *json_data = "{\"type\":\"tunnel\",\"tun_num\":%i,\"dist\":%.1f}";
    snprintf(json_buffer, sizeof(json_buffer), json_data, tunnel, distance_cm);
    send_ws_data(json_buffer);
}

void web_server_send_hit_updates(int current, int target){
    char json_buffer[64];
    int remaining = (target - current) >= 0 ? (target - current) : 0;
    const char *json_data = "{\"type\":\"hits\",\"current\":%i,\"target\":%i,\"remaining\":%i}";
    snprintf(json_buffer, sizeof(json_buffer), json_data, current, target, remaining);
    send_ws_data(json_buffer);
}

// incoming from client to server

bool web_server_is_shoot_requested(void) {
    cyw43_arch_lwip_begin();
    bool requested = shoot_requested;
    shoot_requested = false; // Clear so it only triggers once per click
    cyw43_arch_lwip_end();
    return requested;
}

int web_server_get_4_digit_code(void) {
    cyw43_arch_lwip_begin();
    int code = -1;
    if (code_received) {
        code_received = false; // Clear so main.c only processes it once
        code = received_4_digit_code;
    }
    cyw43_arch_lwip_end();
    return code;
}
