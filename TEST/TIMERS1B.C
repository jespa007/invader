#include "BASE/@BASE.H"

#include <stdio.h>
#include <conio.h>


int main(void){

    uint32_t start_pit;
    uint32_t end_pit;

    uint32_t start_bios;
    uint32_t end_bios;

    uint32_t elapsed_pit;
    uint32_t elapsed_bios;

    printf("Installing IRQ0 timer...\n");

    if(!PIT_InstallIRQ0()){

        printf("IRQ0 already installed.\n");
        return 1;
    }

    start_pit  = PIT_GetTicks();
    start_bios = BIOS_GetTicks();

    printf("Timer running at ~100 Hz.\n");
    printf("Measuring 10 seconds...\n");

    /*
     * Wait for approximately 1000 IRQ0 ticks.
     * Use unsigned subtraction to handle wraparound.
     */
    while((uint32_t)(PIT_GetTicks() - start_pit) < 1000UL){
    }

    end_pit  = PIT_GetTicks();
    end_bios = BIOS_GetTicks();

    elapsed_pit  = end_pit - start_pit;
    elapsed_bios = end_bios - start_bios;

    /* Always restore the original timer. */
    PIT_RemoveIRQ0();

    printf("\nResults:\n");

    printf("PIT ticks : %lu\n",
           (unsigned long)elapsed_pit);

    printf("BIOS ticks: %lu\n",
           (unsigned long)elapsed_bios);

    printf("\nPress any key...\n");
    getch();

    return 0;
}