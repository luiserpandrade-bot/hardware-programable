#include "lcd.h"

static void LCD_PulseEnable(void) {
    LCD_EN = 1;
    __delay_us(5);
    LCD_EN = 0;
    __delay_us(50);
}

static void LCD_SendNibble(uint8_t nibble) {
    LCD_D4 = (nibble >> 0) & 0x01;
    LCD_D5 = (nibble >> 1) & 0x01;
    LCD_D6 = (nibble >> 2) & 0x01;
    LCD_D7 = (nibble >> 3) & 0x01;
    LCD_PulseEnable();
}

void LCD_Cmd(uint8_t cmd) {
    LCD_RS = 0;
    LCD_SendNibble(cmd >> 4);
    LCD_SendNibble(cmd & 0x0F);
    if (cmd == 0x01 || cmd == 0x02) __delay_ms(2);
}

void LCD_Char(char data) {
    LCD_RS = 1;
    LCD_SendNibble(data >> 4);
    LCD_SendNibble(data & 0x0F);
}

void LCD_String(const char *str) {
    while (*str) {
        LCD_Char(*str++);
    }
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t address = (row == 1) ? (0x80 + col) : (0xC0 + col);
    LCD_Cmd(address);
}

void LCD_Clear(void) {
    LCD_Cmd(0x01);
}

void LCD_Init(void) {
    TRISD = 0x00;
    LATD = 0x00;
    __delay_ms(20);

    LCD_RS = 0;
    LCD_SendNibble(0x03);
    __delay_ms(5);
    LCD_SendNibble(0x03);
    __delay_us(150);
    LCD_SendNibble(0x03);
    LCD_SendNibble(0x02); // Modo 4 bits

    LCD_Cmd(0x28); // 4 bits, 2 líneas, matriz 5x8
    LCD_Cmd(0x0C); // Display ON, cursor OFF
    LCD_Cmd(0x06); // Incremento automático del cursor
    LCD_Clear();
}