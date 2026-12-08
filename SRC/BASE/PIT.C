#include "BASE/@BASE.H"

/* ------------------------------------------
   IRQ0 configuration
   ------------------------------------------ */

#define PIT_IRQ0_VECTOR       0x08
#define PIT_IRQ0_DIVISOR      11932UL
#define PIT_BIOS_PERIOD       65536UL


/* ------------------------------------------
   IRQ0 state
   ------------------------------------------ */

static volatile uint32_t g_pit_ticks = 0;

static uint32_t g_pit_bios_accumulator = 0;

static bool g_pit_installed = false;

/* Original BIOS IRQ0 handler. */
static void interrupt far
    (*g_pit_old_irq0)(void) = 0;


/* ------------------------------------------
   IRQ0 handler
   ------------------------------------------ */

static void interrupt far PIT_IRQ0_Handler(void){

    /* Increment our 100 Hz counter. */
    g_pit_ticks++;

    /* Accumulate actual PIT clock cycles. */
    g_pit_bios_accumulator += PIT_IRQ0_DIVISOR;

    if(g_pit_bios_accumulator >= PIT_BIOS_PERIOD){

        g_pit_bios_accumulator -= PIT_BIOS_PERIOD;

        /*
         * Transfer control to the previous
         * IRQ0 handler.
         *
         * It will update BIOS timekeeping
         * and acknowledge IRQ0.
         */
        _chain_intr(g_pit_old_irq0);

    }else{

        /*
         * No BIOS tick required.
         * Acknowledge IRQ0 ourselves.
         */
        asm {
            mov al,20h
            out 20h,al
        }
    }
}


/* ------------------------------------------
   Install IRQ0
   ------------------------------------------ */

void PIT_InstallIRQ0(void){

    uint16_t flags;

    asm {
        pushf
        pop ax
        mov flags,ax
        cli
    }

    if(g_pit_installed){

        if(flags & 0x0200){
            enable();
        }

        return;
    }

    g_pit_ticks = 0;
    g_pit_bios_accumulator = 0;

    /* Save original BIOS IRQ0 handler. */
    g_pit_old_irq0 = getvect(PIT_IRQ0_VECTOR);

    /* Install our IRQ0 handler. */
    setvect(PIT_IRQ0_VECTOR, PIT_IRQ0_Handler);

    /*
     * Set PIT channel 0:
     *
     * Mode 2
     * Divisor 11932
     * Frequency ~100 Hz
     */
    PIT_SetMode2(PIT_100HZ_DIVISOR);

    g_pit_installed = true;

    if(flags & 0x0200){
        enable();
    }

}


/* ------------------------------------------
   Remove IRQ0
   ------------------------------------------ */

void PIT_RemoveIRQ0(void){

    uint16_t flags;

    asm {
        pushf
        pop ax
        mov flags,ax
        cli
    }

    if(g_pit_installed == true){

        /*
         * First restore the standard
         * timer frequency.
         */
        PIT_RestoreDefault();

        /*
         * Then restore the original
         * interrupt vector.
         */
        setvect(PIT_IRQ0_VECTOR, g_pit_old_irq0);

        g_pit_installed = false;
    }

    if(flags & 0x0200){
        enable();
    }
}


/* ------------------------------------------
   Read IRQ0 tick counter
   ------------------------------------------ */

uint32_t PIT_GetTicks(void){

    uint32_t ticks;

    asm {
        pushf
        cli
    }

    ticks = g_pit_ticks;

    asm {
        popf
    }

    return ticks;
}


/* ------------------------------------------
   Installation state
   ------------------------------------------ */

bool PIT_IsInstalled(void){

    return g_pit_installed == true;
}

uint32_t PIT_GetClock(void){

    uint32_t ticks;
    uint32_t clock;

    uint16_t counter;
    uint8_t pending;

    /*
     * Take a consistent snapshot.
     *
     * Interrupts must remain disabled while
     * reading the software IRQ counter,
     * PIT channel 0, and PIC IRR.
     */
    asm {
        pushf
        cli
    }

    ticks = g_pit_ticks;

    /*
     * Latch PIT channel 0.
     */
    counter = PIT_Read();

    /*
     * Read the master PIC Interrupt Request
     * Register (IRR).
     *
     * OCW3 = 0x0A
     * Bit 0 = pending IRQ0.
     */
    asm {
        mov dx,020h
        mov al,00Ah
        out dx,al
        in  al,dx
        mov pending,al
    }

    asm {
        popf
    }

    /*
     * Handle a pending IRQ0.
     *
     * If the counter is in the first half
     * of the new period, the interrupt
     * probably occurred before our snapshot.
     *
     * If the counter is in the second half,
     * it may have occurred after PIT_Read().
     */
    if((pending & 0x01) &&
       (counter > (PIT_100HZ_DIVISOR / 2))){

        ticks++;
    }

    /*
     * Build the high-resolution timestamp.
     *
     * The arithmetic wraps modulo 2^32.
     */
    clock = ticks * (uint32_t)PIT_100HZ_DIVISOR;

    if(counter <= PIT_100HZ_DIVISOR){
        clock += (uint32_t)(PIT_100HZ_DIVISOR - counter);
    }

    return clock;
}

uint16_t PIT_Read(void){

    uint16_t value;

    asm {
        mov dx,43h
        xor al,al
        out dx,al

        mov dx,40h

        in  al,dx
        mov ah,al

        in  al,dx
        xchg al,ah

        mov value,ax
    }

    return value;
}


void PIT_SetMode2(uint16_t _divisor){

    asm {
        pushf
        cli

        mov dx,43h
        mov al,34h
        out dx,al

        mov dx,40h
        mov ax,_divisor

        out dx,al

        mov al,ah
        out dx,al

        popf
    }
}


void PIT_RestoreDefault(void){

    asm {
        pushf
        cli

        mov dx,43h
        mov al,36h
        out dx,al

        mov dx,40h

        xor al,al
        out dx,al
        out dx,al

        popf
    }
}