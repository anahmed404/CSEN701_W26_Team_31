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

typedef struct {
    struct tcp_pcb *pcb;
    const char *data;
    size_t len;
    size_t sent;
} conn_ctx_t;

static struct tcp_pcb *ws_client = NULL;
static conn_ctx_t *ws_ctx = NULL;
#if defined(PICO_CYW43_ARCH_FREERTOS) && PICO_CYW43_ARCH_FREERTOS
static QueueHandle_t ws_rx_queue = NULL;

void web_server_set_rx_queue(QueueHandle_t rx_queue) {
    cyw43_arch_lwip_begin();
    ws_rx_queue = rx_queue;
    cyw43_arch_lwip_end();
}
#endif
static volatile bool shoot_requested = false;
static volatile bool code_received = false;
static volatile int received_4_digit_code = 0;
static volatile web_motor_cmd_t motor_cmd = WEB_MOTOR_STOP;

static void dispatch_rx_event(web_rx_event_type_t type, int code, web_motor_cmd_t mcmd) {
#if defined(PICO_CYW43_ARCH_FREERTOS) && PICO_CYW43_ARCH_FREERTOS
    if (ws_rx_queue != NULL) {
        web_rx_event_t evt = {
            .type = type,
            .code = code,
            .motor_cmd = mcmd
        };
        // Non-blocking send from lwIP TCPIP thread so networking never stalls.
        (void)xQueueSend(ws_rx_queue, &evt, 0);
        return;
    }
#endif
    switch (type) {
        case WEB_EVT_SHOOT:
            shoot_requested = true;
            break;
        case WEB_EVT_CODE:
            received_4_digit_code = code;
            code_received = true;
            break;
        case WEB_EVT_MOTOR_CMD:
            motor_cmd = mcmd;
            break;
        default:
            break;
    }
}

static void close_conn(struct tcp_pcb *tpcb, conn_ctx_t *ctx) {
    if (tpcb != NULL) {
        tcp_arg(tpcb, NULL);
        tcp_recv(tpcb, NULL);
        tcp_sent(tpcb, NULL);
        tcp_err(tpcb, NULL);
        if (tpcb == ws_client) {
            ws_client = NULL;
            ws_ctx = NULL;
            dispatch_rx_event(WEB_EVT_MOTOR_CMD, 0, WEB_MOTOR_STOP);
        }
        tcp_close(tpcb);
    }
    free(ctx);
}
// initializations

void handle_websocket_handhsake(struct tcp_pcb *tpcb, conn_ctx_t *ctx, const char *request){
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
        close_conn(ws_client, ws_ctx);
    }
    ws_client = tpcb;
    ws_ctx = ctx;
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


static void http_send_more(struct tcp_pcb *tpcb, conn_ctx_t *ctx) {
    while (ctx->sent < ctx->len) {
        u16_t avail = tcp_sndbuf(tpcb);
        if (avail == 0) {
            break;
        }
        size_t rem = ctx->len - ctx->sent;
        u16_t chunk = (rem < avail) ? (u16_t)rem : avail;
        if (chunk > 1460) {
            chunk = 1460;
        }
        err_t werr = tcp_write(tpcb, ctx->data + ctx->sent, chunk, 0);
        if (werr == ERR_MEM) {
            break;
        }
        if (werr != ERR_OK) {
            close_conn(tpcb, ctx);
            return;
        }
        ctx->sent += chunk;
    }
    tcp_output(tpcb);
    if (ctx->sent >= ctx->len) {
        close_conn(tpcb, ctx);
    }
}

static err_t on_http_sent(void *arg, struct tcp_pcb *tpcb, u16_t len) {
    (void)len;
    conn_ctx_t *ctx = (conn_ctx_t *)arg;
    if (ctx != NULL && ctx->data != NULL) {
        http_send_more(tpcb, ctx);
    }
    return ERR_OK;
}

static err_t on_data_received(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err){
    conn_ctx_t *ctx = (conn_ctx_t *)arg;
    if(err!=ERR_OK || tpcb==NULL) return ERR_VAL;

    if(p == NULL){
        close_conn(tpcb, ctx);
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
                dispatch_rx_event(WEB_EVT_SHOOT, 0, WEB_MOTOR_STOP);
            } else if (strncmp(msg, "CODE:", 5) == 0) {
                dispatch_rx_event(WEB_EVT_CODE, atoi(msg + 5), WEB_MOTOR_STOP);
            } else if (strcmp(msg, "MOTOR:FRONT") == 0) {
                dispatch_rx_event(WEB_EVT_MOTOR_CMD, 0, WEB_MOTOR_FRONT);
            } else if (strcmp(msg, "MOTOR:BACK") == 0) {
                dispatch_rx_event(WEB_EVT_MOTOR_CMD, 0, WEB_MOTOR_BACK);
            } else if (strcmp(msg, "MOTOR:STOP") == 0) {
                dispatch_rx_event(WEB_EVT_MOTOR_CMD, 0, WEB_MOTOR_STOP);
            }
        } else if (is_close) {
            close_conn(tpcb, ctx);
        }
        pbuf_free(p);
        return ERR_OK;
    }

    char buf[1024];
    u16_t len = (p->tot_len < sizeof(buf) - 1) ? p->tot_len : sizeof(buf) - 1;
    pbuf_copy_partial(p, buf, len, 0);
    buf[len] = '\0';
    pbuf_free(p);

    if(strstr(buf, "Upgrade: websocket") != NULL){
        handle_websocket_handhsake(tpcb, ctx, buf);
    } else if (strncmp(buf, "GET /favicon.ico", 16) == 0) {
        static const char not_found[] =
            "HTTP/1.1 204 No Content\r\n"
            "Connection: close\r\n\r\n";
        tcp_write(tpcb, not_found, sizeof(not_found) - 1, TCP_WRITE_FLAG_COPY);
        tcp_output(tpcb);
        close_conn(tpcb, ctx);
    } else {
        size_t html_len = sizeof(INDEX_HTML) - 1;
        char header[128];
        int hlen = snprintf(header, sizeof(header),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=utf-8\r\n"
            "Content-Length: %zu\r\n"
            "Connection: close\r\n\r\n",
            html_len);
        if (tcp_write(tpcb, header, (u16_t)hlen, TCP_WRITE_FLAG_COPY) != ERR_OK) {
            close_conn(tpcb, ctx);
            return ERR_OK;
        }
        if (ctx != NULL) {
            ctx->data = INDEX_HTML;
            ctx->len = html_len;
            ctx->sent = 0;
            tcp_sent(tpcb, on_http_sent);
            http_send_more(tpcb, ctx);
        } else {
            close_conn(tpcb, NULL);
        }
    }

    return ERR_OK;
}    

static void on_client_error(void *arg, err_t err){
    printf("Client error: %d\n", err);
    conn_ctx_t *ctx = (conn_ctx_t *)arg;
    if (ctx != NULL) {
        if (ctx->pcb == ws_client) {
            ws_client = NULL;
            ws_ctx = NULL;
            dispatch_rx_event(WEB_EVT_MOTOR_CMD, 0, WEB_MOTOR_STOP);
        }
        free(ctx);
    }
}

static err_t on_client_connect(void *arg, struct tcp_pcb *new_pcb, err_t err){
    (void)arg;
    if(err!=ERR_OK || new_pcb==NULL) return ERR_VAL;

    conn_ctx_t *ctx = (conn_ctx_t *)calloc(1, sizeof(conn_ctx_t));
    if (ctx == NULL) {
        tcp_abort(new_pcb);
        return ERR_ABRT;
    }
    ctx->pcb = new_pcb;

    tcp_arg(new_pcb, ctx);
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
        cyw43_arch_deinit();
        return false;
    }
    printf("Connected to wifi. IP: %s\n", web_server_get_ip());

    cyw43_arch_lwip_begin();
    struct tcp_pcb *server_pcb = tcp_new();
    if(server_pcb == NULL){
        cyw43_arch_lwip_end();
        cyw43_arch_deinit();
        printf("Couldn't allocate tcp socket\n");
        return false;
    }

    err_t err = tcp_bind(server_pcb, IP_ADDR_ANY, 80);
    if(err!=ERR_OK){
        printf("Couldn't bind to port 80\n");
        tcp_close(server_pcb);
        cyw43_arch_lwip_end();
        cyw43_arch_deinit();
        return false;
    }

    server_pcb = tcp_listen(server_pcb);
    if(!server_pcb) {
        cyw43_arch_lwip_end();
        cyw43_arch_deinit();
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

void web_server_send_distance(float distance_cm, bool valid){
    char json_buffer[64];
    if (valid) {
        snprintf(json_buffer, sizeof(json_buffer), "{\"type\":\"distance\",\"cm\":%.1f}", distance_cm);
    } else {
        snprintf(json_buffer, sizeof(json_buffer), "{\"type\":\"distance\",\"cm\":null}");
    }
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

web_motor_cmd_t web_server_get_motor_cmd(void) {
    cyw43_arch_lwip_begin();
    web_motor_cmd_t cmd = motor_cmd;
    cyw43_arch_lwip_end();
    return cmd;
}
