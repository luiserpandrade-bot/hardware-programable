/*
  Practica N.o 2 adaptada al PIC18F46K80: voltimetro 0-5 V en 3 displays multiplexados
  (parte 1) y LM35 / LDR con selector (parte 2).  Sin MCC: registros directos.

  PARTE 1 -> voltimetro en AN0          PARTE 2 -> selector: voltaje / temperatura / luz

  Conexiones (PDIP de 40 pines):
    RD0..RD6 = segmentos a..g (pines 19,20,21,22,27,28,29), RD7 = punto (pin 30)
      -> 470 ohm por segmento, los tres displays en paralelo (catodos a los colectores)
    RE0, RE1, RE2 = DIG1, DIG2, DIG3 (pines 8, 9, 10) -> 1 k a la base de cada 2N2222
    RA0/AN0 = potenciometro (pin 2)   RA1/AN1 = LM35 (pin 3)   RA2/AN2 = LDR (pin 4)
    RB4 = SW0 (pin 37), RB5 = SW1 (pin 38): microswitch a masa
*/
#include <xc.h>
#include <stdint.h>

#define PARTE 2          /* <-- 1 o 2 */

#pragma config FOSC = INTIO2
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON       /* NECESARIO para el programador con Arduino Nano */
#pragma config XINST = OFF
#pragma config DEBUG = OFF

#define _XTAL_FREQ 16000000UL
/* VDD es la referencia del ADC: MEDIR VDD con el multimetro (pin 11 a pin 12) y poner aqui el valor en mV */
#define VDD_MV     5000UL

#define DIG1  LATEbits.LATE0
#define DIG2  LATEbits.LATE1
#define DIG3  LATEbits.LATE2
#define SW0   PORTBbits.RB4
#define SW1   PORTBbits.RB5

static void configurar(void)
{
    OSCCONbits.IRCF = 0b111;          /* 16 MHz (el K80 arranca a 8 MHz) */
    while (!OSCCONbits.HFIOFS) { }

    ANCON0 = 0x07;                    /* AN0..AN2 analogicos; AN5..AN7 (RE0..RE2) digitales */
    ANCON1 = 0x00;                    /* RB0, RB1, RB4 y RD0..RD3 digitales */
    TRISA |= 0x07;                    /* RA0..RA2 entradas */
    TRISD = 0x00;  LATD = 0x00;       /* segmentos */
    TRISE &= 0xF8; LATE &= 0xF8;      /* RE0..RE2 salidas (RE3 es MCLR) */
    TRISB |= 0x30;                    /* RB4, RB5 entradas */
    INTCON2 &= 0x7F;                  /* RBPU = 0: habilita pull-up de PORTB */
    WPUB = 0x30;                      /* pull-up en RB4 y RB5 */

    ADCON1 = 0x00;                    /* VREF+ = AVDD, VREF- = AVSS, canal negativo = AVSS */
    ADCON2 = 0xBD;                    /* ADFM=1, ACQT=111 (20 TAD), ADCS=101 (Fosc/16 = 1 us) */
    ADCON0 = 0x01;                    /* ADC encendido */
}

/* Una conversion de 12 bits del canal indicado (0..4095) */
static uint16_t leer_adc(uint8_t canal)
{
    int16_t r;
    ADCON0 = (uint8_t)((canal << 2) | 0x01);    /* CHS<4:0> = canal, ADON = 1 */
    ADCON0 |= 0x02;                             /* GO/DONE = 1: adquiere 20 TAD y convierte 14 TAD */
    while (ADCON0 & 0x02) { }
    r = (int16_t)(((uint16_t)ADRESH << 8) | ADRESL);
    return (r < 0) ? 0 : (uint16_t)r;           /* el resultado es en complemento a dos */
}

/* Promedio de 16 conversiones, en milivoltios */
static uint16_t leer_mV(uint8_t canal)
{
    uint32_t acum = 0;
    for (uint8_t i = 0; i < 16; i++) { acum += leer_adc(canal); }
    acum >>= 4;                                 /* /16 */
    return (uint16_t)((acum * VDD_MV) / 4095UL);
}

#define TMR0_RECARGA_H  0xFF            /* 65536 - 250 = 65286 = 0xFF06 -> 1 ms */
#define TMR0_RECARGA_L  0x06

static const uint8_t SEG[10] = {0x3F,0x06,0x5B,0x4F,0x66,
                                0x6D,0x7D,0x07,0x7F,0x6F};
static volatile uint8_t dig[3];         /* centenas, decenas, unidades */
static volatile uint8_t punto = 3;      /* digito con punto (3 = ninguno) */

/* Timer0 cada 1 ms: apaga todo, carga el patron, enciende un digito */
void __interrupt() isr(void)
{
    static uint8_t k = 0;
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF)
    {
        TMR0H = TMR0_RECARGA_H;                 /* primero el byte alto */
        TMR0L = TMR0_RECARGA_L;
        INTCONbits.TMR0IF = 0;

        DIG1 = 0; DIG2 = 0; DIG3 = 0;           /* evita fantasmas */
        LATD = SEG[dig[k]] | ((k == punto) ? 0x80 : 0x00);
        if (k == 0)      { DIG1 = 1; }
        else if (k == 1) { DIG2 = 1; }
        else             { DIG3 = 1; }
        k++;
        if (k >= 3) { k = 0; }
    }
}

static void iniciar_timer0(void)
{
    T0CON = 0x03;                       /* 16 bits, Fosc/4, prescaler 1:16, apagado */
    TMR0H = TMR0_RECARGA_H;
    TMR0L = TMR0_RECARGA_L;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    RCONbits.IPEN = 0;                  /* un solo vector de interrupcion */
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    T0CONbits.TMR0ON = 1;
}

/* Separa un valor de 0..999 en tres digitos */
static void a_bcd(uint16_t v)
{
    if (v > 999) { v = 999; }
    dig[0] = (uint8_t)(v / 100);
    dig[1] = (uint8_t)((v / 10) % 10);
    dig[2] = (uint8_t)(v % 10);
}

#if PARTE == 1
void main(void)
{
    configurar();
    iniciar_timer0();
    punto = 0;                                  /* formato X.YZ */

    while (1)
    {
        uint16_t mv = leer_mV(0);               /* AN0 */
        a_bcd(mv / 10);                         /* centivoltios: 0..500 */
        __delay_ms(100);                        /* 10 lecturas por segundo */
    }
}
#else
typedef enum { VAR_VOLT = 0, VAR_TEMP = 1, VAR_LUZ = 2 } variable_t;

static variable_t leer_selector(void)
{
    uint8_t s = 0;
    if (SW0 == 0) { s |= 0x01; }
    if (SW1 == 0) { s |= 0x02; }
    return (s > 2) ? VAR_LUZ : (variable_t)s;
}

void main(void)
{
    uint16_t mv;
    configurar();
    iniciar_timer0();

    while (1)
    {
        switch (leer_selector())
        {
            case VAR_VOLT:                      /* 0.00 .. 5.00 V */
                mv = leer_mV(0);
                punto = 0;  a_bcd(mv / 10);
                break;
            case VAR_TEMP:                      /* 00.0 .. 99.9 C : 10 mV/C */
                mv = leer_mV(1);
                punto = 1;  a_bcd(mv);          /* 253 mV -> "25.3" */
                break;
            default:                            /* luz: 0..100 % de VDD */
                mv = leer_mV(2);
                punto = 3;  a_bcd((uint16_t)(((uint32_t)mv * 100UL) / VDD_MV));
                break;
        }
        __delay_ms(100);
    }
}
#endif
