#ifndef WEB_SERVER_H
#define WEB_SERVER_H
#include <stdbool.h>

// initialization and network setup
bool init_web_server(const char *ssid, const char *password);
const char *web_server_get_ip(void);

typedef enum {
    WEB_MOTOR_STOP = 0,
    WEB_MOTOR_FRONT,
    WEB_MOTOR_BACK
} web_motor_cmd_t;

// Outgoing from server to client
void web_server_send_angle(float angle); // angle set by potentiometer
void web_server_send_tunnel_info(int tunnel, float distance_cm);
void web_server_send_hit_updates(int current,int target); // TODO: In implementation if current>=target display message
void web_server_send_distance(float distance_cm, bool valid);

// Incoming from client to server
bool web_server_is_shoot_requested(void);
int web_server_get_4_digit_code(void);
web_motor_cmd_t web_server_get_motor_cmd(void);

#endif