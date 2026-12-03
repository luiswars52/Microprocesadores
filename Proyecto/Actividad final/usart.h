#ifndef USART_H
#define USART_H

#include <stdint.h>

void USART_Init(uint32_t baud);

void USART_SendChar(char dato);

void USART_SendString(const char *cadena);

void USART_SendNumber(uint32_t numero);

void USART_SendLine(void);

uint8_t USART_SendDMA(const char *cadena);

#endif