#ifndef __SYSTEM_H__
#define __SYSTEM_H__

void        System_Init();
tick_t      System_GetTicks();
uint32_t    System_TicksToMS(uint32_t _ticks);
void        System_DeInit();


#endif