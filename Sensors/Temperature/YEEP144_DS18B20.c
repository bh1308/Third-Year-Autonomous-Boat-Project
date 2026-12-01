
#include "YEEP144_DS18B20.h"
#include "YEEP144.h"
#include "YEEP144_Pinout.h"

#include "stm32h5xx_hal.h"
#include <stdint.h>
#include <math.h>

/* ---------------------------------------------------------
   DS18B20 COMMANDS
   --------------------------------------------------------- */

#define DS18B20_CMD_SKIP_ROM       0xCC
#define DS18B20_CMD_CONVERT_T      0x44
#define DS18B20_CMD_READ_SCRATCH   0xBE

#define DS18B20_CONVERSION_TIME_MS 750

/* ---------------------------------------------------------
   DWT MICROSECOND DELAY
   --------------------------------------------------------- */

static void DS18B20_DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void DS18B20_Delay_us(uint32_t us)
{
    uint32_t cycles_per_us = HAL_RCC_GetHCLKFreq() / 1000000U;
    uint32_t cycles = us * cycles_per_us;
    uint32_t start = DWT->CYCCNT;

    while ((DWT->CYCCNT - start) < cycles)
    {
        // Wait for required number of clock cycles
    }
}

/* ---------------------------------------------------------
   GPIO CONTROL
   --------------------------------------------------------- */

static void DS18B20_Pin_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DS18B20_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(DS18B20_PORT, &GPIO_InitStruct);

    // Release 1-Wire bus
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
}

static void DS18B20_Pin_Low(void)
{
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
}

static void DS18B20_Pin_Release(void)
{
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
}

static uint8_t DS18B20_Pin_Read(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN);
}

/* ---------------------------------------------------------
   1-WIRE RESET AND PRESENCE DETECTION
   --------------------------------------------------------- */

static uint8_t DS18B20_Reset(void)
{
    uint8_t presence;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    DS18B20_Pin_Low();
    DS18B20_Delay_us(480);

    DS18B20_Pin_Release();
    DS18B20_Delay_us(70);

    presence = (DS18B20_Pin_Read() == GPIO_PIN_RESET);

    DS18B20_Delay_us(410);

    if (primask == 0)
    {
        __enable_irq();
    }

    return presence;
}

/* ---------------------------------------------------------
   WRITE ONE BIT
   --------------------------------------------------------- */

static void DS18B20_WriteBit(uint8_t bit)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    DS18B20_Pin_Low();

    if (bit)
    {
        DS18B20_Delay_us(6);
        DS18B20_Pin_Release();
        DS18B20_Delay_us(64);
    }
    else
    {
        DS18B20_Delay_us(60);
        DS18B20_Pin_Release();
        DS18B20_Delay_us(10);
    }

    if (primask == 0)
    {
        __enable_irq();
    }
}

/* ---------------------------------------------------------
   READ ONE BIT
   --------------------------------------------------------- */

static uint8_t DS18B20_ReadBit(void)
{
    uint8_t bit;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    DS18B20_Pin_Low();
    DS18B20_Delay_us(3);

    DS18B20_Pin_Release();
    DS18B20_Delay_us(10);

    bit = DS18B20_Pin_Read();

    DS18B20_Delay_us(53);

    if (primask == 0)
    {
        __enable_irq();
    }

    return bit;
}

/* ---------------------------------------------------------
   WRITE ONE BYTE (LSB FIRST)
   --------------------------------------------------------- */

static void DS18B20_WriteByte(uint8_t data)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        DS18B20_WriteBit(data & 0x01);
        data >>= 1;
    }
}

/* ---------------------------------------------------------
   READ ONE BYTE (LSB FIRST)
   --------------------------------------------------------- */

static uint8_t DS18B20_ReadByte(void)
{
    uint8_t data = 0;

    for (uint8_t i = 0; i < 8; i++)
    {
        if (DS18B20_ReadBit())
        {
            data |= (1U << i);
        }
    }

    return data;
}

/* ---------------------------------------------------------
   CRC-8 VALIDATION
   --------------------------------------------------------- */

static uint8_t DS18B20_CRC8(const uint8_t *data, uint8_t length)
{
    uint8_t crc = 0;

    for (uint8_t i = 0; i < length; i++)
    {
        uint8_t inbyte = data[i];

        for (uint8_t j = 0; j < 8; j++)
        {
            uint8_t mix = (crc ^ inbyte) & 0x01;

            crc >>= 1;

            if (mix)
            {
                crc ^= 0x8C;
            }

            inbyte >>= 1;
        }
    }

    return crc;
}

/* ---------------------------------------------------------
   INITIALISATION
   --------------------------------------------------------- */

void YEEP144_DS18B20_Init(void)
{
    DS18B20_DWT_Init();
    DS18B20_Pin_Init();
}

/* ---------------------------------------------------------
   GET TEMPERATURE
   --------------------------------------------------------- */

float YEEP144_DS18B20_GetTemperature(void)
{
    uint8_t scratchpad[9];

    uint16_t raw;
    int16_t signed_raw;

    /* Check sensor connection */

    if (!DS18B20_Reset())
    {
        return NAN;
    }

    /* Start temperature conversion */

    DS18B20_WriteByte(DS18B20_CMD_SKIP_ROM);
    DS18B20_WriteByte(DS18B20_CMD_CONVERT_T);

    /* Wait for conversion to finish */

    HAL_Delay(DS18B20_CONVERSION_TIME_MS);

    /* Reset bus and request scratchpad */

    if (!DS18B20_Reset())
    {
        return NAN;
    }

    DS18B20_WriteByte(DS18B20_CMD_SKIP_ROM);
    DS18B20_WriteByte(DS18B20_CMD_READ_SCRATCH);

    /* Read 9 scratchpad bytes */

    for (uint8_t i = 0; i < 9; i++)
    {
        scratchpad[i] = DS18B20_ReadByte();
    }

    /* Validate CRC */

    if (DS18B20_CRC8(scratchpad, 8) != scratchpad[8])
    {
        return NAN;
    }

    /* Combine temperature bytes */

    raw = ((uint16_t)scratchpad[1] << 8) | scratchpad[0];

    signed_raw = (int16_t)raw;

    /* Convert to degrees Celsius */

    return (float)signed_raw / 16.0f;
}
