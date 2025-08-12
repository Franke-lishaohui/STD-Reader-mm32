#ifndef __DELAY_H
#define __DELAY_H
#include "include.h"

extern void delay_Init(void);
extern void delay_us(uint32_t nus);
extern void delay_ms(uint32_t count);

#endif
