#include "lcd.h"

static void LCD_Pulse(void) {
    LCD_EN = 1;
    __delay_us(5);
    LCD_EN = 0;
    __delay_us(50);
}

static void LCD_SendNibble(uint8_t nibble) {
    LATD = (LATD & 0x0F) | (nibble & 0xF0);
    LCD_Pulse();
}

void LCD_Cmd(uint8_t cmd) {
    LCD_RS = 0;
    LCD_SendNibble(cmd);
    LCD_SendNibble(cmd << 4);
    if (cmd == 0x01 || cmd == 0x02) {
        __delay_ms(2);
    }
}

void LCD_Char(char data) {
    LCD_RS = 1;
    LCD_SendNibble(data);
    LCD_SendNibble(data << 4);
}

void LCD_String(const char *str) {
    while (*str) {
        LCD_Char(*str++);
    }
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 1) ? 0x80 : 0xC0;
    addr += (col - 1);
    LCD_Cmd(addr);
}

void LCD_Clear(void) {
    LCD_Cmd(0x01);
}

void LCD_Init(void) {
    __delay_ms(20);
    LCD_RS = 0;
    LCD_EN = 0;

    // Secuencia de inicialización estándar Hitachi HD44780 (4 bits)
    LCD_SendNibble(0x30);
    __delay_ms(5);
    LCD_SendNibble(0x30);
    __delay_us(150);
    LCD_SendNibble(0x30);
    LCD_SendNibble(0x20); // Activar modo 4 bits

    LCD_Cmd(0x28); // 2 líneas, matriz 5x8 puntos
    LCD_Cmd(0x0C); // Display encendido, cursor apagado
    LCD_Cmd(0x06); // Incremento automático de cursor a la derecha
    LCD_Clear();
}