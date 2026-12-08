#ifndef PIT_H
#define PIT_H

#define PIT_FREQUENCY        1193182UL

#define PIT_CHANNEL0_PORT    0x40
#define PIT_COMMAND_PORT     0x43
#define PIT_PIC_COMMAND_PORT 0x20

#define PIT_MODE2            0x34
#define PIT_MODE3            0x36

#define PIT_DEFAULT_DIVISOR  0
#define PIT_100HZ_DIVISOR    11932U

#define PIT_BIOS_DIVISOR     65536UL

void         PIT_InstallIRQ0(void);
void        PIT_RemoveIRQ0(void);

uint32_t    PIT_GetTicks(void);
bool         PIT_IsInstalled(void);

uint32_t    PIT_GetClock(void);
uint16_t    PIT_Read(void);
void        PIT_SetMode2(uint16_t _divisor);
void        PIT_RestoreDefault(void);


#endif