// lcd_i2c.h - 16x2 HD44780 LCD driver over I2C (PCF8574 backpack)
#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>    // uint8_t
#include <stdbool.h>   // bool
#include "hardware/i2c.h"   // needed for the i2c0 / i2c1 names

// ---- Board wiring: change here only ----
#ifndef LCD_I2C_PORT
#define LCD_I2C_PORT   i2c0      // GP4/GP5 belong to the I2C0 controller
#endif
#ifndef LCD_SDA_PIN
#define LCD_SDA_PIN    4         // GP4 (physical pin 6)
#endif
#ifndef LCD_SCL_PIN
#define LCD_SCL_PIN    5         // GP5 (physical pin 7)
#endif
#ifndef LCD_I2C_ADDR
#define LCD_I2C_ADDR   0x27      // if the screen stays blank, try 0x3F (scanner will tell us)
#endif
#define LCD_I2C_BAUD   100000    // 100 kHz, the standard safe I2C speed

#define LCD_COLS       16
#define LCD_ROWS       2

// ---- Public API ----
void lcd_init(void);   // set up I2C and the LCD; call once at startup
void lcd_clear(void);                // erase screen, cursor to top-left
void lcd_putc(char c);               // show one character at the cursor
void lcd_print(const char *text);    // show a string at the cursor
void lcd_set_cursor(uint8_t row, uint8_t col);       // row 0-1, col 0-15
void lcd_print_line(uint8_t row, const char *text);  // overwrite a whole row (max 16 chars)
void lcd_backlight(bool on);                         // true = light on
int  lcd_i2c_scan(void);   // print all I2C addresses that answer (USB serial); returns count

#endif // LCD_I2C_H
