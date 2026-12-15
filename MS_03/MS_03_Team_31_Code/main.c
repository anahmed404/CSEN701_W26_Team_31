#include <math.h>
#include <stdio.h>

#include "dc_motor.h"
#include "dc_motor_task.h"
#include "launcher.h"
#include "lcd_i2c.h"
#include "limit_switch.h"
#include "pico/stdlib.h"
#include "potentiometer.h"
#include "push_button.h"
#include "reward.h"
#include "servo.h"
#include "ultrasonic.h"
#include "web_server.h"

#include "FreeRTOS.h"
#include "task.h"

enum {
    AIM_SERVO_PIN = 0,   // GP0 (Pin 1), PWM Slice 0A
    GATE_SERVO_PIN = 1,  // GP1 (Pin 2), PWM Slice 0B
    ANGLE_POLL_MS = 100,
    ANGLE_KEEPALIVE_MS = 500,
    POSITION_POLL_MS = 60,
    POSITION_TIMEOUT_MS = 10000,
    MOTOR_MOVE_SPEED_PCT = 85,
    POT_AVG_SAMPLES = 8
};

#define POT_INVERT 1

static Servo aim_servo;
static Servo gate_servo;

static uint16_t read_pot_averaged(void)
{
    uint32_t sum = 0;
    for (int i = 0; i < POT_AVG_SAMPLES; i++) {
        sum += Potentiometer_ReadRaw();
    }
    return (uint16_t)(sum / POT_AVG_SAMPLES);
}

static float tunnel_to_distance_cm(int tunnel)
{
    // Measured on the woodwork model (Lane 1 = rightmost/closest -> Lane 7 = leftmost/farthest)
    static const float distances_cm[7] = {4.0f, 12.5f, 21.0f, 26.0f, 33.5f, 42.0f, 48.0f};
    if (tunnel < 1) {
        tunnel = 1;
    } else if (tunnel > 7) {
        tunnel = 7;
    }
    return distances_cm[tunnel - 1];
}

static void lcd_show_lines(const char *line0, const char *line1)
{
    lcd_print_line(0, line0);
    lcd_print_line(1, line1);
    printf("[LCD] %s | %s\n", line0, line1);
}

static void lcd_show_ip_prompt(void)
{
    char line0[17];
    snprintf(line0, sizeof(line0), "%s", web_server_get_ip());
    lcd_show_lines(line0, "ACCESS WEB SERV");
}

static void lcd_show_tunnel_status(int tunnel, float distance_cm, int required_hits)
{
    char line0[17];
    char line1[17];
    snprintf(line0, sizeof(line0), "TUN:%d (%2.0fcm)", tunnel, distance_cm);
    snprintf(line1, sizeof(line1), "HITS REQ: %d", required_hits);
    lcd_show_lines(line0, line1);
}

static void on_hits_changed(uint8_t current, uint8_t target)
{
    web_server_send_hit_updates((int)current, (int)target);
}

static void on_launcher_hit(uint8_t hits, uint8_t required)
{
    (void)hits;
    (void)required;
    Reward_HitResult result = Reward_RegisterHit();
    if (result != REWARD_HIT_IGNORED) {
        printf("Hit registered: %u / %u\n",
               (unsigned)Reward_GetHits(),
               (unsigned)Reward_GetRequiredHits());
    }
}

static void on_launcher_miss(void)
{
    printf("Shot missed (hit window expired)\n");
}

static void app_task(void *parameters)
{
    (void)parameters;

    stdio_init_all();
    sleep_ms(2000);

    printf("=== Starting Milestone 2 System ===\n");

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
        printf("Failed to initialize web server after 3 attempts!\n");
        lcd_show_lines("WIFI FAILED!", "CHECK HOTSPOT");
        vTaskDelete(NULL);
        return;
    }
    printf("Web server running at IP: %s\n", web_server_get_ip());
    lcd_show_ip_prompt();

    Ultrasonic_Init();
    LimitSwitch_Init();
    PushButton_Init();
    Potentiometer_Init();
    if (!DCMotorTask_Init()) {
        printf("DC motor RTOS initialization failed\n");
        lcd_show_lines("MOTOR INIT FAIL", "SYSTEM STOPPED");
        vTaskDelete(NULL);
        return;
    }
    Reward_Init();
    Reward_SetHitsChangedCallback(on_hits_changed);

    servo_init(&aim_servo, AIM_SERVO_PIN, 90.0f);
    servo_init(&gate_servo, GATE_SERVO_PIN, LAUNCHER_GATE_CLOSED_DEG);

    const launcher_config_t launcher_cfg = {
        .aim = &aim_servo,
        .gate = &gate_servo,
        .hit_switch_pressed = LimitSwitch_IsPressed,
        .on_hit = on_launcher_hit,
        .on_miss = on_launcher_miss,
        .on_complete = NULL
    };
    launcher_init(&launcher_cfg);

    bool prev_start = false;
    bool prev_reset = false;

    float target_distance_cm = 0.0f;
    int active_tunnel = 0;
    absolute_time_t next_position_poll = get_absolute_time();

    absolute_time_t next_angle_poll = get_absolute_time();
    absolute_time_t next_angle_keepalive = get_absolute_time();
    float last_sent_angle = -10.0f;

    while (true) {
        // Button 1 = Start / re-display IP prompt on LCD
        bool start_btn = PushButton_IsPressed(PUSH_BUTTON_1_PIN);
        if (start_btn && !prev_start) {
            lcd_show_ip_prompt();
            printf("IP: %s\n", web_server_get_ip());
        }
        prev_start = start_btn;

        // Clue received from web keypad
        int code = web_server_get_4_digit_code();
        if (code >= 0) {
            int d1 = code / 1000;
            int d2 = (code / 100) % 10;
            if (d1 < 1) {
                d1 = 1;
            } else if (d1 > 7) {
                d1 = 7;
            }
            if (d2 < 1) {
                d2 = 1;
            }

            active_tunnel = d1;
            target_distance_cm = tunnel_to_distance_cm(d1);
            Reward_SetRequiredHits((uint8_t)d2);
            launcher_arm((uint8_t)d1, (uint8_t)d2);

            next_position_poll = get_absolute_time();
            DCMotorTask_SetTarget(target_distance_cm);

            web_server_send_tunnel_info(active_tunnel, target_distance_cm);
            lcd_show_tunnel_status(active_tunnel, target_distance_cm, d2);
            printf("Clue accepted: D1=%d (%.0f cm) D2=%d (hits required)\n",
                   d1, target_distance_cm, d2);
        }

        // RTOS motor task receives ultrasonic samples and controls the motor.
        if (time_reached(next_position_poll)) {
            next_position_poll = make_timeout_time_ms(POSITION_POLL_MS);
            float dist_cm = 0.0f;
            if (Ultrasonic_ReadCm(&dist_cm)) {
                printf("Distance: %.1f cm (target=%.1f cm)\n", dist_cm, target_distance_cm);
                DCMotorTask_SubmitDistance(dist_cm, true);
            } else {
                DCMotorTask_SubmitDistance(0.0f, false);
            }
        }

        DCMotorStatus motor_status = DC_MOTOR_STATUS_IDLE;
        if (DCMotorTask_PollStatus(&motor_status)) {
            if (motor_status == DC_MOTOR_STATUS_REACHED) {
                web_server_send_tunnel_info(active_tunnel, target_distance_cm);
                lcd_show_lines("TARGET READY", "MOTOR STOPPED");
                printf("Target positioned at %.1f cm\n", target_distance_cm);
            } else if (motor_status == DC_MOTOR_STATUS_TIMEOUT) {
                lcd_show_lines("TARGET TIMEOUT", "MOTOR STOPPED");
                printf("Target positioning timed out (target=%.1f cm)\n",
                       target_distance_cm);
            } else if (motor_status == DC_MOTOR_STATUS_SENSOR_INVALID) {
                lcd_show_lines("SENSOR ERROR", "MOTOR STOPPED");
                printf("Ultrasonic sensor invalid or timed out\n");
            }
        }

        // Real-time potentiometer aiming -> Servo 1 + WebSocket
        if (time_reached(next_angle_poll)) {
            next_angle_poll = make_timeout_time_ms(ANGLE_POLL_MS);
            uint16_t raw = read_pot_averaged();
#if POT_INVERT
            uint16_t mapped_raw = POTENTIOMETER_ADC_MAX - raw;
#else
            uint16_t mapped_raw = raw;
#endif
            float angle = ((float)mapped_raw * 180.0f) / (float)POTENTIOMETER_ADC_MAX;
            servo_set_angle(&aim_servo, angle);

            if (fabsf(angle - last_sent_angle) >= 0.5f || time_reached(next_angle_keepalive)) {
                web_server_send_angle(angle);
                last_sent_angle = angle;
                next_angle_keepalive = make_timeout_time_ms(ANGLE_KEEPALIVE_MS);
            }
        }

        // Shoot command from web interface -> Subsystem 4 (Launcher)
        if (web_server_is_shoot_requested()) {
            float err_deg = 0.0f;
            shoot_result_t res = launcher_shoot(&err_deg);
            printf("SHOOT: %s (err=%.1f deg)\n",
                   launcher_shoot_result_str(res), err_deg);
        }

        // Button 2 = reset (stops motor, resets launcher & reward box)
        bool reset = PushButton_IsPressed(PUSH_BUTTON_2_PIN);
        if (reset && !prev_reset) {
            DCMotorTask_Reset();
            launcher_reset();
            Reward_Reset();
            lcd_show_ip_prompt();
            printf("System reset\n");
        }
        prev_reset = reset;

        launcher_update();
        Reward_Poll();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

int main(void)
{
    BaseType_t result = xTaskCreate(
        app_task,
        "app_supervisor",
        2048,
        NULL,
        2,
        NULL);
    if (result != pdPASS) {
        return -1;
    }

    vTaskStartScheduler();
    for (;;) {}
}
