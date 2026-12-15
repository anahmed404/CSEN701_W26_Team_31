#ifndef WEB_SERVER_H
#define WEB_SERVER_H
#include <stdbool.h>

#if defined(PICO_CYW43_ARCH_FREERTOS) && PICO_CYW43_ARCH_FREERTOS
#include "FreeRTOS.h"
#include "queue.h"
#endif

// Initialization and network setup
bool init_web_server(const char *ssid, const char *password);
const char *web_server_get_ip(void);

typedef enum {
    WEB_MOTOR_STOP = 0,
    WEB_MOTOR_FRONT,
    WEB_MOTOR_BACK
} web_motor_cmd_t;

typedef enum {
    WEB_EVT_NONE = 0,
    WEB_EVT_SHOOT,
    WEB_EVT_CODE,
    WEB_EVT_MOTOR_CMD
} web_rx_event_type_t;

typedef struct {
    web_rx_event_type_t type;
    int code;
    web_motor_cmd_t motor_cmd;
} web_rx_event_t;

#if defined(PICO_CYW43_ARCH_FREERTOS) && PICO_CYW43_ARCH_FREERTOS
// Register a FreeRTOS queue to receive incoming WebSocket events (web_rx_event_t)
// without polling shared global variables.
void web_server_set_rx_queue(QueueHandle_t rx_queue);
#endif

// Outgoing from server to client
void web_server_send_angle(float angle); // angle set by potentiometer
void web_server_send_tunnel_info(int tunnel, float distance_cm);
void web_server_send_hit_updates(int current, int target);
void web_server_send_distance(float distance_cm, bool valid);

// Incoming from client to server (used by standalone bare-metal tests)
bool web_server_is_shoot_requested(void);
int web_server_get_4_digit_code(void);
web_motor_cmd_t web_server_get_motor_cmd(void);

#endif
