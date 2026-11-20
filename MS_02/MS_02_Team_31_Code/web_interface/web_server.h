#ifndef WEB_SERVER_H
#define WEB_SERVER_H
#include <stdbool.h>

// initialization and network setup
bool init_web_server(const char *ssid, const char *password);
const char *web_server_get_ip(void);

// Outgoing from server to client
void web_server_send_angle(float angle); // angle set by potentiometer
void web_server_send_tunnel_info(int tunnel, float distance_cm);
void web_server_send_hit_updates(int current,int target); // TODO: In implementation if current>=target display message

// Incoming from client to server
bool web_server_is_shoot_requested(void);
int web_server_get_4_digit_code(void);

#endif