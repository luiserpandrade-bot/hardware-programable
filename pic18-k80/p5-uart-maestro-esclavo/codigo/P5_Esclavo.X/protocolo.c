#include <string.h>
#include "protocolo.h"

uint8_t proto_cs(const char *cuerpo)          /* XOR de los bytes del cuerpo */
{
    uint8_t cs = 0;
    while (*cuerpo) { cs ^= (uint8_t)*cuerpo++; }
    return cs;
}

/* Envia "$cuerpo*CS\n" por la funcion de escritura indicada */
void proto_enviar(void (*tx)(uint8_t), const char *cuerpo)
{
    static const char HEX[] = "0123456789ABCDEF";
    uint8_t cs = proto_cs(cuerpo);
    tx('$');
    while (*cuerpo) { tx((uint8_t)*cuerpo++); }
    tx('*'); tx((uint8_t)HEX[cs >> 4]); tx((uint8_t)HEX[cs & 0x0F]); tx('\n');
}

/* Valida "$cuerpo*CS": si es correcta deja el cuerpo (sin $ ni *CS) en 'cuerpo' */
bool proto_validar(const char *trama, char *cuerpo, uint8_t max)
{
    static const char HEX[] = "0123456789ABCDEF";
    char esperado[3];
    uint8_t n, cs;
    const char *ast = strchr(trama, '*');

    if (trama[0] != '$' || ast == NULL || (uint8_t)(ast - trama) >= max) { return false; }
    n = (uint8_t)(ast - trama - 1);
    memcpy(cuerpo, trama + 1, n);  cuerpo[n] = '\0';
    cs = proto_cs(cuerpo);
    esperado[0] = HEX[cs >> 4]; esperado[1] = HEX[cs & 0x0F]; esperado[2] = '\0';
    return (strncmp(ast + 1, esperado, 2) == 0);
}

/* Receptor generico: se llama desde la ISR con cada byte recibido */
void proto_rx_byte(proto_rx_t *r, uint8_t c)
{
    if (c == '$') { r->n = 0; r->listo = 0; }              /* inicio de trama */
    if (r->n < PROTO_MAX - 1)
    {
        if (c == '\n') { r->buf[r->n] = '\0'; r->listo = 1; }
        else           { r->buf[r->n++] = (char)c; }
    }
    else { r->n = 0; }                                      /* desbordamiento: descartar */
}
