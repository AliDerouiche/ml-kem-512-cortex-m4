#include "uart.h"

/* USART1 sur STM32F4 (0x40011000), horloge sur APB2 (RCC_APB2ENR bit 4) */
#define RCC_APB2ENR   (*(volatile unsigned long*)0x40023844)
#define RCC_AHB1ENR   (*(volatile unsigned long*)0x40023830)

#define GPIOA_MODER   (*(volatile unsigned long*)0x40020000)
#define GPIOA_AFRH    (*(volatile unsigned long*)0x40020024)

#define USART1_SR     (*(volatile unsigned long*)0x40011000)
#define USART1_DR     (*(volatile unsigned long*)0x40011004)
#define USART1_BRR    (*(volatile unsigned long*)0x40011008)
#define USART1_CR1    (*(volatile unsigned long*)0x4001100C)

void uart_init(void) {
    RCC_AHB1ENR |= (1 << 0);      /* clock GPIOA */
    RCC_APB2ENR |= (1 << 4);      /* clock USART1 */

    /* PA9 = TX en mode alternate function AF7 (USART1) */
    GPIOA_MODER &= ~(0x3 << (9*2));
    GPIOA_MODER |=  (0x2 << (9*2));   /* AF mode */
    GPIOA_AFRH  &= ~(0xF << ((9-8)*4));
    GPIOA_AFRH  |=  (0x7 << ((9-8)*4)); /* AF7 = USART1 */

    USART1_BRR = 0x0683;  /* ~9600 bauds @ 16MHz HSI par defaut */
    USART1_CR1 = (1 << 13) | (1 << 3); /* UE (enable) + TE (transmit enable) */
}

void uart_putc(char c) {
    while (!(USART1_SR & (1 << 7))); /* attendre TXE */
    USART1_DR = (unsigned char)c;
}

void uart_puts(const char *s) {
    while (*s) uart_putc(*s++);
}

void uart_put_hex32(unsigned int v) {
    const char hex[] = "0123456789ABCDEF";
    uart_puts("0x");
    for (int i = 28; i >= 0; i -= 4) {
        uart_putc(hex[(v >> i) & 0xF]);
    }
}

void uart_put_hex8(unsigned char v) {
    const char hex[] = "0123456789ABCDEF";
    uart_putc(hex[(v >> 4) & 0xF]);
    uart_putc(hex[v & 0xF]);
}

void uart_put_uint(unsigned int v) {
    char buf[11];
    int i = 10;
    buf[i--] = '\0';
    if (v == 0) { uart_putc('0'); return; }
    while (v > 0 && i >= 0) {
        buf[i--] = '0' + (v % 10);
        v /= 10;
    }
    uart_puts(&buf[i+1]);
}
