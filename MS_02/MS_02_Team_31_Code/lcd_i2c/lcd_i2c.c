// lcd_i2c.c - 16x2 HD44780 LCD driver over I2C (PCF8574 backpack)
#include "lcd_i2c.h"
#include <stdio.h>          // printf (used by the I2C scanner)
#include "pico/stdlib.h"

// Which backpack bit drives which LCD pin (fixed by the backpack board's wiring)
#define LCD_BIT_RS         0x01   // bit 0: 0 = command, 1 = character
#define LCD_BIT_E          0x04   // bit 2: "read now" (on -> off)
#define LCD_BIT_BACKLIGHT  0x08   // bit 3: backlight on/off

// LCD commands (from the HD44780 datasheet)
#define LCD_CMD_CLEAR         0x01   // clear screen, cursor to top-left (slow: ~1.5 ms)
#define LCD_CMD_ENTRY_MODE    0x06   // after each character, move cursor right
#define LCD_CMD_DISPLAY_ON    0x0C   // display on, cursor hidden, no blinking
#define LCD_CMD_FUNCTION_SET  0x28   // 4-bit mode, 2 lines, 5x8 dot font
#define LCD_CMD_SET_ADDRESS   0x80   // "move cursor to": 0x80 | address
#define LCD_ROW1_START        0x40   // row 1 starts at address 0x40, not 16


/*
 * ===================== How one LCD byte is sent =====================
 *
 * 1) Split the byte into two nibbles (example: 'H' = 0x48)
 *
 *        bit:   7   6   5   4 | 3   2   1   0
 *       'H' =   0   1   0   0 | 1   0   0   0
 *               \___________/   \___________/
 *                 high nibble     low nibble
 *               (value >> 4)    (value & 0x0F)
 *                 sent FIRST      sent SECOND
 *
 * 2) Each nibble is placed in the top 4 bits of the byte sent to the
 *    backpack (PCF8574). The bottom 4 bits are control signals:
 *
 *        bit:   7    6    5    4  |  3    2    1    0
 *    LCD pin:  D7   D6   D5   D4  |  BL   E    RW   RS
 *              \_______________/     |    |    |    |
 *               nibble (data)        |    |    |    +- 0 = command, 1 = character
 *               (nibble << 4)        |    |    +------ always 0 (write only)
 *                                    |    +----------- "read now": LCD reads on 1 -> 0
 *                                    +---------------- backlight: 1 = on
 *
 * 3) Each nibble = two writes to the backpack:
 *        write 1: data | RS | BL | E=1
 *        write 2: data | RS | BL | E=0   <- LCD latches D4-D7 here
 *
 *    So one full byte = 2 nibbles = 4 writes to the backpack.
 * =====================================================================
 */

// Current backlight state, added to every byte we send (otherwise the light flickers off)
static uint8_t backlight_bit = LCD_BIT_BACKLIGHT;

// Turn GP4/GP5 into an I2C bus.
static void lcd_bus_init(void) {
    i2c_init(LCD_I2C_PORT, LCD_I2C_BAUD);              // start the I2C0 controller at 100 kHz
    gpio_set_function(LCD_SDA_PIN, GPIO_FUNC_I2C);     // GP4 is now SDA, not a normal pin
    gpio_set_function(LCD_SCL_PIN, GPIO_FUNC_I2C);     // GP5 is now SCL
    gpio_pull_up(LCD_SDA_PIN);                         // I2C lines must rest at "high"
    gpio_pull_up(LCD_SCL_PIN);
}

// Send one byte to the backpack (PCF8574): its 8 bits appear on the 8 LCD pins.
static void lcd_expander_write(uint8_t value) {
    i2c_write_blocking(LCD_I2C_PORT, LCD_I2C_ADDR, &value, 1, false);
}

// Send 4 bits (one nibble) to the LCD.
// rs = LCD_BIT_RS for a character, 0 for a command.
static void lcd_send_nibble(uint8_t nibble, uint8_t rs) {
    uint8_t out = (uint8_t)((nibble << 4) | rs | backlight_bit);  // data goes in bits 4-7 (D4-D7)
    lcd_expander_write(out | LCD_BIT_E);   // E = ON
    sleep_us(1);
    lcd_expander_write(out);               // E = OFF -> LCD reads D4-D7 now
    sleep_us(50);                          // give the LCD time to finish (~37 us needed)
}

// Send a full byte to the LCD as two nibbles: high half first, then low half.
static void lcd_send_byte(uint8_t value, uint8_t rs) {
    lcd_send_nibble(value >> 4, rs);     // high half: 0100 1000 -> 0000 0100
    lcd_send_nibble(value & 0x0F, rs);   // low half:  0100 1000 -> 0000 1000
}

// Send a command (RS = 0), e.g. "clear screen".
static void lcd_command(uint8_t cmd) {
    lcd_send_byte(cmd, 0);
}

// Send a character to display (RS = 1), e.g. 'H'.
static void lcd_write_char(char c) {
    lcd_send_byte((uint8_t)c, LCD_BIT_RS);
}

void lcd_init(void) {
    lcd_bus_init();                     // Step 2: GP4/GP5 become I2C
    lcd_expander_write(backlight_bit);  // all LCD pins low (E = 0), backlight on

    sleep_ms(50);                   // LCD needs > 40 ms after power-on

    // Force a known state (LCD may be in 8-bit mode): one nibble per command
    lcd_send_nibble(0x03, 0);       // "8-bit mode"   (1st try)
    sleep_ms(5);                    // wait > 4.1 ms
    lcd_send_nibble(0x03, 0);       // "8-bit mode"   (2nd try)
    sleep_us(150);                  // wait > 100 us
    lcd_send_nibble(0x03, 0);       // "8-bit mode"   (3rd try): now surely in sync
    lcd_send_nibble(0x02, 0);       // "4-bit mode" -> from now on, 2 nibbles per byte

    // Now full commands work
    lcd_command(LCD_CMD_FUNCTION_SET);  // 4-bit, 2 lines, 5x8 font
    lcd_command(LCD_CMD_DISPLAY_ON);    // display on, no cursor
    lcd_command(LCD_CMD_CLEAR);         // empty screen
    sleep_ms(2);                        // clear is slow, needs ~1.5 ms
    lcd_command(LCD_CMD_ENTRY_MODE);    // text goes left -> right
}

void lcd_clear(void) {
    lcd_command(LCD_CMD_CLEAR);
    sleep_ms(2);                        // clear is slow, needs ~1.5 ms
}

void lcd_putc(char c) {
    lcd_write_char(c);                  // public name for the private helper
}

void lcd_print(const char *text) {
    while (*text != '\0') {             // C strings end with a hidden '\0'
        lcd_putc(*text);                // show the current letter
        text++;                         // move to the next letter
    }
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    if (row >= LCD_ROWS) row = LCD_ROWS - 1;    // keep inside the screen
    if (col >= LCD_COLS) col = LCD_COLS - 1;
    uint8_t address = (row == 0) ? col : (uint8_t)(LCD_ROW1_START + col);
    lcd_command(LCD_CMD_SET_ADDRESS | address);
}

void lcd_print_line(uint8_t row, const char *text) {
    lcd_set_cursor(row, 0);
    uint8_t col = 0;
    while (col < LCD_COLS && text[col] != '\0') {   // print up to 16 chars
        lcd_putc(text[col]);
        col++;
    }
    while (col < LCD_COLS) {                        // fill the rest with spaces
        lcd_putc(' ');
        col++;
    }
}

void lcd_backlight(bool on) {
    backlight_bit = on ? LCD_BIT_BACKLIGHT : 0;     // remembered for every future write
    lcd_expander_write(backlight_bit);              // apply now (E = 0, LCD ignores data)
}

// Knock on every I2C address and print the ones that answer (over USB serial).
// Run once with the real hardware to find the backpack's address (e.g. 0x27 or 0x3F).
int lcd_i2c_scan(void) {
    lcd_bus_init();
    int found = 0;
    printf("I2C scan on SDA=GP%d SCL=GP%d:\n", LCD_SDA_PIN, LCD_SCL_PIN);
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {      // 0x00-0x07, 0x78-0x7F are reserved
        uint8_t dummy;
        if (i2c_read_blocking(LCD_I2C_PORT, addr, &dummy, 1, false) >= 0) {   // >= 0 = device answered
            printf("  device found at 0x%02X\n", addr);
            found++;
        }
    }
    if (found == 0) printf("  nothing found - check wiring/power\n");
    return found;
}
