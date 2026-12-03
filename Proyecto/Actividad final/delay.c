#include "stm32f10x.h"
#include "delay.h"
#include "clock.h"

void Delay_Init(void)
{
    RCC->APB1ENR |= (1UL << 0);

    TIM2->CR1 = 0;

    TIM2->PSC =
        (Clock_TIM2() / 1000000UL) - 1;

    TIM2->ARR = 0xFFFF;
    TIM2->CNT = 0;

    TIM2->EGR = 1;
    TIM2->SR = 0;
    TIM2->CR1 = 1;
}

uint16_t Delay_GetCounter(void)
{
    return (uint16_t)TIM2->CNT;
}

void Delay_us(uint16_t us)
{
    uint16_t inicio;

    inicio = Delay_GetCounter();

    while ((uint16_t)(Delay_GetCounter()
                      - inicio) < us)
    {
    }
}

void Delay_ms(uint32_t ms)
{
    while (ms > 0)
    {
        Delay_us(1000);
        ms--;
    }
}