#include "config.h"
#include "lcd.h"

// Tabla de 32 muestras para onda senoidal (valores de 0 a 31)
const uint8_t tabla_seno[32] = {
    16, 19, 22, 24, 27, 29, 30, 31,
    31, 31, 30, 29, 27, 24, 22, 19,
    16, 12,  9,  7,  4,  2,  1,  0,
     0,  0,  1,  2,  4,  7,  9, 12
};

// Variables compartidas con la interrupción
volatile uint8_t modo_actual = 0;
volatile uint8_t paso = 0;
volatile uint8_t valor_dac = 0;
volatile int8_t direccion_tri = 1;

// Escribe el nivel analógico (0 - 31) en el pin RA0 (Pin 2)
static inline void DAC_Write(uint8_t val) {
    // Bit 7 (CVREN=1): Enciende módulo | Bit 6 (CVROE=1): Saca voltaje a RA0
    CVRCON = 0xC0 | (val & 0x1F);
}

// Rutina de Interrupción (Generación de señales en tiempo real)
void __interrupt() ISR(void) {
    if (INTCONbits.TMR0IF) {
        INTCONbits.TMR0IF = 0;
        TMR0L = 150; // Ajusta entre 0 y 255 para variar la frecuencia de salida

        switch (modo_actual) {
            case 0: // 000: Apagado (0V)
                valor_dac = 0;
                break;

            case 1: // 001: Rampa Ascendente (Diente de sierra)
                valor_dac++;
                if (valor_dac > 31) valor_dac = 0;
                break;

            case 2: // 010: Rampa Descendente
                if (valor_dac == 0) valor_dac = 31;
                else valor_dac--;
                break;

            case 3: // 011: Onda Triangular
                if (direccion_tri == 1) {
                    valor_dac++;
                    if (valor_dac >= 31) direccion_tri = -1;
                } else {
                    valor_dac--;
                    if (valor_dac == 0) direccion_tri = 1;
                }
                break;

            case 4: // 100: Onda Cuadrada (50% Duty Cycle)
                paso++;
                if (paso >= 32) paso = 0;
                valor_dac = (paso < 16) ? 31 : 0;
                break;

            case 5: // 101: Onda Senoidal
                paso++;
                if (paso >= 32) paso = 0;
                valor_dac = tabla_seno[paso];
                break;

            case 6: // 110: Rampa Escalonada (4 niveles)
                paso++;
                if (paso >= 32) paso = 0;
                valor_dac = (paso / 8) * 10; // Niveles: 0, 10, 20, 30
                break;

            default: // 111: Nivel DC Medio (~2.5V)
                valor_dac = 16;
                break;
        }
        DAC_Write(valor_dac);
    }
}

void main(void) {
    // 1. Configurar oscilador interno a 16 MHz
    OSCCONbits.IRCF = 0b111;

    // 2. Configurar todos los pines como digitales (RA0 se controla por CVRCON)
    ANCON0 = 0x00;
    ANCON1 = 0x00;

    // 3. Configurar direcciones de puertos
    TRISAbits.TRISA0 = 0; // Pin 2 (RA0) como salida analógica CVREF
    TRISB = 0xFF;         // Puerto B como entrada (DIP Switch en Pines 33, 34, 35)
    TRISD = 0x00;         // Puerto D como salida (LCD 16x02)
    LATD = 0x00;

    // 4. Activar resistencias Pull-Up internas en RB0, RB1 y RB2 (DIP Switch a GND)
    INTCON2bits.RBPU = 0; // Habilita pull-ups del Puerto B
    WPUB = 0x07;          // Activa pull-up en RB0, RB1 y RB2

    // 5. Inicializar DAC (CVREF)
    CVRCON = 0xC0;

    // 6. Configurar Timer0 (Modo 8 bits, Prescaler 1:16)
    T0CON = 0b11000011;
    TMR0L = 150;
    INTCONbits.TMR0IE = 1;
    INTCONbits.GIE = 1;

    // 7. Inicializar LCD
    LCD_Init();
    LCD_SetCursor(1, 1);
    LCD_String("Gen. de Senales ");

    uint8_t modo_anterior = 255;

    while (1) {
        // Leer DIP Switch conectado a GND (~ invierte para que ON = 1 lógico)
        modo_actual = (~PORTB) & 0x07;

        if (modo_actual != modo_anterior) {
            modo_anterior = modo_actual;
            paso = 0;
            valor_dac = 0;
            direccion_tri = 1;

            LCD_SetCursor(2, 1);
            switch (modo_actual) {
                case 0:
                    LCD_String("000: Salida 0V  ");
                    break;
                case 1:
                    LCD_String("001: Rampa Asc. ");
                    break;
                case 2:
                    LCD_String("010: Rampa Desc.");
                    break;
                case 3:
                    LCD_String("011: Triangular ");
                    break;
                case 4:
                    LCD_String("100: Cuadrada   ");
                    break;
                case 5:
                    LCD_String("101: Senoidal   ");
                    break;
                case 6:
                    LCD_String("110: Escalonada ");
                    break;
                case 7:
                    LCD_String("111: DC 2.5V    ");
                    break;
            }
        }
        __delay_ms(50); // Anti-rebote
    }
}