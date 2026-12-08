#include "BASE/@BASE.H"

void main(void){

    uint32_t start;
    uint32_t end;

    // Mode 2, approximately 18.2 Hz.
    PIT_SetMode2(PIT_DEFAULT_DIVISOR);

    start = BIOS_GetTicks();

    while((uint32_t)(BIOS_GetTicks() - start) < 182UL){
        // Wait approximately 10 seconds.
    }

    end = BIOS_GetTicks();

    // Restore conventional BIOS PIT configuration.
    PIT_RestoreDefault();

    printf("BIOS ticks: %lu\n",
           (unsigned long)(end - start));
}