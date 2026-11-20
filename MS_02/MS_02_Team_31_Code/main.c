#include <stdio.h>

#include "limit_switch.h"
#include "pico/stdlib.h"
#include "push_button.h"
#include "reward.h"
#include "ultrasonic.h"
#include "web_server.h"

static void on_hits_changed(uint8_t current, uint8_t target)
{
    web_server_send_hit_updates((int)current, (int)target);
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    printf("=== Starting Milestone 2 System ===\n");

    if (!init_web_server("Ballistic_Calibrator", "12345678")) {
        printf("Failed to initialize web server!\n");
        return -1;
    }
    printf("Web server running at IP: %s\n", web_server_get_ip());

    Ultrasonic_Init();
    LimitSwitch_Init();
    PushButton_Init();
    Reward_Init();
    Reward_SetHitsChangedCallback(on_hits_changed);

    bool prev_limit = false;
    bool prev_reset = false;

    while (true) {
        int code = web_server_get_4_digit_code();
        if (code >= 0) {
            int d1 = code / 1000;
            int d2 = (code / 100) % 10;
            if (d2 < 1) {
                d2 = 1;
            }
            Reward_SetRequiredHits((uint8_t)d2);
            printf("Clue accepted: D1=%d D2=%d (hits required)\n", d1, d2);
        }

        bool limit = LimitSwitch_IsPressed();
        if (limit && !prev_limit) {
            Reward_HitResult result = Reward_RegisterHit();
            if (result != REWARD_HIT_IGNORED) {
                printf("Hit registered: %u / %u\n",
                       (unsigned)Reward_GetHits(),
                       (unsigned)Reward_GetRequiredHits());
            }
        }
        prev_limit = limit;

        // Button 2 = reset (closes reward box, clears hit counter)
        bool reset = PushButton_IsPressed(PUSH_BUTTON_2_PIN);
        if (reset && !prev_reset) {
            Reward_Reset();
            printf("System reset (reward)\n");
        }
        prev_reset = reset;

        Reward_Poll();
        sleep_ms(1);
    }
}
