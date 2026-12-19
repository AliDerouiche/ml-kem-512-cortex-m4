#ifndef UART_H
#define UART_H
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_hex32(unsigned int v);
void uart_put_hex8(unsigned char v);
void uart_put_uint(unsigned int v);
#endif
