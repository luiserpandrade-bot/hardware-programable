#ifndef PINES_H
#define PINES_H

#define _XTAL_FREQ 16000000UL
#include <xc.h>
#include <stdint.h>

/* LCD (HD44780, modo 4 bits): RS = RD0, E = RD1, D4..D7 = RD2..RD5 */
#define LCD_RS   LATDbits.LATD0
#define LCD_E    LATDbits.LATD1

/* Puente H L298N: sentido de giro. ENA va a RC2/CCP2 (PWM) */
#define IN1      LATCbits.LATC3
#define IN2      LATCbits.LATC4

#endif
