/*
  Practica N.o 4 - MAESTRO (PIC18F46K80)
  EUSART1 (RC6 = TX1 pin 25, RC7 = RX1 pin 26) <-> PC (conversor USB-serie)
  EUSART2 (RD6 = TX2 pin 29, RD7 = RX2 pin 30) <-> esclavo (cruzados)
  LCD en RD0..RD5 como en la Practica 3
*/
#include <string.h>
#include "pines.h"
#include "lcd.h"
#include "uart.h"
#include "protocolo.h"

#pragma config FOSC = INTIO2
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON       /* NECESARIO para el programador con Arduino Nano */
#pragma config XINST = OFF
#pragma config DEBUG = OFF

static proto_rx_t rx_pc, rx_esclavo;

/* Un unico vector de interrupcion (IPEN = 0): se revisan las dos fuentes */
void __interrupt() isr(void)
{
    if (PIE1bits.RC1IE && PIR1bits.RC1IF)          /* byte desde la PC */
    {
        if (RCSTA1bits.OERR) { RCSTA1bits.CREN = 0; RCSTA1bits.CREN = 1; }
        proto_rx_byte(&rx_pc, RCREG1);              /* leer RCREG1 borra RC1IF */
    }
    if (PIE3bits.RC2IE && PIR3bits.RC2IF)          /* byte desde el esclavo */
    {
        if (RCSTA2bits.OERR) { RCSTA2bits.CREN = 0; RCSTA2bits.CREN = 1; }
        proto_rx_byte(&rx_esclavo, RCREG2);         /* leer RCREG2 borra RC2IF */
    }
}

static void configurar(void)
{
    OSCCONbits.IRCF = 0b111;                        /* 16 MHz */
    while (!OSCCONbits.HFIOFS) { }
    ANCON0 = 0x00;  ANCON1 = 0x00;                  /* todo digital */
    TRISD = 0xC0;   LATD = 0x00;                    /* RD0..RD5 salidas (LCD); RD6, RD7 para EUSART2 */
    uart1_init();
    uart2_init();
    PIE1bits.RC1IE = 1;                             /* interrupcion de recepcion */
    PIE3bits.RC2IE = 1;
    RCONbits.IPEN = 0;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

/* Escribe exactamente 16 caracteres en una fila de la LCD (rellena con espacios) */
static void linea(uint8_t fila, const char *pref, const char *txt)
{
    char s[17];
    uint8_t i = 0;
    while (*pref && i < 16) { s[i++] = *pref++; }
    while (*txt  && i < 16) { s[i++] = *txt++; }
    while (i < 16)          { s[i++] = ' '; }
    s[16] = '\0';
    lcd_gotoxy(0, fila);
    lcd_puts(s);
}

void main(void)
{
    char cuerpo[PROTO_MAX];
    configurar();
    lcd_init();
    linea(0, "Maestro listo", "");
    linea(1, "", "");

    while (1)
    {
        if (rx_pc.listo)                               /* trama completa desde la PC */
        {
            rx_pc.listo = 0;
            if (proto_validar(rx_pc.buf, cuerpo, PROTO_MAX))
            {
                proto_enviar(uart2_write, cuerpo);     /* reenvio integro al esclavo */
                linea(0, "TX> ", cuerpo);
            }
            else { proto_enviar(uart1_write, "ERR,CS"); }
        }
        if (rx_esclavo.listo)                          /* respuesta del esclavo */
        {
            rx_esclavo.listo = 0;
            if (proto_validar(rx_esclavo.buf, cuerpo, PROTO_MAX))
            {
                proto_enviar(uart1_write, cuerpo);     /* hacia la PC */
                linea(1, "RX< ", cuerpo);
            }
        }
    }
}
