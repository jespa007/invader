#include "BASE/@BASE.H"

#include <stdio.h>

#define TEST_DURATION 5UL
#define TEST_PIT_CYCLES (1193182UL * TEST_DURATION)

int main(void){

    uint32_t start;
    uint32_t previous;
    uint32_t current;
    uint32_t elapsed;

    uint32_t irq_start;
    uint32_t irq_end;

    uint32_t samples = 0;
    uint32_t backwards = 0;

    if(!PIT_InstallIRQ0()){
        printf("Cannot install PIT timer.\n");
        return 1;
    }

    start = System_GetTicks();
    previous = start;

    irq_start = PIT_GetTicks();

    printf("Testing high-resolution timer...\n");

    do {

        current = System_GetTicks();

        if((int32_t)(current - previous) < 0){
            backwards++;
        }

        previous = current;
        samples++;

        elapsed = current - start;

    } while(elapsed < TEST_PIT_CYCLES);

    irq_end = PIT_GetTicks();

    PIT_RemoveIRQ0();

    printf("\nResults:\n");

    printf("Elapsed PIT cycles: %lu\n",
           (unsigned long)elapsed);

    printf("Elapsed ms: %lu\n",
           (unsigned long)System_TicksToMS(elapsed));

    printf("IRQ0 ticks: %lu\n",
           (unsigned long)(irq_end - irq_start));

    printf("Samples: %lu\n",
           (unsigned long)samples);

    printf("Backwards: %lu\n",
           (unsigned long)backwards);

    return 0;
}