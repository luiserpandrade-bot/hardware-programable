/*
  ALU de 4 bits con DIP switch y LCD 1602 - PIC18F46K80 (XC8, sin MCC)

  Entradas (DIP switch a masa: ON = cerrado a GND = 1 logico; OFF = 0):
    A0..A3  = RB0..RB3  (pines 33, 34, 35, 36)
    B0, B1  = RB4, RB5  (pines 37, 38)
    B2, B3  = RE0, RE1  (pines 8, 9)
    OP0     = RE2       (pin 10)
    OP1, OP2 = RD6, RD7 (pines 29, 30)
  Todos usan pull-up interno: NO hacen falta resistencias externas.

  LCD 1602 (igual que en la Practica 3): RS = RD0 (pin 19), E = RD1 (pin 20),
    D4..D7 = RD2..RD5 (pines 21, 22, 27, 28), R/W a masa.

  Operaciones (OP2 OP1 OP0):
    000 ADD  A + B        100 XOR  A ^ B
    001 SUB  A - B        101 NOT  ~A
    010 AND  A & B        110 SHL  A << 1
    011 OR   A | B        111 SHR  A >> 1
  Banderas: C = acarreo (en SUB: prestamo), Z = resultado cero,
            N = bit 3 del resultado (negativo si se interpreta con signo),
            V = desbordamiento con signo (solo ADD y SUB).

  Importante: RB6/RB7 (pines 39 y 40) son PGC/PGD del programador y aqui no se usan.
*/
#include "Pines.h"
#include "Lcd.h"

#pragma config FOSC = INTIO2
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON       /* NECESARIO para el programador con Arduino Nano */
#pragma config XINST = OFF
#pragma config DEBUG = OFF

typedef struct
{
    uint8_t r;      /* resultado de 4 bits */
    uint8_t c;      /* acarreo / prestamo / bit desplazado hacia fuera */
    uint8_t z;      /* cero */
    uint8_t n;      /* bit 3 del resultado */
    uint8_t v;      /* desbordamiento con signo */
} alu_res_t;

static const char NOMBRE_OP[8][4] = { "ADD", "SUB", "AND", "OR ", "XOR", "NOT", "SHL", "SHR" };

static void configurar(void)
{
    OSCCONbits.IRCF = 0b111;                    /* 16 MHz (el K80 arranca a 8 MHz) */
    while (!OSCCONbits.HFIOFS) { }

    ANCON0 = 0x00;  ANCON1 = 0x00;              /* todos los pines digitales */

    TRISD = 0xC0;                               /* RD0..RD5 salidas (LCD); RD6, RD7 entradas */
    LATD  = 0xC0;                               /* latch en 1 en RD6, RD7: activa su pull-up */
    TRISB = 0xFF;                               /* PORTB entradas */
    INTCON2 &= 0x7F;                            /* RBPU = 0 */
    WPUB  = 0x3F;                               /* pull-up solo en RB0..RB5 (RB6, RB7 son del programador) */
    TRISE |= 0x07;                              /* RE0..RE2 entradas (RE3 es MCLR) */
    LATE  |= 0x07;                              /* latch en 1: activa su pull-up */
    PADCFG1 = 0xC0;                             /* RDPU = 1 y REPU = 1: habilita pull-up de PORTD y PORTE */
}

/* Un DIP switch cerrado lee 0 en el pin: se invierte para que ON = 1 */
static uint8_t leer_a(void)
{
    return (uint8_t)(~PORTB) & 0x0F;
}

static uint8_t leer_b(void)
{
    uint8_t pb = (uint8_t)(~PORTB);
    uint8_t pe = (uint8_t)(~PORTE);
    return (uint8_t)(((pb >> 4) & 0x03) | ((pe & 0x03) << 2));
}

static uint8_t leer_op(void)
{
    uint8_t pe = (uint8_t)(~PORTE);
    uint8_t pd = (uint8_t)(~PORTD);
    return (uint8_t)(((pe >> 2) & 0x01) | (((pd >> 6) & 0x01) << 1) | (((pd >> 7) & 0x01) << 2));
}

/* ALU: a y b de 4 bits. Las banderas siguen las definiciones del encabezado */
static alu_res_t alu(uint8_t op, uint8_t a, uint8_t b)
{
    alu_res_t x;
    uint8_t t;
    x.c = 0;  x.v = 0;
    a &= 0x0F;  b &= 0x0F;

    switch (op)
    {
        case 0:                                         /* ADD */
            t = (uint8_t)(a + b);
            x.r = t & 0x0F;
            x.c = (t > 15) ? 1 : 0;
            x.v = (((a ^ x.r) & (b ^ x.r) & 0x08) != 0) ? 1 : 0;
            break;
        case 1:                                         /* SUB */
            x.r = (uint8_t)(a - b) & 0x0F;
            x.c = (a < b) ? 1 : 0;
            x.v = (((a ^ b) & (a ^ x.r) & 0x08) != 0) ? 1 : 0;
            break;
        case 2:  x.r = a & b;  break;                   /* AND */
        case 3:  x.r = a | b;  break;                   /* OR  */
        case 4:  x.r = a ^ b;  break;                   /* XOR */
        case 5:  x.r = (uint8_t)(~a) & 0x0F;  break;    /* NOT */
        case 6:  x.r = (uint8_t)(a << 1) & 0x0F;  x.c = (a >> 3) & 1;  break;   /* SHL */
        default: x.r = a >> 1;  x.c = a & 1;  break;                            /* SHR */
    }
    x.z = (x.r == 0) ? 1 : 0;
    x.n = (x.r >> 3) & 1;
    return x;
}

static void bin4(char *s, uint8_t v)
{
    for (uint8_t i = 0; i < 4; i++) { s[i] = ((v >> (3 - i)) & 1) ? '1' : '0'; }
}

static void mostrar(uint8_t a, uint8_t b, uint8_t op, alu_res_t x)
{
    char l[17];

    /* Fila 0: "A=1010 B=0110" */
    l[0] = 'A'; l[1] = '='; bin4(&l[2], a);
    l[6] = ' '; l[7] = 'B'; l[8] = '='; bin4(&l[9], b);
    l[13] = ' '; l[14] = ' '; l[15] = ' '; l[16] = '\0';
    lcd_gotoxy(0, 0);  lcd_puts(l);

    /* Fila 1: "ADD R=0000 CZNV" (cada bandera aparece como letra si esta activa, o '-') */
    l[0] = NOMBRE_OP[op][0]; l[1] = NOMBRE_OP[op][1]; l[2] = NOMBRE_OP[op][2]; l[3] = ' ';
    l[4] = 'R'; l[5] = '='; bin4(&l[6], x.r);
    l[10] = ' ';
    l[11] = x.c ? 'C' : '-';
    l[12] = x.z ? 'Z' : '-';
    l[13] = x.n ? 'N' : '-';
    l[14] = x.v ? 'V' : '-';
    l[15] = ' ';  l[16] = '\0';
    lcd_gotoxy(0, 1);  lcd_puts(l);
}

void main(void)
{
    uint8_t a, b, op, a2, b2, op2;
    uint8_t a_ant = 0xFF, b_ant = 0xFF, op_ant = 0xFF;      /* valores imposibles: fuerzan el primer refresco */

    configurar();
    lcd_init();

    while (1)
    {
        a = leer_a();  b = leer_b();  op = leer_op();
        __delay_ms(10);                                     /* antirrebote: la lectura debe repetirse */
        a2 = leer_a();  b2 = leer_b();  op2 = leer_op();

        if (a == a2 && b == b2 && op == op2)
        {
            if (a != a_ant || b != b_ant || op != op_ant)   /* solo se refresca si algo cambio */
            {
                mostrar(a, b, op, alu(op, a, b));
                a_ant = a;  b_ant = b;  op_ant = op;
            }
        }
    }
}