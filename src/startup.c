typedef void (*vector_entry)(void);

extern unsigned long _estack, _sidata, _sdata, _edata, _sbss, _ebss;
void Reset_Handler(void);
void Default_Handler(void) { while(1); }

__attribute__((section(".isr_vector")))
vector_entry vector_table[] = {
    (vector_entry)&_estack,
    Reset_Handler,
    Default_Handler, /* NMI */
    Default_Handler  /* HardFault */
};

extern int main(void);

void Reset_Handler(void) {
    unsigned long *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    dst = &_sbss;
    while (dst < &_ebss) *dst++ = 0;
    main();
    while(1);
}
