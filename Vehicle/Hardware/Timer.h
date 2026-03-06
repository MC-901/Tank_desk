#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"

void Timer_Init(void);
void Timer_Delay_ms(uint16_t ms);
uint32_t Timer_GetTick(void);

#endif
