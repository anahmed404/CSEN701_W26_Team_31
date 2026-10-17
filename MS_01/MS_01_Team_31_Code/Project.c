#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>

#define ON_BUTTON_PIN 1
#define OFF_BUTTON_PIN 0
#define LED_PIN                                                                \
  2 // gpio pin 2 not physical 3rd pin on board, it's the 4th. 3rd pin on board
    // is GND

int main() {
  stdio_init_all();

  // Allow time for USB serial monitor to connect after plugging in
  sleep_ms(2000);
  printf("=== System Initializing ===\n");

  if (cyw43_arch_init()) {
    printf("Error: Failed to initialize CYW43 architecture.\n");
    return -1;
  }
  printf("CYW43 initialized successfully.\n");

  // Active high button that turns LED on
  gpio_init(ON_BUTTON_PIN);
  gpio_set_dir(ON_BUTTON_PIN, GPIO_IN);
  gpio_pull_down(ON_BUTTON_PIN);

  // Active low button that turns LED off
  gpio_init(OFF_BUTTON_PIN);
  gpio_set_dir(OFF_BUTTON_PIN, GPIO_IN);
  gpio_pull_up(OFF_BUTTON_PIN);

  // External LED
  gpio_init(LED_PIN);
  gpio_set_dir(LED_PIN, GPIO_OUT);

  while (true) {
    int on_button_value =
        gpio_get(ON_BUTTON_PIN); // 1 when pressed (active-high)
    int off_button_value =
        gpio_get(OFF_BUTTON_PIN); // 0 when pressed (active-low)

    // ON button pressed
    if (on_button_value) {

      cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
      gpio_put(LED_PIN, 1);

      printf("[EVENT] ON button pressed (GP%d). LEDs turned ON.\n",
             ON_BUTTON_PIN);
    }

    // OFF button pressed
    if (!off_button_value) {

      cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
      gpio_put(LED_PIN, 0);

      printf("[EVENT] OFF button pressed (GP%d). LEDs turned OFF.\n",
             OFF_BUTTON_PIN);
    }

    // debouncing
    sleep_ms(50);
  }
}
