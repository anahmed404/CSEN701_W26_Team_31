#include <stdio.h>

#include "pico/stdlib.h"
#include "reward.h"

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    Reward_Init();
    Reward_SetRequiredHits(3);
    printf("Reward / Subsystem 5 test\n");
    printf("Servo3=GPIO%u, required hits=%u\n",
           (unsigned)REWARD_SERVO_PIN,
           (unsigned)Reward_GetRequiredHits());

    for (int i = 1; i <= 4; ++i) {
        sleep_ms(1000);
        Reward_HitResult result = Reward_RegisterHit();
        printf("Hit %d -> hits=%u/%u result=%d complete=%d\n",
               i,
               (unsigned)Reward_GetHits(),
               (unsigned)Reward_GetRequiredHits(),
               (int)result,
               (int)Reward_IsComplete());

        // Keep polling while the box may be open.
        absolute_time_t wait = make_timeout_time_ms(2500);
        while (!time_reached(wait)) {
            Reward_Poll();
            sleep_ms(20);
        }
    }

    printf("Reward test complete\n");
    while (true) {
        Reward_Poll();
        sleep_ms(100);
    }
}
