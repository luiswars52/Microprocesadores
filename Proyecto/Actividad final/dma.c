#include "stm32f10x.h"
#include "dma.h"

volatile uint32_t dma_transferencias = 0;
volatile uint32_t dma_errores = 0;
volatile uint16_t dma_bytes = 0;
volatile uint8_t dma_estado = 0;

void DMA_Init(void)
{
    /* Habilitar reloj de DMA1 */

    RCC->AHBENR |= (1U << 0);

    /* Deshabilitar canal 4 */

    DMA1_Channel4->CCR = 0;

    /* Limpiar banderas del canal 4 */

    DMA1->IFCR = (0xFU << 12);

    /* Direccion del registro USART1_DR */

    DMA1_Channel4->CPAR =
        (uint32_t)&USART1->DR;

    /* Configuracion del canal */

    DMA1_Channel4->CCR =
        (1U << 4)  |   /* Memoria a periferico */
        (1U << 7)  |   /* Incremento de memoria */
        (1U << 12);    /* Prioridad media */

    /* Habilitar solicitudes DMA de USART1 TX */

    USART1->CR3 |= (1U << 7);
}

uint8_t DMA_Enviar(
    const uint8_t *datos,
    uint16_t longitud
)
{
    uint32_t tiempo_espera = 5000000U;

    if (datos == 0 || longitud == 0)
    {
        return 0;
    }

    dma_estado = 1;
    dma_bytes = longitud;

    /* Deshabilitar canal */

    DMA1_Channel4->CCR &= ~(1U << 0);

    /* Limpiar banderas anteriores */

    DMA1->IFCR = (0xFU << 12);

    /* Direccion de origen en SRAM */

    DMA1_Channel4->CMAR =
        (uint32_t)datos;

    /* Numero de bytes */

    DMA1_Channel4->CNDTR = longitud;

    /* Limpiar bandera TC de USART1 */

    USART1->SR &= ~(1U << 6);

    /* Iniciar transferencia DMA */

    DMA1_Channel4->CCR |= (1U << 0);

    /* Esperar finalizacion o error */

    while (!(DMA1->ISR & ((1U << 13) |
                          (1U << 15))))
    {
        if (--tiempo_espera == 0)
        {
            DMA1_Channel4->CCR &= ~(1U << 0);

            DMA1->IFCR = (0xFU << 12);

            dma_errores++;
            dma_estado = 3;

            return 0;
        }
    }

    /* Comprobar error de transferencia */

    if (DMA1->ISR & (1U << 15))
    {
        DMA1_Channel4->CCR &= ~(1U << 0);

        DMA1->IFCR = (0xFU << 12);

        dma_errores++;
        dma_estado = 3;

        return 0;
    }

    /* Deshabilitar canal */

    DMA1_Channel4->CCR &= ~(1U << 0);

    /* Limpiar banderas */

    DMA1->IFCR = (0xFU << 12);

    /* Esperar ultimo bit de USART1 */

    tiempo_espera = 5000000U;

    while (!(USART1->SR & (1U << 6)))
    {
        if (--tiempo_espera == 0)
        {
            dma_errores++;
            dma_estado = 3;

            return 0;
        }
    }

    dma_transferencias++;
    dma_estado = 2;

    return 1;
}