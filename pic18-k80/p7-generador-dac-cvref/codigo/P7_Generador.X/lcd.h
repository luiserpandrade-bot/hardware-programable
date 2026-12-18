#ifndef LCD_H
#define LCD_H

#include "config.h"

// Pines de control en Puerto D
#define LCD_RS LATDbits.LATD0   // Pin 19 del PIC -> Pin 4 LCD (RS)
#define LCD_EN LATDbits.LATD1   // Pin 20 del PIC -> Pin 6 LCD (E)
// D4..D7 conectados a RD4..RD7 (Pines 27, 28, 29, 30 del PIC)

void LCD_Init(void);
void LCD_Cmd(uint8_t cmd);
void LCD_Char(char data);
void LCD_String(const char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Clear(void);

#endif