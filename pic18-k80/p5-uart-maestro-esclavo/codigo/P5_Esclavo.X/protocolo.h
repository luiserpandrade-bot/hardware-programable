#ifndef PROTOCOLO_H
#define PROTOCOLO_H
#include <stdint.h>
#include <stdbool.h>

#define PROTO_MAX 32

typedef struct {
    char buf[PROTO_MAX];
    uint8_t n;
    volatile uint8_t listo;
} proto_rx_t;

uint8_t proto_cs(const char *cuerpo);
void    proto_enviar(void (*tx)(uint8_t), const char *cuerpo);
bool    proto_validar(const char *trama, char *cuerpo, uint8_t max);
void    proto_rx_byte(proto_rx_t *r, uint8_t c);
#endif
