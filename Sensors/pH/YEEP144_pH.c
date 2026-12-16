
#include "YEEP144.h"
#include "YEEP144_Pinout.h"
#include "YEEP144_PH.h"

#include "stm32h5xx_hal_adc.h"
#include "stm32h5xx_hal_gpio.h"

#define ADC_TIMEOUT 1000

static ADC_HandleTypeDef hadcPH;

/**
 * Initialise the DFRobot pH Meter V2.0.
 * The sensor produces an analogue voltage corresponding
 * to the pH of the solution.
 * This function must be called before taking measurements.
 */
void YEEP144_PH_Init(void){

    // Setup and enable the ADC peripheral clock
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADCDAC;
    PeriphClkInitStruct.AdcDacClockSelection = RCC_ADCDACCLKSOURCE_HSI;

    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK){
        //Error_Handler();
    }

    __HAL_RCC_ADC_CLK_ENABLE();

    // Configure and initialise the ADC peripheral
    hadcPH.Instance = PH_ADC;
    hadcPH.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
    hadcPH.Init.Resolution = ADC_RESOLUTION_12B;
    hadcPH.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadcPH.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadcPH.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadcPH.Init.LowPowerAutoWait = DISABLE;
    hadcPH.Init.ContinuousConvMode = DISABLE;
    hadcPH.Init.NbrOfConversion = 1;
    hadcPH.Init.DiscontinuousConvMode = DISABLE;
    hadcPH.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadcPH.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadcPH.Init.DMAContinuousRequests = DISABLE;
    hadcPH.Init.SamplingMode = ADC_SAMPLING_MODE_NORMAL;
    hadcPH.Init.Overrun = ADC_OVR_DATA_PRESERVED;

    // Enable 256x oversampling to reduce measurement noise
    hadcPH.Init.OversamplingMode = ENABLE;
    hadcPH.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_256;
    hadcPH.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_8;
    hadcPH.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
    hadcPH.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;

    if (HAL_ADC_Init(&hadcPH) != HAL_OK){
        //Error_Handler();
    }

    // Initialise the GPIO used
    YEEP144_GPIO_Init(PH_PORT, PH_PIN, GPIO_MODE_ANALOG);
}

/**
 * Gets the current analogue output of the pH sensor.
 * Returns a 12-bit value in the range 0 - 4095.
 * Returns UINT16_MAX if the conversion fails.
 */
uint16_t YEEP144_PH_GetReading(void){

    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel = PH_ADC_CHANNEL;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;

    if (HAL_ADC_ConfigChannel(&hadcPH, &sConfig) != HAL_OK){
        return UINT16_MAX;
    }

    // Start the conversion
    if (HAL_ADC_Start(&hadcPH) != HAL_OK){
        return UINT16_MAX;
    }

    // Wait until the conversion is finished
    if (HAL_ADC_PollForConversion(&hadcPH, ADC_TIMEOUT) != HAL_OK){
        HAL_ADC_Stop(&hadcPH);
        return UINT16_MAX;
    }

    // Grab the converted value
    uint16_t adcval = HAL_ADC_GetValue(&hadcPH);

    // Stop the ADC
    HAL_ADC_Stop(&hadcPH);

    return adcval;
}
