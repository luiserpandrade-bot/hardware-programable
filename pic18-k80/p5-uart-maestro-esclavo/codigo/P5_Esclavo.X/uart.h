#ifndef UART_H
#define UART_H
#include <stdint.h>
void uart1_init(void);                 /* EUSART1: RC6 (TX1), RC7 (RX1) */
void uart1_write(uint8_t c);
void uart2_init(void);                 /* EUSART2: RD6 (TX2), RD7 (RX2) */
void uart2_write(uint8_t c);
#endif
