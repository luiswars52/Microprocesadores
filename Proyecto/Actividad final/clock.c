#include "stm32f10x.h"
#include "clock.h"

void Clock_Init(void)
{
    SystemCoreClockUpdate();
}

uint32_t Clock_APB1(void)
{
    uint32_t pre;

    pre = (RCC->CFGR >> 8) & 0x07;

    if (pre < 4)
        return SystemCoreClock;

    return SystemCoreClock >> (pre - 3);
}

uint32_t Clock_APB2(void)
{
    uint32_t pre;

    pre = (RCC->CFGR >> 11) & 0x07;

    if (pre < 4)
        return SystemCoreClock;

    return SystemCoreClock >> (pre - 3);
}

uint32_t Clock_TIM2(void)
{
    uint32_t pre;
    uint32_t frecuencia;

    pre = (RCC->CFGR >> 8) & 0x07;

    frecuencia = Clock_APB1();

    if (pre >= 4)
        frecuencia *= 2;

    return frecuencia;
}