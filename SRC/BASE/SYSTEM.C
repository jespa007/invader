#include "BASE/@BASE.H"

#define PIT_HZ      1193182UL
#define PIT_MS_DIV  1193UL
#define PIT_MS_RND  596UL

struct{
    bool initialized;
}g_system = {0};

void        System_Init(){
    if(g_system.initialized == true){
        return;
    }

    PIT_InstallIRQ0();
    Rand_Init();

    g_system.initialized = true;

}

tick_t System_GetTicks(void){

    return PIT_GetClock();
}


uint32_t System_TicksToMS(uint32_t _ticks){

    uint32_t seconds;
    uint32_t remainder;

    seconds = _ticks / PIT_FREQUENCY;

    remainder = _ticks % PIT_FREQUENCY;

    return seconds * 1000UL +
           (remainder * 1000UL +
            PIT_FREQUENCY / 2UL) / PIT_FREQUENCY;
}

void        System_DeInit(){
    if(g_system.initialized == false){
        return;
    }

    g_system.initialized = false;

    PIT_RemoveIRQ0();
}