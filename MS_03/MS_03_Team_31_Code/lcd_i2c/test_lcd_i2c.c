// test_lcd_i2c.c - MS2 bench test for the LCD + I2C driver (application layer)
// Talks only to the driver; never touches pins or SDK hardware calls directly.
#include <stdio.h>
#include "pico/stdlib.h"
#include "lcd_i2c.h"

int main(void) {
    stdio_init_all();
    sleep_ms(2000);                     // give the USB serial monitor time to connect

    lcd_i2c_scan();                     // 1. which address does the backpack use?
    lcd_init();                         // 2. start the LCD

    lcd_print_line(0, "TEAM 31 - MS2");  // 3. text on both rows
    lcd_print_line(1, "LCD TEST");
    sleep_ms(2000);

    lcd_clear();                        // 4. cursor positioning
    lcd_set_cursor(1, 5);
    lcd_print("CURSOR");
    sleep_ms(2000);

    for (int i = 0; i < 3; i++) {       // 5. backlight blink x3
        lcd_backlight(false); sleep_ms(300);
        lcd_backlight(true);  sleep_ms(300);
    }

    lcd_print_line(0, "COUNTER:");      // 6. live updating value (no flicker)
    char line[17];                      // 16 chars + '\0'
    int count = 0;
    while (true) {
        snprintf(line, sizeof line, "%d", count++);
        lcd_print_line(1, line);
        sleep_ms(500);
    }
}
