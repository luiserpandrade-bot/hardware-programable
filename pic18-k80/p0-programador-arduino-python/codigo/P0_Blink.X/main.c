/*
  Práctica N.º 0 adaptada al PIC18F46K80: parpadeo de un LED a 1 Hz en RB3 (pin 36).
  Compilar con XC8 en MPLAB X (proyecto para PIC18F46K80, herramienta "Simulator" o ninguna).
*/
#include <xc.h>

/* Bits de configuración.
   Si XC8 no reconoce algún nombre, generalos desde MPLAB X:
   Window > Target Memory Views > Configuration Bits > "Generate Source Code to Output". */
#pragma config FOSC = INTIO2    /* oscilador interno, RA6 y RA7 como E/S               */
#pragma config PLLCFG = OFF     /* sin PLL x4                                          */
#pragma config WDTEN = OFF      /* perro guardián apagado                              */
#pragma config MCLRE = ON       /* MCLR activo: NECESARIO para este programador        */
#pragma config XINST = OFF      /* sin juego de instrucciones extendido                */
#pragma config DEBUG = OFF      /* depurador de fondo apagado: RB6 y RB7 quedan libres */

#define _XTAL_FREQ 16000000UL

void main(void)
{
    OSCCONbits.IRCF = 0b111;          /* HF-INTOSC a 16 MHz (el K80 arranca a 8 MHz) */
    while (!OSCCONbits.HFIOFS) { }    /* espera a que la frecuencia sea estable      */

    TRISBbits.TRISB3 = 0;             /* RB3 como salida                             */
    LATBbits.LATB3 = 0;

    while (1)
    {
        LATBbits.LATB3 = !LATBbits.LATB3;   /* escribe en LATB, no en PORTB */
        __delay_ms(500);
    }
}
