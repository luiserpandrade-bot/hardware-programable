#ifndef CONFIG_H
#define CONFIG_H

#include <xc.h>
#include <stdint.h>

// Configuración de bits (Fusibles) para PIC18F46K80
#pragma config FOSC = INTIO2    // Oscilador interno, RA6 y RA7 como pines I/O
#pragma config PLLCFG = OFF     // PLL x4 deshabilitado
#pragma config WDTEN = OFF      // Watchdog Timer apagado
#pragma config MCLRE = ON       // Pin MCLR habilitado (Pin 1 con 10k a +5V)
#pragma config XINST = OFF      // Set de instrucciones extendidas deshabilitado
#pragma config SOSCSEL = DIG    // Oscilador secundario como pines digitales

#define _XTAL_FREQ 16000000     // Frecuencia de reloj: 16 MHz

#endif