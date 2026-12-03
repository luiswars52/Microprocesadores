#ifndef DMA_H
#define DMA_H

#include <stdint.h>

extern volatile uint32_t dma_transferencias;
extern volatile uint32_t dma_errores;
extern volatile uint16_t dma_bytes;
extern volatile uint8_t dma_estado;

void DMA_Init(void);

uint8_t DMA_Enviar(
    const uint8_t *datos,
    uint16_t longitud
);

#endif