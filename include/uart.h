#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_u32(uint32_t n);
void uart_put_i32(int32_t n);
int uart_getc_nb(void); /* -1 if empty, else 0–255 */
void uart_rx_irq_init(void);

#endif