#ifndef LCD_H
#define LCD_H
#include <stdint.h>
void lcd_init(void);
void lcd_cmd(uint8_t c);
void lcd_putc(char ch);
void lcd_puts(const char *s);
void lcd_gotoxy(uint8_t col, uint8_t fila);
void lcd_clear(void);
#endif
