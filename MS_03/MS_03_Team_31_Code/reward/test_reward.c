#include <stdio.h>

#include "pico/stdlib.h"
#include "reward.h"

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    Reward_Init();
    Reward_SetRequiredHits(1);
    printf("Reward / Subsystem 5 test\n");
    printf("Servo3=GPIO%u, required hits=%u\n",
           (unsigned)REWARD_SERVO_PIN,
           (unsigned)Reward_GetRequiredHits());

    sleep_ms(500);
    Reward_HitResult result = Reward_RegisterHit();
    printf("Hit 1 -> hits=%u/%u result=%d complete=%d\n",
           (unsigned)Reward_GetHits(),
           (unsigned)Reward_GetRequiredHits(),
           (int)result,
           (int)Reward_IsComplete());

    printf("Reward test complete\n");
    while (true) {
        Reward_Poll();
        sleep_ms(100);
    }
}
