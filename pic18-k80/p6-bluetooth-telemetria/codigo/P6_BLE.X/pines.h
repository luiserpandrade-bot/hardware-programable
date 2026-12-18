#ifndef PINES_H
#define PINES_H

#include <xc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define _XTAL_FREQ 16000000UL


// Configuración de Bits (Fuses) para PIC18F46K80
#pragma config FOSC = INTIO2    // Oscilador interno, RA6 y RA7 como I/O
#pragma config PLLCFG = OFF     // PLL desactivado (16 MHz directos)
#pragma config SOSCSEL = DIG    // OBLIGATORIO: Libera RC0 y RC1 como pines digitales I/O
#pragma config WDTEN = OFF      // Watchdog Timer desactivado
#pragma config MCLRE = ON       // Pin MCLR habilitado
#pragma config XINST = OFF      // Set de instrucciones extendidas desactivado

// Pines LCD 1602
#define LCD_RS LATDbits.LATD0
#define LCD_EN LATDbits.LATD1
#define LCD_D4 LATDbits.LATD4
#define LCD_D5 LATDbits.LATD5
#define LCD_D6 LATDbits.LATD6
#define LCD_D7 LATDbits.LATD7

// Pines Driver L298N
#define MOTOR_IN1 LATCbits.LATC0
#define MOTOR_IN2 LATCbits.LATC1

#endif