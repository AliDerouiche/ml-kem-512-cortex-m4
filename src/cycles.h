#ifndef CYCLES_H
#define CYCLES_H

/* Compteur de cycles materiel du Cortex-M4 (DWT->CYCCNT) */
#define DWT_CTRL   (*(volatile unsigned long*)0xE0001000)
#define DWT_CYCCNT (*(volatile unsigned long*)0xE0001004)
#define DEMCR      (*(volatile unsigned long*)0xE000EDFC)

static inline void cycles_init(void) {
    DEMCR |= (1 << 24);      /* TRCENA: active le sous-systeme de trace */
    DWT_CYCCNT = 0;
    DWT_CTRL |= 1;           /* active le compteur de cycles */
}

static inline unsigned long cycles_read(void) {
    return DWT_CYCCNT;
}

#endif
