#include "YEEP144_UVLED.h"
#include "YEEP144.h"
#include "YEEP144_Pinout.h"
#include "stm32h5xx_hal.h"
#include "stm32h5xx_hal_gpio.h"

/**
 * Initialises the UV LED connected to PC2.
 * Configures the GPIO pin as an output.
 */
void YEEP144_UVLED_Init(void)
{
    YEEP144_GPIO_Init(UV_LED_PORT, UV_LED_PIN, GPIO_MODE_OUTPUT);

    // Ensure UV LED is initially OFF
    HAL_GPIO_WritePin(UV_LED_PORT, UV_LED_PIN, GPIO_PIN_RESET);
}

/**
 * Turns the UV LED ON.
 */
void YEEP144_UVLED_On(void)
{
    HAL_GPIO_WritePin(UV_LED_PORT, UV_LED_PIN, GPIO_PIN_SET);
}

/**
 * Turns the UV LED OFF.
 */
void YEEP144_UVLED_Off(void)
{
    HAL_GPIO_WritePin(UV_LED_PORT, UV_LED_PIN, GPIO_PIN_RESET);
}
