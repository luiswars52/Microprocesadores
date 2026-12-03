#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>

#define DHT11_OK        0
#define DHT11_TIMEOUT   1
#define DHT11_CHECKSUM  2
#define DHT11_RANGO     3

extern volatile float temperatura;
extern volatile float humedad;

extern volatile uint16_t temperatura_raw;
extern volatile uint16_t humedad_raw;

extern volatile int32_t estado;
extern volatile uint32_t etapa;

extern volatile uint8_t datos[5];
extern volatile uint8_t bits_recibidos;

extern volatile uint16_t duracion_pulso;
extern volatile uint8_t nivel_data;

extern volatile uint32_t lecturas_correctas;
extern volatile uint32_t lecturas_fallidas;

void DHT11_Init(void);
uint8_t DHT11_Read(void);

#endif