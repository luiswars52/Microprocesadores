#include "stm32f10x.h"
#include <stdio.h>

#include "clock.h"
#include "delay.h"
#include "usart.h"
#include "dht11.h"
#include "dma.h"

/* Buffer de transmision ubicado en SRAM */

char buffer_tx[64];

/* Variables de supervision */

volatile uint32_t mensajes_enviados = 0;
volatile uint32_t mensajes_fallidos = 0;

int main(void)
{
    uint8_t resultado;

    /* Inicializar sistema */

    Clock_Init();

    Delay_Init();

    USART_Init(9600);

    DMA_Init();

    DHT11_Init();

    /* Estabilizacion del sensor */

    Delay_ms(3000);

    /* Mensaje de inicio */

    snprintf(
        buffer_tx,
        sizeof(buffer_tx),
        "ACTIVIDAD FINAL - DHT11 - DMA\r\n"
    );

    USART_SendDMA(buffer_tx);

    while (1)
    {
        /* Adquirir temperatura y humedad */

        resultado = DHT11_Read();

        if (resultado == DHT11_OK)
        {
            /* Generar cadena en SRAM */

            snprintf(
                buffer_tx,
                sizeof(buffer_tx),
                "%u,%u\r\n",
                (unsigned int)humedad_raw,
                (unsigned int)temperatura_raw
            );
        }
        else
        {
            /* Generar mensaje de error */

            snprintf(
                buffer_tx,
                sizeof(buffer_tx),
                "ERROR,%u,%lu\r\n",
                (unsigned int)resultado,
                (unsigned long)etapa
            );
        }

        /* Transferir SRAM hacia USART1
           utilizando DMA1 canal 4 */

        if (USART_SendDMA(buffer_tx))
        {
            mensajes_enviados++;
        }
        else
        {
            mensajes_fallidos++;
        }

        /* Intervalo de un segundo */

        Delay_ms(1000);
    }
}