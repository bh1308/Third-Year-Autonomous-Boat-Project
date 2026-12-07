#include "YEEP144_IRLED.h"
#include "YEEP144.h"
#include "YEEP144_Pinout.h"
#include "stm32h5xx_hal.h"
#include "stm32h5xx_hal_gpio.h"

/**
 * Initialises the IR LED connected to PB1.
 * Configures the GPIO pin as an output.
 */
void YEEP144_IRLED_Init(void)
{
    YEEP144_GPIO_Init(IR_LED_PORT, IR_LED_PIN, GPIO_MODE_OUTPUT);

    // Ensure IR LED is initially OFF
    HAL_GPIO_WritePin(IR_LED_PORT, IR_LED_PIN, GPIO_PIN_RESET);
}

/**
 * Turns the IR LED ON.
 */
void YEEP144_IRLED_On(void)
{
    HAL_GPIO_WritePin(IR_LED_PORT, IR_LED_PIN, GPIO_PIN_SET);
}

/**
 * Turns the IR LED OFF.
 */
void YEEP144_IRLED_Off(void)
{
    HAL_GPIO_WritePin(IR_LED_PORT, IR_LED_PIN, GPIO_PIN_RESET);
}
