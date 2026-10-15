/**
 * Embedded Systems Project - Raspberry Pi Pico W
 *
 * Starter template demonstrating:
 *  - USB Serial Output (stdio)
 *  - Onboard LED control via the CYW43439 wireless chip (WL_GPIO0)
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

int main() {
    // Initialize standard I/O (USB serial)
    stdio_init_all();

    // Small delay to allow USB serial terminal to connect after plugging in
    sleep_ms(2000);
    printf("=========================================\n");
    printf("  Raspberry Pi Pico W - Project Started  \n");
    printf("=========================================\n");

    // Initialize CYW43 architecture (required to drive Pico W onboard LED / Wi-Fi)
    if (cyw43_arch_init()) {
        printf("[ERROR] Failed to initialize CYW43 architecture!\n");
        return -1;
    }

    printf("[INFO] CYW43 architecture initialized successfully.\n");
    printf("[INFO] Starting LED heartbeat loop...\n");

    uint32_t iteration = 0;
    while (true) {
        // Turn the onboard LED ON
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
        printf("[Pico W] Loop #%lu: LED ON\n", (unsigned long)iteration);
        sleep_ms(500);

        // Turn the onboard LED OFF
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
        printf("[Pico W] Loop #%lu: LED OFF\n", (unsigned long)iteration);
        sleep_ms(500);

        iteration++;
    }

    // De-initialize CYW43 before exit (safety practice)
    cyw43_arch_deinit();
    return 0;
}
