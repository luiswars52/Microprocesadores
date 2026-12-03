#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

void Clock_Init(void);

uint32_t Clock_APB1(void);
uint32_t Clock_APB2(void);
uint32_t Clock_TIM2(void);

#endif