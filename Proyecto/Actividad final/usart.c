#include "stm32f10x.h"
#include "usart.h"
#include "clock.h"
#include "dma.h"

void USART_Init(uint32_t baud)
{
    uint32_t frecuencia;

    /* Habilitar reloj AFIO, GPIOA y USART1 */

    RCC->APB2ENR |= (1U << 0);
    RCC->APB2ENR |= (1U << 2);
    RCC->APB2ENR |= (1U << 14);

    /* USART1 sin remapeo */

    AFIO->MAPR &= ~(1U << 2);

    /* Configuracion PA9 y PA10 */

    GPIOA->CRH &= ~(0xFFU << 4);

    GPIOA->CRH |= (0xBU << 4);
    GPIOA->CRH |= (0x4U << 8);

    /* Deshabilitar USART1 */

    USART1->CR1 = 0;
    USART1->CR2 = 0;
    USART1->CR3 = 0;

    /* Configurar velocidad */

    frecuencia = Clock_APB2();

    USART1->BRR =
        (frecuencia + baud / 2U) / baud;

    /* Habilitar USART1, TX y RX */

    USART1->CR1 =
        (1U << 13) |
        (1U << 3)  |
        (1U << 2);
}

void USART_SendChar(char dato)
{
    while (!(USART1->SR & (1U << 7)))
    {
    }

    USART1->DR = (uint8_t)dato;
}

void USART_SendString(const char *cadena)
{
    while (*cadena)
    {
        USART_SendChar(*cadena++);
    }
}

void USART_SendNumber(uint32_t numero)
{
    char digitos[10];
    uint8_t i = 0;

    if (numero == 0)
    {
        USART_SendChar('0');
        return;
    }

    while (numero > 0)
    {
        digitos[i++] =
            (char)('0' + numero % 10);

        numero /= 10;
    }

    while (i > 0)
    {
        USART_SendChar(digitos[--i]);
    }
}

void USART_SendLine(void)
{
    USART_SendChar('\r');
    USART_SendChar('\n');
}

uint8_t USART_SendDMA(const char *cadena)
{
    uint16_t longitud = 0;

    while (cadena[longitud] != '\0')
    {
        longitud++;
    }

    return DMA_Enviar(
        (const uint8_t *)cadena,
        longitud
    );
}