#include "uart.h"
#include "cycles.h"
#include "kem.h"

int main(void) {
    uart_init();
    cycles_init();

    uart_puts("=== ML-KEM-512 sur Cortex-M4 (STM32F4) ===\r\n");
    uart_puts("PQC embarque - CV/PFE ST - benchmark keygen\r\n\r\n");

    static unsigned char pk[CRYPTO_PUBLICKEYBYTES];
    static unsigned char sk[CRYPTO_SECRETKEYBYTES];

    uart_puts("Taille cle publique  (octets): ");
    uart_put_uint(CRYPTO_PUBLICKEYBYTES);
    uart_puts("\r\n");

    uart_puts("Taille cle privee    (octets): ");
    uart_put_uint(CRYPTO_SECRETKEYBYTES);
    uart_puts("\r\n\r\n");

    unsigned long t0 = cycles_read();
    int rc = crypto_kem_keypair(pk, sk);
    unsigned long t1 = cycles_read();

    if (rc != 0) {
        uart_puts("ERREUR: keygen a echoue\r\n");
        while (1);
    }

    uart_puts("Keygen OK. Cycles CPU consommes: ");
    uart_put_uint((unsigned int)(t1 - t0));
    uart_puts("\r\n");

    uart_puts("\r\nPremiers octets de pk: ");
    for (int i = 0; i < 8; i++) { uart_put_hex8(pk[i]); uart_putc(' '); }

    uart_puts("\r\n=== Fin ===\r\n");

    while (1);
}
