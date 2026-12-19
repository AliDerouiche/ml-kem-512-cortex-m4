#include "randombytes.h"

static uint32_t xorshift_state = 0xC0FFEE01u;

static uint32_t xorshift32(void) {
    uint32_t x = xorshift_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    xorshift_state = x;
    return x;
}

/* ATTENTION: generateur pseudo-aleatoire deterministe, NON securise.
 * Suffisant pour benchmarker taille/cycles du code ML-KEM, mais a
 * remplacer par une vraie source d'entropie (RNG hardware) avant tout
 * usage cryptographique reel. */
void randombytes(uint8_t *out, size_t outlen) {
    while (outlen >= 4) {
        uint32_t r = xorshift32();
        out[0] = (uint8_t)(r);
        out[1] = (uint8_t)(r >> 8);
        out[2] = (uint8_t)(r >> 16);
        out[3] = (uint8_t)(r >> 24);
        out += 4;
        outlen -= 4;
    }
    if (outlen > 0) {
        uint32_t r = xorshift32();
        for (size_t i = 0; i < outlen; i++) out[i] = (uint8_t)(r >> (8*i));
    }
}
