#ifndef LCD_H
#define LCD_H

#include "pines.h"

void LCD_Init(void);
void LCD_Cmd(uint8_t cmd);
void LCD_Char(char data);
void LCD_String(const char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Clear(void);

#endif