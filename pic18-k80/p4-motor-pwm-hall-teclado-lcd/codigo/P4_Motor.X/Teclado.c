#include "Pines.h"
#include "Teclado.h"

/* Filas: RB0..RB3 (salidas). Columnas: RB4..RB7 (entradas con pull-up) */
static const char MAPA[4][4] = { {'1','2','3','A'}, {'4','5','6','B'},
                                 {'7','8','9','C'}, {'*','0','#','D'} };

static void fila_activa(uint8_t f)     /* pone en 0 solo la fila f */
{
    LATB = (uint8_t)((LATB | 0x0F) & ~(1U << f));
}

static uint8_t columna_pulsada(void)   /* 0..3, o 4 si ninguna */
{
    uint8_t c = (uint8_t)((PORTB >> 4) & 0x0F);
    for (uint8_t i = 0; i < 4; i++)
    {
        if (((c >> i) & 1U) == 0U) { return i; }
    }
    return 4;
}

/* Devuelve la tecla pulsada (una sola vez por pulsacion) o 0 si no hay */
char teclado_leer(void)
{
    for (uint8_t f = 0; f < 4; f++)
    {
        fila_activa(f);
        __delay_us(5);                             /* asentamiento de las lineas */
        uint8_t c = columna_pulsada();
        if (c < 4)
        {
            __delay_ms(20);                        /* antirrebote */
            if (columna_pulsada() != c) { return 0; }
            while (columna_pulsada() < 4) { }      /* espera liberacion */
            return MAPA[f][c];
        }
    }
    return 0;
}