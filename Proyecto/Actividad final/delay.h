#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

void Delay_Init(void);
void Delay_us(uint16_t us);
void Delay_ms(uint32_t ms);

uint16_t Delay_GetCounter(void);

#endif