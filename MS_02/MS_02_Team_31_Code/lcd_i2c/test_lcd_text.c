#include <stdio.h>
#include "pico/stdlib.h"
#include "lcd_i2c.h"

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    int found = lcd_i2c_scan();
    printf("I2C devices found: %d (expected 0x%02X)\n", found, LCD_I2C_ADDR);

    lcd_init();
    lcd_print_line(0, "HELLO PICO W!");
    lcd_print_line(1, "LCD WORKS!");
    printf("Displayed text on LCD.\n");

    while (true) {
        tight_loop_contents();
    }
}
