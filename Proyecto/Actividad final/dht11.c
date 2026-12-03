#include "stm32f10x.h"
#include "dht11.h"
#include "delay.h"

/* ========================================
   VARIABLES EN SRAM
   ======================================== */

volatile float temperatura = 0;
volatile float humedad = 0;

volatile uint16_t temperatura_raw = 0;
volatile uint16_t humedad_raw = 0;

volatile int32_t estado = 0;
volatile uint32_t etapa = 0;

volatile uint8_t datos[5] = {0};
volatile uint8_t bits_recibidos = 0;

volatile uint16_t duracion_pulso = 0;
volatile uint8_t nivel_data = 0;

volatile uint32_t lecturas_correctas = 0;
volatile uint32_t lecturas_fallidas = 0;

/* ========================================
   CONFIGURACION DEL SENSOR
   ======================================== */

void DHT11_Init(void)
{
    /* Habilitar GPIOA */

    RCC->APB2ENR |= (1UL << 2);

    /* Activar pull-up interno */

    GPIOA->BSRR = 1;

    /* PA0 como entrada pull-up */

    GPIOA->CRL &= ~0xFUL;
    GPIOA->CRL |= 0x8UL;
}

static void DHT11_Output(void)
{
    /* PA0 como salida open-drain */

    GPIOA->CRL &= ~0xFUL;
    GPIOA->CRL |= 0x6UL;
}

static void DHT11_Input(void)
{
    /* PA0 como entrada pull-up */

    GPIOA->BSRR = 1;

    GPIOA->CRL &= ~0xFUL;
    GPIOA->CRL |= 0x8UL;
}

/* ========================================
   ESPERAR NIVEL LOGICO
   ======================================== */

static uint8_t EsperarNivel(uint8_t nivel)
{
    uint16_t inicio;

    inicio = Delay_GetCounter();

    while ((GPIOA->IDR & 1UL) != nivel)
    {
        if ((uint16_t)(Delay_GetCounter()
                       - inicio) >= 200)
        {
            return 0;
        }
    }

    return 1;
}

/* ========================================
   LECTURA DEL DHT11
   ======================================== */

uint8_t DHT11_Read(void)
{
    uint8_t i;
    uint8_t j;
    uint8_t checksum;

    uint16_t inicio;
    uint16_t nueva_humedad;
    uint16_t nueva_temperatura;

    uint32_t primask;

    estado = 0;
    etapa = 1;
    bits_recibidos = 0;
    duracion_pulso = 0;

    for (i = 0; i < 5; i++)
    {
        datos[i] = 0;
    }

    /* Deshabilitar interrupciones */

    primask = __get_PRIMASK();
    __disable_irq();

    /* Comprobar DATA en reposo */

    nivel_data = GPIOA->IDR & 1UL;

    if (nivel_data == 0)
        goto error;

    /* ====================================
       PULSO DE INICIO DE 20 ms
       ==================================== */

    etapa = 2;

    GPIOA->BSRR = (1UL << 16);

    DHT11_Output();

    Delay_ms(20);

    /* Liberar DATA */

    DHT11_Input();

    etapa = 3;

    if (!EsperarNivel(1))
        goto error;

    /* Esperar respuesta del sensor */

    etapa = 4;

    if (!EsperarNivel(0))
        goto error;

    etapa = 5;

    if (!EsperarNivel(1))
        goto error;

    etapa = 6;

    if (!EsperarNivel(0))
        goto error;

    /* ====================================
       RECIBIR LOS 40 BITS
       ==================================== */

    for (i = 0; i < 5; i++)
    {
        for (j = 0; j < 8; j++)
        {
            etapa = 7;

            if (!EsperarNivel(1))
                goto error;

            inicio = Delay_GetCounter();

            etapa = 8;

            if (!EsperarNivel(0))
                goto error;

            duracion_pulso =
                (uint16_t)(Delay_GetCounter()
                           - inicio);

            datos[i] <<= 1;

            if (duracion_pulso >= 50)
            {
                datos[i] |= 1;
            }

            bits_recibidos++;
        }
    }

    /* Restaurar interrupciones */

    __set_PRIMASK(primask);

    /* ====================================
       VERIFICAR CHECKSUM
       ==================================== */

    etapa = 9;

    checksum = (uint8_t)(
          datos[0]
        + datos[1]
        + datos[2]
        + datos[3]);

    if (checksum != datos[4])
    {
        estado = -2;
        lecturas_fallidas++;

        return DHT11_CHECKSUM;
    }

    /* ====================================
       CONVERTIR MEDICIONES
       ==================================== */

    nueva_humedad =
        (uint16_t)datos[0] * 10
        + datos[1];

    nueva_temperatura =
        (uint16_t)datos[2] * 10
        + datos[3];

    /* Validar datos */

    etapa = 10;

    if (nueva_humedad > 1000 ||
        nueva_temperatura > 500)
    {
        estado = -3;
        lecturas_fallidas++;

        return DHT11_RANGO;
    }

    /* Guardar valores enteros */

    humedad_raw = nueva_humedad;
    temperatura_raw = nueva_temperatura;

    /* Guardar valores reales */

    humedad = humedad_raw / 10.0f;
    temperatura = temperatura_raw / 10.0f;

    /* Lectura correcta */

    estado = 1;
    etapa = 11;

    lecturas_correctas++;

    return DHT11_OK;

/* ========================================
   ERROR DE COMUNICACION
   ======================================== */

error:

    DHT11_Input();

    __set_PRIMASK(primask);

    estado = -1;
    lecturas_fallidas++;

    return DHT11_TIMEOUT;
}