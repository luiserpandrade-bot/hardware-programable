#include "pines.h"
#include "lcd.h"

// Variables globales compartidas con interrupciones
volatile uint16_t hall_pulsos = 0;
volatile uint16_t ms_contador = 0;
volatile uint8_t flag_1seg = 0;

// Buffer de recepción UART (Bluetooth)
#define RX_BUFFER_SIZE 20
volatile char rx_buffer[RX_BUFFER_SIZE];
volatile uint8_t rx_index = 0;
volatile uint8_t comando_listo = 0;

// Variables de estado del sistema
uint8_t pwm_porcentaje = 0;   // 0 a 100%
char direccion = 'S';         // 'F' (Adelante), 'R' (Reversa), 'S' (Stop)
uint16_t rpm_actual = 0;
float temperatura_c = 0.0;

// --- INICIALIZACIÓN DE PERIFÉRICOS ---

void Oscillator_Init(void) {
    OSCCONbits.IRCF = 0b111; // Oscilador interno a 16 MHz
    OSCCONbits.SCS = 0b10;   // Seleccionar bloque oscilador interno
}

void Ports_Init(void) {
    // Desactivar entradas analógicas en todos los puertos excepto AN0 (RA0)
    ANCON0 = 0x01; // Solo AN0 analógico
    ANCON1 = 0x00; // Todo digital

    // Puerto A: RA0 entrada (LM35)
    TRISAbits.TRISA0 = 1;

    // Puerto B: RB0 entrada (Sensor Hall INT0)
    TRISBbits.TRISB0 = 1;
    INTCON2bits.RBPU = 0; // Habilitar pull-ups internos en PORTB

    // Puerto C: RC0, RC1 salidas (IN1, IN2), RC2 salida (PWM), RC6 salida (TX), RC7 entrada (RX)
    TRISCbits.TRISC0 = 0;
    TRISCbits.TRISC1 = 0;
    TRISCbits.TRISC2 = 0;
    TRISCbits.TRISC6 = 0;
    TRISCbits.TRISC7 = 1;

    MOTOR_IN1 = 0;
    MOTOR_IN2 = 0;
}

void UART1_Init(void) {
    // Baud Rate = 9600 con Fosc = 16 MHz -> SPBRG = 103 (BRGH=1, BRG16=0)
    TXSTA1bits.BRGH = 1;
    BAUDCON1bits.BRG16 = 0;
    SPBRG1 = 103;

    TXSTA1bits.SYNC = 0;    // Modo asíncrono
    RCSTA1bits.SPEN = 1;    // Habilitar puerto serial
    TXSTA1bits.TXEN = 1;    // Habilitar transmisión
    RCSTA1bits.CREN = 1;    // Habilitar recepción continua

    PIE1bits.RC1IE = 1;     // Habilitar interrupción por recepción UART
}

void UART1_WriteChar(char data) {
    while (!TXSTA1bits.TRMT);
    TXREG1 = data;
}

void UART1_WriteString(const char *str) {
    while (*str) {
        UART1_WriteChar(*str++);
    }
}

void PWM_Init(void) {
    // Frecuencia PWM ~ 1 kHz con Fosc = 16 MHz y Prescaler Timer2 = 16
    // PR2 = [16MHz / (4 * 16 * 1000Hz)] - 1 = 249
    PR2 = 249;
    CCP2CONbits.CCP2M = 0b1100; // Modo PWM en CCP2 (RC2)
    CCPTMRSbits.C2TSEL = 0;     // Timer2 como fuente para CCP2
    T2CONbits.T2CKPS = 0b10;    // Prescaler 1:16
    CCPR2L = 0;                 // Ciclo útil inicial 0%
    T2CONbits.TMR2ON = 1;       // Encender Timer2
}

void PWM_SetDuty(uint8_t porcentaje) {
    if (porcentaje > 100) porcentaje = 100;
    pwm_porcentaje = porcentaje;
    // Resolución máxima con PR2=249 es 1000 pasos (10 bits)
    uint16_t duty = ((uint32_t)porcentaje * 1000) / 100;
    CCPR2L = (uint8_t)(duty >> 2);
    CCP2CONbits.DC2B = duty & 0x03;
}

void ADC_Init(void) {
    ADCON1bits.VCFG = 0b00;  // Vref+ = VDD (5V), Vref- = VSS (0V)
    ADCON2bits.ADFM = 1;     // Justificado a la derecha (12 bits: 0 a 4095)
    ADCON2bits.ACQT = 0b100; // Tiempo de adquisición 8 TAD
    ADCON2bits.ADCS = 0b101; // Reloj ADC Fosc/16
    ADCON0bits.CHS = 0b00000;// Canal AN0 (RA0)
    ADCON0bits.ADON = 1;     // Encender módulo ADC
}

uint16_t ADC_Read(void) {
    ADCON0bits.GO = 1;
    while (ADCON0bits.GO);
    return ((uint16_t)ADRESH << 8) | ADRESL;
}

void Timer0_And_INT0_Init(void) {
    // Interrupción externa INT0 (RB0 - Sensor Hall)
    INTCON2bits.INTEDG0 = 0; // Flanco de bajada (el A3144 es colector abierto)
    INTCONbits.INT0IF = 0;
    INTCONbits.INT0IE = 1;

    // Timer0 configurado para desbordar cada 1 ms (Fosc/4 = 4 MHz)
    // Con Prescaler 1:16 -> 250 kHz (4 us por tick). 250 ticks = 1 ms
    T0CONbits.T08BIT = 1;    // Modo 8 bits
    T0CONbits.T0CS = 0;      // Reloj interno
    T0CONbits.PSA = 0;       // Asignar prescaler
    T0CONbits.T0PS = 0b011;  // Prescaler 1:16
    TMR0L = 6;               // 256 - 250 = 6
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    T0CONbits.TMR0ON = 1;

    // Habilitar interrupciones globales
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

// --- RUTINA DE INTERRUPCIONES ---

void __interrupt() ISR(void) {
    // 1. Sensor Hall en RB0
    if (INTCONbits.INT0IF) {
        hall_pulsos++;
        INTCONbits.INT0IF = 0;
    }

    // 2. Base de tiempo de 1 ms (Timer0)
    if (INTCONbits.TMR0IF) {
        TMR0L = 6;
        ms_contador++;
        if (ms_contador >= 1000) { // Ha pasado 1 segundo
            ms_contador = 0;
            flag_1seg = 1;
        }
        INTCONbits.TMR0IF = 0;
    }

    // 3. Recepción Bluetooth (UART1)
    if (PIR1bits.RC1IF) {
        if (RCSTA1bits.OERR) { // Limpiar error de desbordamiento si ocurre
            RCSTA1bits.CREN = 0;
            RCSTA1bits.CREN = 1;
        }
        char dato = RCREG1;
        if (dato == '\n' || dato == '\r') {
            if (rx_index > 0) {
                rx_buffer[rx_index] = '\0';
                comando_listo = 1;
                rx_index = 0;
            }
        } else if (rx_index < (RX_BUFFER_SIZE - 1)) {
            rx_buffer[rx_index++] = dato;
        }
    }
}

// --- PROCESAMIENTO DE COMANDOS Y TELEMETRÍA ---

void Set_Motor_Dir(char dir) {
    direccion = dir;
    switch (dir) {
        case 'F': // Adelante (Forward)
            MOTOR_IN1 = 1;
            MOTOR_IN2 = 0;
            break;
        case 'R': // Reversa (Reverse)
            MOTOR_IN1 = 0;
            MOTOR_IN2 = 1;
            break;
        default:  // Detenido (Stop)
            direccion = 'S';
            MOTOR_IN1 = 0;
            MOTOR_IN2 = 0;
            PWM_SetDuty(0);
            break;
    }
}

void Procesar_Comando(void) {
    // Formatos esperados: "P75" (PWM 75%), "DF" (Dir Forward), "DR" (Dir Reverse), "DS" (Stop)
    if (rx_buffer[0] == 'P' || rx_buffer[0] == 'p') {
        int val = atoi((const char *)&rx_buffer[1]);
        if (val >= 0 && val <= 100) {
            PWM_SetDuty((uint8_t)val);
        }
    } else if (rx_buffer[0] == 'D' || rx_buffer[0] == 'd') {
        char d = rx_buffer[1];
        if (d >= 'a' && d <= 'z') d -= 32; // Convertir a mayúscula
        Set_Motor_Dir(d);
    }
}

void main(void) {
    char linea_lcd[17];
    char telemetria_bt[64];

    Oscillator_Init();
    Ports_Init();
    LCD_Init();
    UART1_Init();
    PWM_Init();
    ADC_Init();
    Timer0_And_INT0_Init();

    LCD_SetCursor(1, 0);
    LCD_String("Telemetria Motor");
    LCD_SetCursor(2, 0);
    LCD_String("Esperando BT...");
    __delay_ms(1500);
    LCD_Clear();

    while (1) {
        // Revisar si llegó un comando desde el teléfono
        if (comando_listo) {
            Procesar_Comando();
            comando_listo = 0;
        }

        // Ejecutar cada 1 segundo: calcular RPM, leer LM35, actualizar LCD y enviar por BT
        if (flag_1seg) {
            flag_1seg = 0;

            // 1. Calcular RPM (asumiendo 1 imán en el eje: pulsos/seg * 60)
            INTCONbits.INT0IE = 0;
            uint16_t pulsos = hall_pulsos;
            hall_pulsos = 0;
            INTCONbits.INT0IE = 1;
            rpm_actual = pulsos * 60;

            // 2. Leer temperatura LM35 (ADC 12 bits: 5000 mV / 4096 pasos, LM35 = 10 mV/°C)
            uint16_t adc_raw = ADC_Read();
            temperatura_c = (adc_raw * 500.0f) / 4096.0f;

            // 3. Actualizar LCD 1602
            sprintf(linea_lcd, "PWM:%3u%% Dir:%c  ", pwm_porcentaje, direccion);
            LCD_SetCursor(1, 0);
            LCD_String(linea_lcd);

            sprintf(linea_lcd, "RPM:%4u T:%2.1fC", rpm_actual, temperatura_c);
            LCD_SetCursor(2, 0);
            LCD_String(linea_lcd);

            // 4. Enviar telemetría al teléfono por Bluetooth
            sprintf(telemetria_bt, "PWM: %u%% | DIR: %c | RPM: %u | TEMP: %.1f C\r\n",
                    pwm_porcentaje, direccion, rpm_actual, temperatura_c);
            UART1_WriteString(telemetria_bt);
        }
    }
}