#include <stdbool.h>
#include <stdio.h>

#include "dc_motor.h"
#include "lcd_i2c.h"
#include "pico/stdlib.h"
#include "ultrasonic.h"
#include "web_server.h"

enum {
    MOTOR_JOG_SPEED_PCT = 85,
    ULTRA_WEB_POLL_MS = 250,
    ULTRA_SERIAL_POLL_MS = 1000
};

static void lcd_show_lines(const char *line0, const char *line1)
{
    lcd_print_line(0, line0);
    lcd_print_line(1, line1);
    printf("[LCD] %s | %s\n", line0, line1);
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    printf("=== Web + Motor + Ultrasonic Test ===\n");
    lcd_init();

    bool wifi_ok = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        char try_line[17];
        snprintf(try_line, sizeof(try_line), "ATTEMPT %d / 3", attempt);
        lcd_show_lines("CONNECTING WIFI", try_line);

        if (init_web_server("Ahmed", "0101623050")) {
            wifi_ok = true;
            break;
        }
        printf("Wi-Fi attempt %d/3 failed.\n", attempt);
        if (attempt < 3) {
            sleep_ms(1500);
        }
    }

    if (!wifi_ok) {
        lcd_show_lines("WIFI FAILED!", "CHECK HOTSPOT");
        return -1;
    }

    char ip_line[17];
    snprintf(ip_line, sizeof(ip_line), "%s", web_server_get_ip());
    lcd_show_lines(ip_line, "MOTOR+ULTRA WEB");
    printf("Web server ready at http://%s/\n", web_server_get_ip());

    DCMotor_Init();
    Ultrasonic_Init();

    web_motor_cmd_t active_cmd = WEB_MOTOR_STOP;
    absolute_time_t next_ultra_poll = get_absolute_time();
    absolute_time_t next_serial_log = get_absolute_time();

    while (true) {
        web_motor_cmd_t desired_cmd = web_server_get_motor_cmd();
        if (desired_cmd != active_cmd) {
            if (active_cmd != WEB_MOTOR_STOP && desired_cmd != WEB_MOTOR_STOP) {
                DCMotor_Stop();
                sleep_ms(10);
            }

            switch (desired_cmd) {
            case WEB_MOTOR_FRONT:
                DCMotor_Forward(MOTOR_JOG_SPEED_PCT);
                printf("[WEB MOTOR] FRONT (%u%%)\n", MOTOR_JOG_SPEED_PCT);
                break;
            case WEB_MOTOR_BACK:
                DCMotor_Backward(MOTOR_JOG_SPEED_PCT);
                printf("[WEB MOTOR] BACK (%u%%)\n", MOTOR_JOG_SPEED_PCT);
                break;
            case WEB_MOTOR_STOP:
            default:
                DCMotor_Stop();
                printf("[WEB MOTOR] STOP\n");
                break;
            }
            active_cmd = desired_cmd;
        }

        if (time_reached(next_ultra_poll)) {
            next_ultra_poll = make_timeout_time_ms(ULTRA_WEB_POLL_MS);
            float cm = 0.0f;
            bool ok = Ultrasonic_ReadCm(&cm);
            web_server_send_distance(cm, ok);

            if (time_reached(next_serial_log)) {
                next_serial_log = make_timeout_time_ms(ULTRA_SERIAL_POLL_MS);
                if (ok) {
                    printf("Distance: %5.1f cm\n", cm);
                } else {
                    printf("Distance: timeout\n");
                }
            }
        }

        sleep_ms(1);
    }
}
