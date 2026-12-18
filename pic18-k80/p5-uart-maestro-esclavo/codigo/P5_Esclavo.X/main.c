/*
  Practica N.o 4 - ESCLAVO (PIC18F46K80)
  EUSART1 (RC6 = TX1 pin 25, RC7 = RX1 pin 26) <-> maestro (cruzados)
  L298N: ENA = RC2/CCP2 (pin 17), IN1 = RC3 (pin 18), IN2 = RC4 (pin 23)
  Hall -> RA5/T1CKI (pin 7)      LM35 -> RA1/AN1 (pin 3)
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pines.h"
#include "uart.h"
#include "protocolo.h"

#pragma config FOSC = INTIO2
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON       /* NECESARIO para el programador con Arduino Nano */
#pragma config XINST = OFF
#pragma config DEBUG = OFF

/* VDD es la referencia del ADC: medirlo con el multimetro y poner aqui el valor en mV */
#define VDD_MV  5000UL
#define PPR     1UL                       /* pulsos Hall por vuelta */
#define TMR0_RECARGA_H  0xF6              /* 65536 - 2500 = 0xF63C -> 10 ms */
#define TMR0_RECARGA_L  0x3C

static proto_rx_t rx;
static volatile uint16_t rpm = 0;
static uint8_t pwm_pct = 0, sentido = 0;

void __interrupt() isr(void)
{
    static uint8_t  n = 0;
    static uint16_t previo = 0;

    if (PIE1bits.RC1IE && PIR1bits.RC1IF)          /* byte desde el maestro */
    {
        if (RCSTA1bits.OERR) { RCSTA1bits.CREN = 0; RCSTA1bits.CREN = 1; }
        proto_rx_byte(&rx, RCREG1);
    }
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF)    /* ventana de 1 s para rpm (Practica 3) */
    {
        TMR0H = TMR0_RECARGA_H;
        TMR0L = TMR0_RECARGA_L;
        INTCONbits.TMR0IF = 0;
        n++;
        if (n >= 100)
        {
            uint16_t ahora;
            n = 0;
            ahora = TMR1L;
            ahora |= (uint16_t)((uint16_t)TMR1H << 8);
            rpm = (uint16_t)(((uint32_t)(uint16_t)(ahora - previo) * 60UL) / PPR);
            previo = ahora;
        }
    }
}

static void configurar(void)
{
    OSCCONbits.IRCF = 0b111;
    while (!OSCCONbits.HFIOFS) { }
    ANCON0 = 0x02;                                  /* solo AN1 analogico (RA1, LM35) */
    ANCON1 = 0x00;
    TRISAbits.TRISA1 = 1;  TRISAbits.TRISA5 = 1;
    TRISC &= 0xE3;  LATC &= 0xE3;                   /* RC2 (PWM), RC3, RC4 salidas */

    PR2 = 249;  T2CON = 0x06;                       /* PWM de 1 kHz */
    CCPR2L = 0; CCP2CON = 0x0C;
    T1CON = 0x83;  TMR1H = 0;  TMR1L = 0;           /* contador del sensor Hall */
    ADCON1 = 0x00;  ADCON2 = 0xBD;  ADCON0 = 0x01;  /* ADC como en la Practica 2 */

    uart1_init();
    PIE1bits.RC1IE = 1;

    T0CON = 0x03;
    TMR0H = TMR0_RECARGA_H;  TMR0L = TMR0_RECARGA_L;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    RCONbits.IPEN = 0;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    T0CONbits.TMR0ON = 1;
}

static void pwm_duty(uint16_t d)                    /* 0..1000 = 0..100 % */
{
    CCPR2L = (uint8_t)(d >> 2);
    CCP2CON = (uint8_t)(0x0C | ((d & 0x03U) << 4));
}

static void motor_aplicar(void)
{
    if (sentido) { IN1 = 1; IN2 = 0; } else { IN1 = 0; IN2 = 1; }
    pwm_duty((uint16_t)pwm_pct * 10U);
}

/* LM35 en AN1: promedio de 16 conversiones de 12 bits. 10 mV/C -> mV = decimas de C */
static uint16_t temp_decimas(void)
{
    uint32_t acum = 0;
    for (uint8_t i = 0; i < 16; i++)
    {
        int16_t r;
        ADCON0 = (uint8_t)((1 << 2) | 0x01);       /* canal AN1, ADC encendido */
        ADCON0 |= 0x02;                            /* GO/DONE */
        while (ADCON0 & 0x02) { }
        r = (int16_t)(((uint16_t)ADRESH << 8) | ADRESL);
        acum += (r < 0) ? 0U : (uint16_t)r;
    }
    return (uint16_t)(((acum >> 4) * VDD_MV) / 4095UL);
}

static void procesar(char *cuerpo)
{
    char resp[PROTO_MAX];
    char *cmd = strtok(cuerpo, ",");
    char *arg = strtok(NULL, ",");
    int   v = (arg != NULL) ? atoi(arg) : 0;

    if (cmd == NULL) { strcpy(resp, "ERR,CMD"); }
    else if (strcmp(cmd, "PWM") == 0 && v >= 0 && v <= 100)
    { pwm_pct = (uint8_t)v; motor_aplicar(); strcpy(resp, "ACK,PWM"); }
    else if (strcmp(cmd, "DIR") == 0 && (v == 0 || v == 1))
    { sentido = (uint8_t)v; motor_aplicar(); strcpy(resp, "ACK,DIR"); }
    else if (strcmp(cmd, "GET") == 0)
    {
        uint16_t t = temp_decimas();
        sprintf(resp, "DAT,%u,%u,%u.%u", (unsigned)pwm_pct, (unsigned)rpm,
                (unsigned)(t / 10), (unsigned)(t % 10));
    }
    else { strcpy(resp, "ERR,CMD"); }
    proto_enviar(uart1_write, resp);
}

void main(void)
{
    char cuerpo[PROTO_MAX];
    configurar();
    motor_aplicar();
    pwm_duty(0);

    while (1)
    {
        if (rx.listo)
        {
            rx.listo = 0;
            if (proto_validar(rx.buf, cuerpo, PROTO_MAX)) { procesar(cuerpo); }
            else { proto_enviar(uart1_write, "ERR,CS"); }
        }
    }
}
