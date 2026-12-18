/*
  Practica N.o 3 adaptada al PIC18F46K80: motor DC con L298N (PWM por CCP2),
  rpm con Hall + Timer1 como contador, LCD 16x2 y teclado 4x4.  Sin MCC.

  Conexiones (PDIP de 40 pines):
    LCD:      RS = RD0 (pin 19), E = RD1 (20), D4..D7 = RD2..RD5 (21, 22, 27, 28), R/W a masa
    Teclado:  filas RB0..RB3 (pines 33, 34, 35, 36), columnas RB4..RB7 (pines 37, 38, 39, 40)
    L298N:    ENA = RC2/CCP2 (pin 17), IN1 = RC3 (pin 18), IN2 = RC4 (pin 23)
    Hall:     salida del A3144 -> RA5/T1CKI (pin 7), con 10 k a 5 V
*/
#include <stdio.h>
#include "Pines.h"
#include "Lcd.h"
#include "Teclado.h"

#pragma config FOSC = INTIO2
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON       /* NECESARIO para el programador con Arduino Nano */
#pragma config XINST = OFF
#pragma config DEBUG = OFF

#define PPR 1UL                         /* pulsos Hall por vuelta */
#define TMR0_RECARGA_H  0xF6            /* 65536 - 2500 = 63036 = 0xF63C -> 10 ms */
#define TMR0_RECARGA_L  0x3C

typedef enum { PARADO, MARCHA, PAUSA } estado_t;

static volatile uint16_t rpm = 0;
static volatile uint8_t  seg_restantes = 0;
static volatile uint8_t  tick_1s = 0;
static uint8_t  vel_pct = 50, t_marcha = 10, t_paro = 5, sentido = 0;
static estado_t estado = PARADO;

/* Timer0 cada 10 ms: ventana de 1 s para rpm y cuenta de segundos */
void __interrupt() isr(void)
{
    static uint8_t  n = 0;
    static uint16_t previo = 0;

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF)
    {
        TMR0H = TMR0_RECARGA_H;
        TMR0L = TMR0_RECARGA_L;
        INTCONbits.TMR0IF = 0;

        n++;
        if (n >= 100)
        {
            uint16_t ahora;
            uint16_t pulsos;
            n = 0;
            ahora = TMR1L;                          /* primero el byte bajo (RD16 = 1) */
            ahora |= (uint16_t)((uint16_t)TMR1H << 8);
            pulsos = (uint16_t)(ahora - previo);    /* diferencia: no hace falta poner a cero */
            previo = ahora;
            rpm = (uint16_t)(((uint32_t)pulsos * 60UL) / PPR);
            if (seg_restantes > 0) { seg_restantes--; }
            tick_1s = 1;
        }
    }
}

static void configurar(void)
{
    OSCCONbits.IRCF = 0b111;                    /* 16 MHz (el K80 arranca a 8 MHz) */
    while (!OSCCONbits.HFIOFS) { }

    ANCON0 = 0x00;                              /* todo digital: RA5 (T1CKI) es AN4 */
    ANCON1 = 0x00;                              /* RB0, RB1, RB4 y RD0..RD3 digitales */

    TRISD = 0xC0;  LATD = 0x00;                 /* RD0..RD5 salidas (LCD) */
    TRISB = 0xF0;  LATB = 0x0F;                 /* filas salida (en 1), columnas entrada */
    INTCON2 &= 0x7F;                            /* RBPU = 0 */
    WPUB = 0xF0;                                /* pull-up en las columnas */
    TRISC &= 0xE3;  LATC &= 0xE3;               /* RC2 (PWM), RC3, RC4 salidas */
    TRISAbits.TRISA5 = 1;                       /* entrada del sensor Hall */

    PR2 = 249;                                  /* PWM de 1 kHz */
    T2CON = 0x06;                               /* Timer2 encendido, prescaler 1:16 */
    CCPR2L = 0;
    CCP2CON = 0x0C;                             /* CCP2 en modo PWM, ciclo util 0 */

    T1CON = 0x83;                               /* Timer1: reloj en T1CKI, 1:1, sincronizado, 16 bits */
    TMR1H = 0;  TMR1L = 0;

    T0CON = 0x03;                               /* Timer0: 16 bits, Fosc/4, prescaler 1:16 */
    TMR0H = TMR0_RECARGA_H;  TMR0L = TMR0_RECARGA_L;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    RCONbits.IPEN = 0;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    T0CONbits.TMR0ON = 1;
}

/* Ciclo util de 10 bits: 0..1000 = 0..100 % (4 x (PR2 + 1) = 1000) */
static void pwm_duty(uint16_t d)
{
    CCPR2L = (uint8_t)(d >> 2);
    CCP2CON = (uint8_t)(0x0C | ((d & 0x03U) << 4));
}

static void motor_aplicar(uint8_t pct, uint8_t dir)
{
    if (dir) { IN1 = 1; IN2 = 0; } else { IN1 = 0; IN2 = 1; }
    pwm_duty((uint16_t)pct * 10U);
}

static void motor_detener(void) { pwm_duty(0); IN1 = 0; IN2 = 0; }

static void mostrar(void)
{
    char l[17];
    sprintf(l, "V:%3u%% RPM:%4u", (unsigned)vel_pct, (unsigned)rpm);
    lcd_gotoxy(0, 0);  lcd_puts(l);
    sprintf(l, "M%2us P%2us %c %c%2u", (unsigned)t_marcha, (unsigned)t_paro,
            sentido ? '>' : '<',
            (estado == MARCHA) ? 'R' : (estado == PAUSA) ? 'P' : 'S',
            (unsigned)seg_restantes);
    lcd_gotoxy(0, 1);  lcd_puts(l);
}

void main(void)
{
    uint8_t entrada = 0;                 /* numero que se esta tecleando */
    configurar();
    lcd_init();
    motor_detener();
    mostrar();

    while (1)
    {
        char k = teclado_leer();
        if (k >= '0' && k <= '9')
        {
            entrada = (uint8_t)(entrada * 10 + (k - '0'));
            if (entrada > 100) { entrada = 100; }
        }
        else if (k == 'A') { vel_pct = entrada;  entrada = 0; }
        else if (k == 'B') { t_marcha = entrada; entrada = 0; }
        else if (k == 'C') { t_paro = entrada;   entrada = 0; }
        else if (k == 'D') { sentido = !sentido; }
        else if (k == '*') { entrada = 0; }
        else if (k == '#')                       /* arranca o detiene el ciclo */
        {
            if (estado == PARADO) { estado = MARCHA; seg_restantes = t_marcha; motor_aplicar(vel_pct, sentido); }
            else                  { estado = PARADO; motor_detener(); }
        }

        if (tick_1s)                             /* maquina de estados marcha-paro */
        {
            tick_1s = 0;
            if (estado == MARCHA && seg_restantes == 0)
            { estado = PAUSA;  seg_restantes = t_paro;   motor_detener(); }
            else if (estado == PAUSA && seg_restantes == 0)
            { estado = MARCHA; seg_restantes = t_marcha; motor_aplicar(vel_pct, sentido); }
            mostrar();
        }
    }
}