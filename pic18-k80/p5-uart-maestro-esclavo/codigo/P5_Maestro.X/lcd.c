#include "pines.h"
#include "lcd.h"

/* Escribe los 4 bits bajos de n en RD2..RD5 y da el pulso en E */
static void lcd_nibble(uint8_t n)
{
    LATD = (uint8_t)((LATD & 0xC3) | ((n & 0x0F) << 2));   /* conserva RD0, RD1, RD6, RD7 */
    LCD_E = 1;  __delay_us(2);  LCD_E = 0;  __delay_us(50);
}

static void lcd_byte(uint8_t b, uint8_t rs)
{
    LCD_RS = rs ? 1 : 0;
    lcd_nibble(b >> 4);                /* mitad alta primero */
    lcd_nibble(b & 0x0F);
}

void lcd_cmd(uint8_t c)  { lcd_byte(c, 0); if (c <= 0x03) { __delay_ms(2); } }
void lcd_putc(char ch)   { lcd_byte((uint8_t)ch, 1); }
void lcd_puts(const char *s) { while (*s) { lcd_putc(*s++); } }
void lcd_gotoxy(uint8_t col, uint8_t fila) { lcd_cmd((uint8_t)(0x80 | (fila ? 0x40 : 0x00) | col)); }
void lcd_clear(void)     { lcd_cmd(0x01); }

void lcd_init(void)
{
    __delay_ms(20);                    /* espera tras encender la LCD */
    LCD_RS = 0; LCD_E = 0;
    lcd_nibble(0x03); __delay_ms(5);   /* secuencia de reset por software */
    lcd_nibble(0x03); __delay_us(150);
    lcd_nibble(0x03); __delay_us(150);
    lcd_nibble(0x02);                  /* pasa a 4 bits */
    lcd_cmd(0x28);                     /* 4 bits, 2 lineas, 5x8 */
    lcd_cmd(0x0C);                     /* display ON, cursor OFF */
    lcd_cmd(0x06);                     /* incremento sin desplazamiento */
    lcd_clear();
}
