#include "pines.h"
#include "uart.h"

/* 9600 baudios a 16 MHz con BRG16 = 1 y BRGH = 1:
   SPBRG = FOSC / (4 x baudios) - 1 = 16 000 000 / 38 400 - 1 = 415,7 -> 416 (0x01A0) */
#define SPBRG_9600  416U

void uart1_init(void)
{
    TRISCbits.TRISC6 = 1;                      /* TRISx = 1 en TX y RX: el modulo */
    TRISCbits.TRISC7 = 1;                      /* configura solo el sentido de TX  */
    BAUDCON1 = 0x08;                           /* BRG16 = 1 */
    TXSTA1   = 0x24;                           /* TXEN = 1, asincrono, BRGH = 1 */
    SPBRGH1  = (uint8_t)(SPBRG_9600 >> 8);
    SPBRG1   = (uint8_t)(SPBRG_9600 & 0xFF);
    RCSTA1   = 0x90;                           /* SPEN = 1, CREN = 1 */
}

void uart1_write(uint8_t c)
{
    while (!PIR1bits.TX1IF) { }                /* espera a que TXREG1 este libre */
    TXREG1 = c;
}

void uart2_init(void)
{
    TRISDbits.TRISD6 = 1;
    TRISDbits.TRISD7 = 1;
    BAUDCON2 = 0x08;
    TXSTA2   = 0x24;
    SPBRGH2  = (uint8_t)(SPBRG_9600 >> 8);
    SPBRG2   = (uint8_t)(SPBRG_9600 & 0xFF);
    RCSTA2   = 0x90;
}

void uart2_write(uint8_t c)
{
    while (!PIR3bits.TX2IF) { }
    TXREG2 = c;
}
