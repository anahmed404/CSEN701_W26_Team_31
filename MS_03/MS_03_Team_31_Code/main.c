/*
 * main.c - CSEN701 Milestone 3: Remote Ballistic Calibrator (Team 31)
 *
 * FreeRTOS multi-tasking architecture on Raspberry Pi Pico W (RP2040).
 *
 * Task Overview (Priorities, Periods, Stack Sizes):
 *  - vLauncherTask        (Prio +4,  5 ms periodic,  512 words): Time-critical 75 ms ball-gate pulse & 20 ms limit-switch debounce.
 *  - vWebCommsTask        (Prio +3, event-driven,   2048 words): CYW43 Wi-Fi/lwIP init & bidirectional WebSocket RX/TX via QueueSet.
 *  - vSupervisorTask      (Prio +3, event-driven,   1024 words): Central state machine (IDLE -> POSITIONING -> ARMED -> COMPLETE).
 *  - vMotorPosTask        (Prio +2, 60 ms active,    512 words): Closed-loop ultrasonic + DC motor target positioning with timeout.
 *  - vAimTask             (Prio +2, 50 ms periodic,  512 words): Averaged potentiometer ADC -> aiming servo + throttled angle telemetry.
 *  - vInputButtonTask     (Prio +1, 20 ms periodic,  512 words): Start (IP) and Reset push-button edge detection.
 *  - vDisplayFeedbackTask (Prio +1, 20 ms poll/evt,  768 words): Owns I2C LCD, RGB LED, triggers buzzer melodies, & reward servo.
 *  - vBuzzerTask          (Prio +1,  5 ms periodic,  256 words): Non-blocking passive buzzer melody playback (hit chime / Under the Sea).
 *
 * Synchronization Primitives (no unprotected shared globals):
 *  - Queues:      xWebRxQueue, xWebTxQueue, xSystemEventQueue, xMotorCmdQueue,
 *                 xLauncherCmdQueue, xLcdQueue, xFeedbackQueue
 *  - QueueSets:   xWebQueueSet, xDisplayQueueSet
 *  - Mutexes:     xStdioMutex (USB serial output), xAimServoMutex (Servo 1 state)
 *  - EventGroup:  xSystemEvents (EVT_WIFI_READY startup gate)
 */

#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "dc_motor.h"
#include "launcher.h"
#include "lcd_i2c.h"
#include "limit_switch.h"
#include "passive_buzzer.h"
#include "pico/stdlib.h"
#include "potentiometer.h"
#include "push_button.h"
#include "reward.h"
#include "servo.h"
#include "ultrasonic.h"
#include "web_server.h"

/* ---- Hardware & timing constants --------------------------------------- */
enum {
    AIM_SERVO_PIN = 0,         /* GP0 (Pin 1), PWM Slice 0A */
    GATE_SERVO_PIN = 1,        /* GP1 (Pin 2), PWM Slice 0B */
    QUEUE_SERVO_PIN = 9,       /* GP9 (Pin 12), PWM Slice 4B */
    LAUNCHER_PERIOD_MS = 5,
    BUTTON_PERIOD_MS = 20,
    DISPLAY_POLL_MS = 20,
    BUZZER_PERIOD_MS = 5,
    AIM_PERIOD_MS = 50,
    ANGLE_KEEPALIVE_MS = 500,
    POSITION_POLL_MS = 60,
    MOTOR_MOVE_SPEED_PCT = 85,
    POT_AVG_SAMPLES = 10
};

#define POT_INVERT 0
#define AIM_EMA_ALPHA       0.20f
#define AIM_DEADBAND_DEG    0.8f
#define AIM_MAX_STEP_DEG    3.0f
#define AIM_IDLE_DISABLE_MS 400u

/* Wi-Fi STA credentials */
#define WIFI_SSID     "Ahmed"
#define WIFI_PASSWORD "0101623050"

/* Task priorities (relative to tskIDLE_PRIORITY) */
#define PRIO_LAUNCHER   (tskIDLE_PRIORITY + 4)
#define PRIO_WEB_COMMS  (tskIDLE_PRIORITY + 3)
#define PRIO_SUPERVISOR (tskIDLE_PRIORITY + 3)
#define PRIO_MOTOR_POS  (tskIDLE_PRIORITY + 2)
#define PRIO_AIM        (tskIDLE_PRIORITY + 2)
#define PRIO_BUTTONS    (tskIDLE_PRIORITY + 1)
#define PRIO_DISPLAY    (tskIDLE_PRIORITY + 1)
#define PRIO_BUZZER     (tskIDLE_PRIORITY + 1)

/* Task stack sizes (in 32-bit words) */
#define STACK_WEB_COMMS  2048
#define STACK_SUPERVISOR 1024
#define STACK_DISPLAY    768
#define STACK_LAUNCHER   512
#define STACK_MOTOR_POS  512
#define STACK_AIM        512
#define STACK_BUTTONS    512
#define STACK_BUZZER     256

/* Event group bits */
#define EVT_WIFI_READY (1u << 0)

/* ---- Inter-task message types ------------------------------------------ */
typedef enum {
    STATE_IDLE = 0,
    STATE_POSITIONING,
    STATE_ARMED,
    STATE_COMPLETE
} system_state_t;

typedef enum {
    WEB_TX_ANGLE = 0,
    WEB_TX_TUNNEL,
    WEB_TX_HITS,
    WEB_TX_DISTANCE
} web_tx_type_t;

typedef struct {
    web_tx_type_t type;
    float value_f;
    int value_i1;
    int value_i2;
    bool valid;
} web_tx_msg_t;

typedef enum {
    SYS_EVT_BTN_START = 0,
    SYS_EVT_BTN_RESET,
    SYS_EVT_CLUE_CODE,
    SYS_EVT_SHOOT_REQ,
    SYS_EVT_POS_DONE,
    SYS_EVT_POS_TIMEOUT,
    SYS_EVT_LAUNCHER_HIT,
    SYS_EVT_LAUNCHER_MISS,
    SYS_EVT_LAUNCHER_COMPLETE
} sys_event_type_t;

typedef struct {
    sys_event_type_t type;
    int arg1;
    int arg2;
    float arg_f;
} sys_event_t;

typedef enum {
    MOTOR_CMD_STOP = 0,
    MOTOR_CMD_MOVE_TO
} motor_cmd_type_t;

typedef struct {
    motor_cmd_type_t type;
    int tunnel;
    float target_cm;
} motor_cmd_t;

typedef enum {
    LAUNCHER_CMD_ARM = 0,
    LAUNCHER_CMD_SHOOT,
    LAUNCHER_CMD_RESET
} launcher_cmd_type_t;

typedef struct {
    launcher_cmd_type_t type;
    uint8_t tunnel;
    uint8_t required_hits;
} launcher_cmd_t;

typedef struct {
    char line0[17];
    char line1[17];
} lcd_msg_t;

typedef enum {
    FEEDBACK_SET_REQUIRED = 0,
    FEEDBACK_REGISTER_HIT,
    FEEDBACK_RESET
} feedback_cmd_type_t;

typedef struct {
    feedback_cmd_type_t type;
    uint8_t required_hits;
} feedback_cmd_t;

/* ---- RTOS handles & hardware objects ----------------------------------- */
static QueueHandle_t xWebRxQueue;
static QueueHandle_t xWebTxQueue;
static QueueHandle_t xSystemEventQueue;
static QueueHandle_t xMotorCmdQueue;
static QueueHandle_t xLauncherCmdQueue;
static QueueHandle_t xLcdQueue;
static QueueHandle_t xFeedbackQueue;

static QueueSetHandle_t xWebQueueSet;
static QueueSetHandle_t xDisplayQueueSet;

static SemaphoreHandle_t xStdioMutex;
static SemaphoreHandle_t xAimServoMutex;
static EventGroupHandle_t xSystemEvents;

static Servo aim_servo;
static Servo gate_servo;
static Servo queue_servo;

/* ---- FreeRTOS diagnostic hooks ----------------------------------------- */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    printf("[FATAL] FreeRTOS stack overflow in task: %s\n", pcTaskName ? pcTaskName : "?");
    for (;;) {
        tight_loop_contents();
    }
}

void vApplicationMallocFailedHook(void)
{
    printf("[FATAL] FreeRTOS pvPortMalloc failed!\n");
    for (;;) {
        tight_loop_contents();
    }
}

/* ---- Thread-safe helpers ----------------------------------------------- */
static void log_printf(const char *fmt, ...)
{
    if (xStdioMutex != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xSemaphoreTake(xStdioMutex, portMAX_DELAY);
    }
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    if (xStdioMutex != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xSemaphoreGive(xStdioMutex);
    }
}

static void lcd_post_lines(const char *line0, const char *line1)
{
    lcd_msg_t msg;
    snprintf(msg.line0, sizeof(msg.line0), "%s", line0 ? line0 : "");
    snprintf(msg.line1, sizeof(msg.line1), "%s", line1 ? line1 : "");
    (void)xQueueSend(xLcdQueue, &msg, pdMS_TO_TICKS(50));
}

static void lcd_post_ip_prompt(void)
{
    char line0[17];
    snprintf(line0, sizeof(line0), "%s", web_server_get_ip());
    lcd_post_lines(line0, "ACCESS WEB SERV");
}

static void lcd_post_tunnel_status(int tunnel, float distance_cm, int required_hits)
{
    char line0[17];
    char line1[17];
    snprintf(line0, sizeof(line0), "TUN:%d (%2.0fcm)", tunnel, distance_cm);
    snprintf(line1, sizeof(line1), "HITS REQ: %d", required_hits);
    lcd_post_lines(line0, line1);
}

static void web_tx_send_angle(float angle)
{
    web_tx_msg_t msg = { .type = WEB_TX_ANGLE, .value_f = angle };
    (void)xQueueSend(xWebTxQueue, &msg, 0);
}

static void web_tx_send_tunnel(int tunnel, float distance_cm)
{
    web_tx_msg_t msg = { .type = WEB_TX_TUNNEL, .value_i1 = tunnel, .value_f = distance_cm };
    (void)xQueueSend(xWebTxQueue, &msg, pdMS_TO_TICKS(50));
}

static void web_tx_send_hits(int current, int target)
{
    web_tx_msg_t msg = { .type = WEB_TX_HITS, .value_i1 = current, .value_i2 = target };
    (void)xQueueSend(xWebTxQueue, &msg, pdMS_TO_TICKS(50));
}

/* Spread 10 samples over 20 ms (1 full 50 Hz servo/AC cycle) non-blockingly to cancel rail ripple. */
static uint16_t read_pot_averaged(void)
{
    uint32_t sum = 0;
    for (int i = 0; i < POT_AVG_SAMPLES; i++) {
        sum += Potentiometer_ReadRaw();
        if (i + 1 < POT_AVG_SAMPLES) {
            vTaskDelay(pdMS_TO_TICKS(2));
        }
    }
    return (uint16_t)(sum / POT_AVG_SAMPLES);
}

static float tunnel_to_distance_cm(int tunnel)
{
    /* Measured on the woodwork model (Lane 1 = leftmost/farthest -> Lane 7 = rightmost/closest) */
    static const float distances_cm[7] = {46.0f, 40.0f, 33.5f, 24.7f, 20.0f, 12.5f, 4.0f};
    if (tunnel < 1) {
        tunnel = 1;
    } else if (tunnel > 7) {
        tunnel = 7;
    }
    return distances_cm[tunnel - 1];
}

/* ---- Callbacks (run inside owning task; communicate via queues) -------- */
static void on_hits_changed(uint8_t current, uint8_t target)
{
    web_tx_send_hits((int)current, (int)target);
}

static void on_launcher_hit(uint8_t hits, uint8_t required)
{
    sys_event_t evt = {
        .type = SYS_EVT_LAUNCHER_HIT,
        .arg1 = (int)hits,
        .arg2 = (int)required
    };
    (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
}

static void on_launcher_miss(void)
{
    sys_event_t evt = { .type = SYS_EVT_LAUNCHER_MISS };
    (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
}

static void on_launcher_complete(void)
{
    sys_event_t evt = { .type = SYS_EVT_LAUNCHER_COMPLETE };
    (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
}

/* ---- Task 1: Web Communications (Wi-Fi init + WebSocket RX/TX) --------- */
static void vWebCommsTask(void *pvParameters)
{
    (void)pvParameters;
    log_printf("=== Starting Milestone 3 FreeRTOS System ===\n");

    bool wifi_ok = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        char try_line[17];
        snprintf(try_line, sizeof(try_line), "ATTEMPT %d / 3", attempt);
        lcd_post_lines("CONNECTING WIFI", try_line);

        if (init_web_server(WIFI_SSID, WIFI_PASSWORD)) {
            wifi_ok = true;
            break;
        }
        log_printf("Wi-Fi attempt %d/3 failed.\n", attempt);
        if (attempt < 3) {
            vTaskDelay(pdMS_TO_TICKS(1500));
        }
    }

    if (!wifi_ok) {
        log_printf("Failed to initialize web server after 3 attempts!\n");
        lcd_post_lines("WIFI FAILED!", "CHECK HOTSPOT");
        vTaskDelete(NULL);
        return;
    }

    web_server_set_rx_queue(xWebRxQueue);
    log_printf("Web server running at IP: %s\n", web_server_get_ip());
    lcd_post_ip_prompt();
    xEventGroupSetBits(xSystemEvents, EVT_WIFI_READY);

    for (;;) {
        QueueSetMemberHandle_t active = xQueueSelectFromSet(xWebQueueSet, portMAX_DELAY);

        if (active == xWebRxQueue) {
            web_rx_event_t rx;
            if (xQueueReceive(xWebRxQueue, &rx, 0) == pdTRUE) {
                if (rx.type == WEB_EVT_CODE) {
                    sys_event_t evt = { .type = SYS_EVT_CLUE_CODE, .arg1 = rx.code };
                    (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
                } else if (rx.type == WEB_EVT_SHOOT) {
                    sys_event_t evt = { .type = SYS_EVT_SHOOT_REQ };
                    (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
                }
            }
        } else if (active == xWebTxQueue) {
            web_tx_msg_t tx;
            if (xQueueReceive(xWebTxQueue, &tx, 0) == pdTRUE) {
                switch (tx.type) {
                    case WEB_TX_ANGLE:
                        web_server_send_angle(tx.value_f);
                        break;
                    case WEB_TX_TUNNEL:
                        web_server_send_tunnel_info(tx.value_i1, tx.value_f);
                        break;
                    case WEB_TX_HITS:
                        web_server_send_hit_updates(tx.value_i1, tx.value_i2);
                        break;
                    case WEB_TX_DISTANCE:
                        web_server_send_distance(tx.value_f, tx.valid);
                        break;
                }
            }
        }
    }
}

/* ---- Task 2: State-Machine Supervisor ---------------------------------- */
static void vSupervisorTask(void *pvParameters)
{
    (void)pvParameters;
    xEventGroupWaitBits(xSystemEvents, EVT_WIFI_READY, pdFALSE, pdTRUE, portMAX_DELAY);

    system_state_t state = STATE_IDLE;
    int active_tunnel = 0;
    int active_required_hits = 0;

    for (;;) {
        sys_event_t evt;
        if (xQueueReceive(xSystemEventQueue, &evt, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        switch (evt.type) {
            case SYS_EVT_BTN_START:
                lcd_post_ip_prompt();
                log_printf("IP: %s\n", web_server_get_ip());
                break;

            case SYS_EVT_CLUE_CODE: {
                int code = evt.arg1;
                int d1 = code / 1000;
                int d2 = (code / 100) % 10;
                if (d1 < 1) {
                    d1 = 1;
                } else if (d1 > 7) {
                    d1 = 7;
                }
                if (d2 < 1) {
                    d2 = 1;
                } else if (d2 > 9) {
                    d2 = 9;
                }

                active_tunnel = d1;
                active_required_hits = d2;
                float target_cm = tunnel_to_distance_cm(d1);
                state = STATE_POSITIONING;

                feedback_cmd_t fb = {
                    .type = FEEDBACK_SET_REQUIRED,
                    .required_hits = (uint8_t)d2
                };
                (void)xQueueSend(xFeedbackQueue, &fb, pdMS_TO_TICKS(50));

                launcher_cmd_t lcmd = {
                    .type = LAUNCHER_CMD_ARM,
                    .tunnel = (uint8_t)d1,
                    .required_hits = (uint8_t)d2
                };
                (void)xQueueSend(xLauncherCmdQueue, &lcmd, pdMS_TO_TICKS(50));

                motor_cmd_t mcmd = {
                    .type = MOTOR_CMD_MOVE_TO,
                    .tunnel = d1,
                    .target_cm = target_cm
                };
                (void)xQueueSend(xMotorCmdQueue, &mcmd, pdMS_TO_TICKS(50));

                web_tx_send_tunnel(active_tunnel, target_cm);
                lcd_post_tunnel_status(active_tunnel, target_cm, active_required_hits);
                log_printf("Clue accepted: D1=%d (%.1f cm) D2=%d (hits required)\n",
                           d1, target_cm, d2);
                break;
            }

            case SYS_EVT_POS_DONE:
                if (state == STATE_POSITIONING) {
                    state = STATE_ARMED;
                }
                web_tx_send_tunnel(evt.arg1, evt.arg_f);
                log_printf("Target positioned at %.1f cm (state=ARMED)\n", evt.arg_f);
                break;

            case SYS_EVT_POS_TIMEOUT:
                if (state == STATE_POSITIONING) {
                    state = STATE_ARMED;
                }
                log_printf("Target positioning timed out (target=%.1f cm)\n", evt.arg_f);
                break;

            case SYS_EVT_SHOOT_REQ: {
                launcher_cmd_t lcmd = { .type = LAUNCHER_CMD_SHOOT };
                (void)xQueueSend(xLauncherCmdQueue, &lcmd, pdMS_TO_TICKS(20));
                break;
            }

            case SYS_EVT_LAUNCHER_HIT: {
                feedback_cmd_t fb = { .type = FEEDBACK_REGISTER_HIT };
                (void)xQueueSend(xFeedbackQueue, &fb, pdMS_TO_TICKS(50));
                log_printf("Hit registered: %d / %d\n", evt.arg1, evt.arg2);
                break;
            }

            case SYS_EVT_LAUNCHER_MISS:
                log_printf("Shot missed (hit window expired)\n");
                break;

            case SYS_EVT_LAUNCHER_COMPLETE:
                state = STATE_COMPLETE;
                lcd_post_lines("TARGET CALIBRATED", "REWARD RELEASED");
                log_printf("Calibration complete! Reward sequence triggered.\n");
                break;

            case SYS_EVT_BTN_RESET: {
                state = STATE_IDLE;
                active_tunnel = 0;
                active_required_hits = 0;

                motor_cmd_t mcmd = { .type = MOTOR_CMD_STOP };
                (void)xQueueSend(xMotorCmdQueue, &mcmd, pdMS_TO_TICKS(50));

                launcher_cmd_t lcmd = { .type = LAUNCHER_CMD_RESET };
                (void)xQueueSend(xLauncherCmdQueue, &lcmd, pdMS_TO_TICKS(50));

                feedback_cmd_t fb = { .type = FEEDBACK_RESET };
                (void)xQueueSend(xFeedbackQueue, &fb, pdMS_TO_TICKS(50));

                lcd_post_ip_prompt();
                log_printf("System reset (state=IDLE)\n");
                break;
            }
        }
    }
}

/* ---- Task 3: DC Motor + Ultrasonic Target Positioning ------------------ */
static void motor_set_direction(DCMotor_State *last_direction,
                                DCMotor_State direction)
{
    if (*last_direction != DC_MOTOR_STATE_STOPPED &&
        *last_direction != direction) {
        DCMotor_Stop();
        vTaskDelay(pdMS_TO_TICKS(DC_MOTOR_DIRECTION_DEADTIME_MS));
    }

    if (direction == DC_MOTOR_STATE_FORWARD) {
        DCMotor_Forward(MOTOR_MOVE_SPEED_PCT);
    } else {
        DCMotor_Backward(MOTOR_MOVE_SPEED_PCT);
    }
    *last_direction = direction;
}

static void vMotorPosTask(void *pvParameters)
{
    (void)pvParameters;
    xEventGroupWaitBits(xSystemEvents, EVT_WIFI_READY, pdFALSE, pdTRUE, portMAX_DELAY);

    bool active = false;
    int tunnel = 0;
    float target_cm = 0.0f;
    /* Retain the last energized direction across stops to guard later reversals. */
    DCMotor_State last_motor_direction = DC_MOTOR_STATE_STOPPED;
    TickType_t last_wake = xTaskGetTickCount();
    TickType_t next_dist_log = last_wake;

    for (;;) {
        motor_cmd_t cmd;
        TickType_t wait_ticks = active ? 0 : pdMS_TO_TICKS(1000);
        while (xQueueReceive(xMotorCmdQueue, &cmd, wait_ticks) == pdTRUE) {
            wait_ticks = 0; /* Drain any queued commands before stepping */
            if (cmd.type == MOTOR_CMD_STOP) {
                DCMotor_Stop();
                active = false;
            } else if (cmd.type == MOTOR_CMD_MOVE_TO) {
                tunnel = cmd.tunnel;
                target_cm = cmd.target_cm;
                active = true;
                last_wake = xTaskGetTickCount();
                next_dist_log = last_wake;
            }
        }

        if (!active) {
            float idle_cm = 0.0f;
            if (Ultrasonic_ReadCm(&idle_cm)) {
                log_printf("Distance: %.1f cm\n", idle_cm);
            } else {
                log_printf("Distance: timeout\n");
            }
            continue;
        }

        float dist_cm = 0.0f;
        if (Ultrasonic_ReadCm(&dist_cm)) {
            TickType_t now = xTaskGetTickCount();
            if ((int32_t)(now - next_dist_log) >= 0) {
                log_printf("Distance: %.1f cm (target=%.1f cm)\n", dist_cm, target_cm);
                next_dist_log = now + pdMS_TO_TICKS(1000);
            }
            float error = dist_cm - target_cm;
            if (fabsf(error) <= ULTRASONIC_DEFAULT_TOLERANCE_CM) {
                DCMotor_Stop();
                active = false;
                log_printf("Distance: %.1f cm (target=%.1f cm REACHED)\n", dist_cm, target_cm);
                sys_event_t done = {
                    .type = SYS_EVT_POS_DONE,
                    .arg1 = tunnel,
                    .arg_f = dist_cm
                };
                (void)xQueueSend(xSystemEventQueue, &done, pdMS_TO_TICKS(50));
                continue;
            } else if (error > 0.0f) {
                /* Too far (dist > target) -> move closer */
                motor_set_direction(&last_motor_direction,
                                    DC_MOTOR_STATE_FORWARD);
            } else {
                /* Too close (dist < target) -> move farther */
                motor_set_direction(&last_motor_direction,
                                    DC_MOTOR_STATE_BACKWARD);
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(POSITION_POLL_MS));
    }
}

/* ---- Task 4: Potentiometer Acquisition & Aiming Servo ------------------ */
static void vAimTask(void *pvParameters)
{
    (void)pvParameters;
    xEventGroupWaitBits(xSystemEvents, EVT_WIFI_READY, pdFALSE, pdTRUE, portMAX_DELAY);

    TickType_t last_wake = xTaskGetTickCount();
    TickType_t next_keepalive = last_wake;
    TickType_t next_angle_log = last_wake;
    TickType_t servo_idle_at = last_wake;
    bool angle_initialized = false;
    bool servo_active = false;
    float filtered_angle = 90.0f;
    float target_angle = 90.0f;
    float applied_angle = 90.0f;
    float last_sent_angle = -10.0f;

    for (;;) {
        uint16_t raw = read_pot_averaged();
#if POT_INVERT
        uint16_t mapped_raw = POTENTIOMETER_ADC_MAX - raw;
#else
        uint16_t mapped_raw = raw;
#endif
        float raw_angle = ((float)mapped_raw * 180.0f) / (float)POTENTIOMETER_ADC_MAX;
        TickType_t now = xTaskGetTickCount();

        if (!angle_initialized) {
            filtered_angle = raw_angle;
            target_angle = raw_angle;
            applied_angle = raw_angle;
            angle_initialized = true;
            xSemaphoreTake(xAimServoMutex, portMAX_DELAY);
            servo_set_angle(&aim_servo, applied_angle);
            xSemaphoreGive(xAimServoMutex);
            servo_active = true;
            servo_idle_at = now + pdMS_TO_TICKS(AIM_IDLE_DISABLE_MS);
        } else {
            filtered_angle += AIM_EMA_ALPHA * (raw_angle - filtered_angle);
            if (fabsf(filtered_angle - target_angle) >= AIM_DEADBAND_DEG) {
                target_angle = filtered_angle;
            }

            float delta = target_angle - applied_angle;
            if (fabsf(delta) > 0.05f) {
                if (delta > AIM_MAX_STEP_DEG) {
                    delta = AIM_MAX_STEP_DEG;
                } else if (delta < -AIM_MAX_STEP_DEG) {
                    delta = -AIM_MAX_STEP_DEG;
                }
                applied_angle += delta;
                xSemaphoreTake(xAimServoMutex, portMAX_DELAY);
                servo_set_angle(&aim_servo, applied_angle);
                xSemaphoreGive(xAimServoMutex);
                servo_active = true;
                servo_idle_at = now + pdMS_TO_TICKS(AIM_IDLE_DISABLE_MS);
            } else if (servo_active && (int32_t)(now - servo_idle_at) >= 0) {
                xSemaphoreTake(xAimServoMutex, portMAX_DELAY);
                servo_disable(&aim_servo);
                xSemaphoreGive(xAimServoMutex);
                servo_active = false;
            }
        }

        float display_angle = 180.0f - applied_angle;
        if (fabsf(display_angle - last_sent_angle) >= 0.5f ||
            (int32_t)(now - next_keepalive) >= 0) {
            web_tx_send_angle(display_angle);
            last_sent_angle = display_angle;
            next_keepalive = now + pdMS_TO_TICKS(ANGLE_KEEPALIVE_MS);
        }

        if ((int32_t)(now - next_angle_log) >= 0) {
            log_printf("Aim angle: %.1f deg\n", display_angle);
            next_angle_log = now + pdMS_TO_TICKS(1000);
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(AIM_PERIOD_MS));
    }
}

/* ---- Task 5: Launcher Gate Actuation & Limit Switch Monitoring --------- */
static void vLauncherTask(void *pvParameters)
{
    (void)pvParameters;
    xEventGroupWaitBits(xSystemEvents, EVT_WIFI_READY, pdFALSE, pdTRUE, portMAX_DELAY);

    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        launcher_cmd_t cmd;
        while (xQueueReceive(xLauncherCmdQueue, &cmd, 0) == pdTRUE) {
            switch (cmd.type) {
                case LAUNCHER_CMD_ARM:
                    launcher_arm(cmd.tunnel, cmd.required_hits);
                    break;
                case LAUNCHER_CMD_SHOOT: {
                    float err_deg = 0.0f;
                    xSemaphoreTake(xAimServoMutex, portMAX_DELAY);
                    shoot_result_t res = launcher_shoot(&err_deg);
                    xSemaphoreGive(xAimServoMutex);
                    log_printf("SHOOT: %s (err=%.1f deg)\n",
                               launcher_shoot_result_str(res), err_deg);
                    break;
                }
                case LAUNCHER_CMD_RESET:
                    launcher_reset();
                    break;
            }
        }

        launcher_update();
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(LAUNCHER_PERIOD_MS));
    }
}

/* ---- Task 6: Push Button Input Acquisition ----------------------------- */
static void vInputButtonTask(void *pvParameters)
{
    (void)pvParameters;
    xEventGroupWaitBits(xSystemEvents, EVT_WIFI_READY, pdFALSE, pdTRUE, portMAX_DELAY);

    bool prev_start = false;
    bool prev_reset = false;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        bool start_btn = PushButton_IsPressed(PUSH_BUTTON_1_PIN);
        if (start_btn && !prev_start) {
            sys_event_t evt = { .type = SYS_EVT_BTN_START };
            (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
        }
        prev_start = start_btn;

        bool reset_btn = PushButton_IsPressed(PUSH_BUTTON_2_PIN);
        if (reset_btn && !prev_reset) {
            sys_event_t evt = { .type = SYS_EVT_BTN_RESET };
            (void)xQueueSend(xSystemEventQueue, &evt, pdMS_TO_TICKS(20));
        }
        prev_reset = reset_btn;

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BUTTON_PERIOD_MS));
    }
}

/* ---- Task 7: LCD Display & Reward / Audio Feedback --------------------- */
static void vDisplayFeedbackTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        QueueSetMemberHandle_t active =
            xQueueSelectFromSet(xDisplayQueueSet, pdMS_TO_TICKS(DISPLAY_POLL_MS));

        if (active == xLcdQueue) {
            lcd_msg_t msg;
            if (xQueueReceive(xLcdQueue, &msg, 0) == pdTRUE) {
                lcd_print_line(0, msg.line0);
                lcd_print_line(1, msg.line1);
                log_printf("[LCD] %s | %s\n", msg.line0, msg.line1);
            }
        } else if (active == xFeedbackQueue) {
            feedback_cmd_t fb;
            if (xQueueReceive(xFeedbackQueue, &fb, 0) == pdTRUE) {
                switch (fb.type) {
                    case FEEDBACK_SET_REQUIRED:
                        Reward_SetRequiredHits(fb.required_hits);
                        break;
                    case FEEDBACK_REGISTER_HIT:
                        (void)Reward_RegisterHit();
                        break;
                    case FEEDBACK_RESET:
                        Reward_Reset();
                        break;
                }
            }
        }

        /* Non-blocking auto-close check for the 2 s reward box window */
        Reward_Poll();
    }
}

/* ---- Task 8: Non-blocking Passive Buzzer Melody Playback --------------- */
static void vBuzzerTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        PassiveBuzzer_Update();
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BUZZER_PERIOD_MS));
    }
}

/* ---- Entry Point ------------------------------------------------------- */
int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    /* Hardware peripheral initialization (before scheduler starts) */
    lcd_init();
    Ultrasonic_Init();
    LimitSwitch_Init();
    PushButton_Init();
    Potentiometer_Init();
    DCMotor_Init();
    Reward_Init();
    Reward_SetHitsChangedCallback(on_hits_changed);

    servo_init(&aim_servo, AIM_SERVO_PIN, 90.0f);
    servo_init(&gate_servo, GATE_SERVO_PIN, LAUNCHER_GATE_CLOSED_DEG);
    servo_init(&queue_servo, QUEUE_SERVO_PIN, LAUNCHER_QUEUE_UP_DEG);

    const launcher_config_t launcher_cfg = {
        .aim = &aim_servo,
        .gate = &gate_servo,
        .queue = &queue_servo,
        .hit_switch_pressed = LimitSwitch_ConsumeHit,
        .on_hit = on_launcher_hit,
        .on_miss = on_launcher_miss,
        .on_complete = on_launcher_complete
    };
    launcher_init(&launcher_cfg);

    /* Create FreeRTOS synchronization primitives */
    xStdioMutex = xSemaphoreCreateMutex();
    xAimServoMutex = xSemaphoreCreateMutex();
    xSystemEvents = xEventGroupCreate();

    xWebRxQueue = xQueueCreate(16, sizeof(web_rx_event_t));
    xWebTxQueue = xQueueCreate(16, sizeof(web_tx_msg_t));
    xSystemEventQueue = xQueueCreate(16, sizeof(sys_event_t));
    xMotorCmdQueue = xQueueCreate(4, sizeof(motor_cmd_t));
    xLauncherCmdQueue = xQueueCreate(8, sizeof(launcher_cmd_t));
    xLcdQueue = xQueueCreate(8, sizeof(lcd_msg_t));
    xFeedbackQueue = xQueueCreate(8, sizeof(feedback_cmd_t));

    xWebQueueSet = xQueueCreateSet(16 + 16);
    xQueueAddToSet(xWebRxQueue, xWebQueueSet);
    xQueueAddToSet(xWebTxQueue, xWebQueueSet);

    xDisplayQueueSet = xQueueCreateSet(8 + 8);
    xQueueAddToSet(xLcdQueue, xDisplayQueueSet);
    xQueueAddToSet(xFeedbackQueue, xDisplayQueueSet);

    /* Create RTOS tasks */
    xTaskCreate(vWebCommsTask,        "WebComms",   STACK_WEB_COMMS,  NULL, PRIO_WEB_COMMS,  NULL);
    xTaskCreate(vSupervisorTask,      "Supervisor", STACK_SUPERVISOR, NULL, PRIO_SUPERVISOR, NULL);
    xTaskCreate(vMotorPosTask,        "MotorPos",   STACK_MOTOR_POS,  NULL, PRIO_MOTOR_POS,  NULL);
    xTaskCreate(vAimTask,             "AimServo",   STACK_AIM,        NULL, PRIO_AIM,        NULL);
    xTaskCreate(vLauncherTask,        "Launcher",   STACK_LAUNCHER,   NULL, PRIO_LAUNCHER,   NULL);
    xTaskCreate(vInputButtonTask,     "Buttons",    STACK_BUTTONS,    NULL, PRIO_BUTTONS,    NULL);
    xTaskCreate(vDisplayFeedbackTask, "DispFeed",   STACK_DISPLAY,    NULL, PRIO_DISPLAY,    NULL);
    xTaskCreate(vBuzzerTask,          "Buzzer",     STACK_BUZZER,     NULL, PRIO_BUZZER,     NULL);

    /* Start the FreeRTOS scheduler (never returns) */
    vTaskStartScheduler();

    for (;;) {
        tight_loop_contents();
    }
}
