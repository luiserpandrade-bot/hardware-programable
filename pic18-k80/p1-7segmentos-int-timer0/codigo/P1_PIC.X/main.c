/*
  Práctica N.º 1 adaptada al PIC18F46K80:
  secuencias en display de 7 segmentos (cátodo común), microswitch, INT0/INT1 y Timer0.

  Cambia PARTE para elegir:
    PARTE 1 -> velocidad fija con __delay_ms()  (esperas activas)
    PARTE 2 -> velocidad variable con Timer0 (10 ms) e interrupciones INT0/INT1

  Conexiones (PDIP de 40 pines):
    Segmentos a..g -> RD0..RD6 = pines 19, 20, 21, 22, 27, 28, 29  (resistencia de 470 ohm cada uno)
    Punto decimal  -> RD7 = pin 30 (opcional)
    SW0 (microswitch) -> RB4 = pin 37, a masa
    SW1 (microswitch) -> RB5 = pin 38, a masa
    BTN_INC (pulsante) -> RB0/INT0 = pin 33, a masa
    BTN_DEC (pulsante) -> RB1/INT1 = pin 34, a masa
    Cátodo común del display a masa.
*/
#include <xc.h>
#include <stdint.h>

#define PARTE 2          /* <-- cambiar a 2 para la parte 2 */

/* Bits de configuración (los mismos de la Práctica 0).
   Si XC8 rechaza algún nombre, generalos con Window > Target Memory Views > Configuration Bits */
#pragma config FOSC = INTIO2    /* oscilador interno, RA6 y RA7 como E/S                */
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON       /* NECESARIO para este programador                      */
#pragma config XINST = OFF
#pragma config DEBUG = OFF

#define _XTAL_FREQ 16000000UL

/* Patrón gfedcba para cátodo común: bit0 = a ... bit6 = g */
static const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66,
                                0x6D, 0x7D, 0x07, 0x7F, 0x6F};
/* Secuencia 2: un segmento recorre el contorno a-b-c-d-e-f */
static const uint8_t GIRO[6] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20};

#define SW0  PORTBbits.RB4
#define SW1  PORTBbits.RB5

static void configurar(void)
{
    OSCCONbits.IRCF = 0b111;          /* HF-INTOSC a 16 MHz (el K80 arranca a 8 MHz) */
    while (!OSCCONbits.HFIOFS) { }

    /* El K80 arranca con los pines analógicos en modo analógico (ANCON = 0xFF):
       en ese modo una entrada digital se lee siempre como 0.
       ANCON1 controla AN8..AN14: RB1 (AN8), RB4 (AN9), RB0 (AN10) y RD0..RD3 (AN11..AN14). */
    ANCON1 = 0x00;

    TRISD = 0x00;                     /* PORTD: salidas (segmentos) */
    LATD  = 0x00;
    TRISB |= 0x33;                    /* RB0, RB1, RB4, RB5: entradas */

    /* Pull-up de PORTB: RBPU (INTCON2<7>) = 0 los habilita en general
       y WPUB elige cuáles: RB0, RB1, RB4 y RB5 -> 0x33 */
    INTCON2 &= 0x7F;
    WPUB = 0x33;
}

static uint8_t leer_selector(void)
{
    /* SW1:SW0 con pull-up: abierto = 1, cerrado = 0 -> se invierte */
    uint8_t s = 0;
    if (SW0 == 0) { s |= 0x01; }
    if (SW1 == 0) { s |= 0x02; }
    return (s > 2) ? 2 : s;           /* 3 se trata como 2 */
}

static uint8_t siguiente_patron(uint8_t sec, uint8_t paso)
{
    uint8_t p;
    switch (sec)
    {
        case 0:  p = SEG[paso % 10];        break;   /* 0,1,...,9 */
        case 1:  p = SEG[9 - (paso % 10)];  break;   /* 9,8,...,0 */
        default: p = GIRO[paso % 6];        break;   /* giro de segmento */
    }
    return p;
}

#if PARTE == 1
/* ------------------------------------------------------------------ */
void main(void)
{
    uint8_t paso = 0;
    configurar();
    while (1)
    {
        LATD = siguiente_patron(leer_selector(), paso);
        paso++;
        __delay_ms(500);              /* parte 1: velocidad fija */
    }
}

#else
/* ------------------------------------------------------------------ */
#define TICKS_MIN    5U               /*   50 ms por paso (velocidad máxima) */
#define TICKS_MAX    100U             /* 1000 ms por paso (velocidad mínima) */
#define TICKS_DELTA  5U

/* Timer0, 16 bits, Fosc/4 = 4 MHz, prescaler 1:16 -> 250 kHz (4 us por cuenta).
   10 ms = 2500 cuentas -> recarga 65536 - 2500 = 63036 = 0xF63C */
#define TMR0_RECARGA_H  0xF6
#define TMR0_RECARGA_L  0x3C

static volatile uint8_t ticks_por_paso = 50;   /* 500 ms iniciales */
static volatile uint8_t ticks = 0;
static volatile uint8_t avanzar = 0;

/* Con IPEN = 0 todas las interrupciones usan este único vector (0x0008) */
void __interrupt() isr(void)
{
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF)      /* cada 10 ms */
    {
        TMR0H = TMR0_RECARGA_H;                      /* primero el byte alto, luego el bajo */
        TMR0L = TMR0_RECARGA_L;
        INTCONbits.TMR0IF = 0;
        ticks++;
        if (ticks >= ticks_por_paso) { ticks = 0; avanzar = 1; }
    }
    if (INTCONbits.INT0IE && INTCONbits.INT0IF)      /* RB0: más rápido */
    {
        INTCONbits.INT0IF = 0;
        if (ticks_por_paso > TICKS_MIN) { ticks_por_paso -= TICKS_DELTA; }
    }
    if (INTCON3bits.INT1IE && INTCON3bits.INT1IF)    /* RB1: más lento */
    {
        INTCON3bits.INT1IF = 0;
        if (ticks_por_paso < TICKS_MAX) { ticks_por_paso += TICKS_DELTA; }
    }
}

void main(void)
{
    uint8_t paso = 0;
    configurar();

    /* Timer0: 16 bits, reloj interno, prescaler 1:16 (T0PS = 011), todavía apagado */
    T0CON = 0x03;
    TMR0H = TMR0_RECARGA_H;
    TMR0L = TMR0_RECARGA_L;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;

    /* INT0 e INT1 por flanco de bajada (INTEDGx = 0) */
    INTCON2bits.INTEDG0 = 0;
    INTCON2bits.INTEDG1 = 0;
    INTCONbits.INT0IF = 0;
    INTCON3bits.INT1IF = 0;
    INTCONbits.INT0IE = 1;
    INTCON3bits.INT1IE = 1;

    RCONbits.IPEN = 0;                /* sin prioridades de interrupción */
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    T0CONbits.TMR0ON = 1;             /* arranca Timer0 */

    while (1)
    {
        if (avanzar)                  /* bandera puesta por la ISR */
        {
            avanzar = 0;
            LATD = siguiente_patron(leer_selector(), paso);
            paso++;
        }
    }
}
#endif
