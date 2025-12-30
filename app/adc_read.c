/*
adc_read.c
phronomorphz
*/

#include "adc_read.h"
#include <string.h>

/* ADC handles */
static ADC_HandleTypeDef hadc1;
static ADC_HandleTypeDef hadc2;

/* Stored channel configs (caller must ensure GPIO pins are configured as analog) */
#define MAX_ADC_CHANNELS 16
static uint32_t adc1_channels[MAX_ADC_CHANNELS];
static uint8_t  adc1_num_channels = 0;

static uint32_t adc2_channels[MAX_ADC_CHANNELS];
static uint8_t  adc2_num_channels = 0;

/* Internal helper: init common ADC parameters */
static void ADC_CommonInit(ADC_HandleTypeDef *hadc, ADC_TypeDef *instance)
{
    hadc->Instance                   = instance;
    hadc->Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc->Init.Resolution            = ADC_RESOLUTION_12B;
    hadc->Init.ScanConvMode          = DISABLE; /* may be overridden by caller */
    hadc->Init.ContinuousConvMode    = DISABLE;
    hadc->Init.DiscontinuousConvMode = DISABLE;
    hadc->Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc->Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc->Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc->Init.NbrOfConversion       = 1; /* may be overridden */
    hadc->Init.DMAContinuousRequests = DISABLE;
    hadc->Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
}

/* Configure channel ranks for a given ADC handle using channels[] */
static HAL_StatusTypeDef ADC_ConfigChannels(ADC_HandleTypeDef *hadc,
                                            const uint32_t *channels,
                                            uint8_t num_channels)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    HAL_StatusTypeDef status = HAL_OK;

    for (uint8_t i = 0; i < num_channels; ++i) {
        sConfig.Channel = channels[i];
        sConfig.Rank = i + 1;
        sConfig.SamplingTime = ADC_SAMPLETIME_144CYCLES;
        sConfig.Offset = 0;
        status = HAL_ADC_ConfigChannel(hadc, &sConfig);
        if (status != HAL_OK) return status;
    }
    return status;
}

/* ----- ADC1: legacy single-channel init (PA3) ----- */
void ADC1_Init(void)
{
    /* Keep the previous PA3 default configuration for backward compatibility */
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin  = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    ADC_CommonInit(&hadc1, ADC1);
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.NbrOfConversion = 1;

    HAL_ADC_Init(&hadc1);

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_3;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    /* store for helpers */
    adc1_channels[0] = ADC_CHANNEL_3;
    adc1_num_channels = 1;
}

/* ADC1 multi-channel init
 * Caller must set up the corresponding GPIO pins as analog inputs.
 */
void ADC1_InitMulti(const uint32_t *channels, uint8_t num_channels)
{
    if (channels == NULL || num_channels == 0 || num_channels > MAX_ADC_CHANNELS) {
        return;
    }

    __HAL_RCC_ADC1_CLK_ENABLE();

    ADC_CommonInit(&hadc1, ADC1);
    hadc1.Init.ScanConvMode = ENABLE;
    hadc1.Init.NbrOfConversion = num_channels;
    hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV; /* EOC at end of sequence */

    HAL_ADC_Init(&hadc1);

    /* copy channel list for reads */
    memcpy(adc1_channels, channels, num_channels * sizeof(uint32_t));
    adc1_num_channels = num_channels;

    /* Configure each channel rank */
    ADC_ConfigChannels(&hadc1, channels, num_channels);
}

/* Read multi converted values from ADC1 into out_buf.
 * Returns number of values written or -1 on error.
 */
int ADC1_ReadMulti(uint32_t *out_buf, uint8_t buf_len)
{
    if (out_buf == NULL || buf_len < adc1_num_channels || adc1_num_channels == 0) {
        return -1;
    }

    HAL_StatusTypeDef st = HAL_ADC_Start(&hadc1);
    if (st != HAL_OK) return -1;

    for (uint8_t i = 0; i < adc1_num_channels; ++i) {
        /* Wait for each conversion in the scan sequence */
        if (HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY) != HAL_OK) {
            HAL_ADC_Stop(&hadc1);
            return -1;
        }
        out_buf[i] = HAL_ADC_GetValue(&hadc1);
    }

    HAL_ADC_Stop(&hadc1);
    return adc1_num_channels;
}

/* Single-channel read (legacy). Uses configured channel (PA3 by default). */
uint32_t ADC1_ReadRaw(void)
{
    uint32_t value = 0;
    if (ADC1_ReadMulti(&value, 1) > 0) {
        return value;
    }
    return 0;
}

float ADC1_ReadVoltage(float vref)
{
    uint32_t raw = ADC1_ReadRaw();
    return ((float)raw * vref) / 4095.0f;
}

/* ----- ADC2 implementations ----- */

/* Minimal single-channel ADC2 init: configures ADC peripheral only.
 * Caller should configure GPIO pins when using single-channel default.
 */
void ADC2_Init(void)
{
    __HAL_RCC_ADC2_CLK_ENABLE();

    ADC_CommonInit(&hadc2, ADC2);
    hadc2.Init.ScanConvMode = DISABLE;
    hadc2.Init.NbrOfConversion = 1;

    HAL_ADC_Init(&hadc2);

    /* default not set to any channel; caller should either use
       ADC2_InitMulti or call ADC2_ReadRaw after configuring a channel */
    adc2_num_channels = 0;
}

/* ADC2 multi-channel init */
void ADC2_InitMulti(const uint32_t *channels, uint8_t num_channels)
{
    if (channels == NULL || num_channels == 0 || num_channels > MAX_ADC_CHANNELS) {
        return;
    }

    __HAL_RCC_ADC2_CLK_ENABLE();

    ADC_CommonInit(&hadc2, ADC2);
    hadc2.Init.ScanConvMode = ENABLE;
    hadc2.Init.NbrOfConversion = num_channels;
    hadc2.Init.EOCSelection = ADC_EOC_SEQ_CONV;

    HAL_ADC_Init(&hadc2);

    memcpy(adc2_channels, channels, num_channels * sizeof(uint32_t));
    adc2_num_channels = num_channels;

    ADC_ConfigChannels(&hadc2, channels, num_channels);
}

int ADC2_ReadMulti(uint32_t *out_buf, uint8_t buf_len)
{
    if (out_buf == NULL || buf_len < adc2_num_channels || adc2_num_channels == 0) {
        return -1;
    }

    if (HAL_ADC_Start(&hadc2) != HAL_OK) return -1;

    for (uint8_t i = 0; i < adc2_num_channels; ++i) {
        if (HAL_ADC_PollForConversion(&hadc2, HAL_MAX_DELAY) != HAL_OK) {
            HAL_ADC_Stop(&hadc2);
            return -1;
        }
        out_buf[i] = HAL_ADC_GetValue(&hadc2);
    }

    HAL_ADC_Stop(&hadc2);
    return adc2_num_channels;
}

/* If ADC2 single-channel is used, read the first configured channel */
uint32_t ADC2_ReadRaw(void)
{
    uint32_t value = 0;
    if (ADC2_ReadMulti(&value, 1) > 0) {
        return value;
    }
    return 0;
}

float ADC2_ReadVoltage(float vref)
{
    uint32_t raw = ADC2_ReadRaw();
    return ((float)raw * vref) / 4095.0f;
}

















// /*
// adc_read.c
// phronomorphz
// */

// #include "adc_read.h"

// /* ADC handle */
// static ADC_HandleTypeDef hadc1;

// /* ADC1 initialization
//  * ADC1, Channel 3 (PA3)
//  */
// void ADC1_Init(void)
// {
//     __HAL_RCC_ADC1_CLK_ENABLE();
//     __HAL_RCC_GPIOA_CLK_ENABLE();

//     /* GPIO configuration: PA3 -> ADC1_IN3 */
//     GPIO_InitTypeDef GPIO_InitStruct = {0};
//     GPIO_InitStruct.Pin  = GPIO_PIN_3;
//     GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
//     GPIO_InitStruct.Pull = GPIO_NOPULL;
//     HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

//     /* ADC configuration */
//     hadc1.Instance                   = ADC1;
//     hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
//     hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
//     hadc1.Init.ScanConvMode          = DISABLE;
//     hadc1.Init.ContinuousConvMode    = DISABLE;
//     hadc1.Init.DiscontinuousConvMode = DISABLE;
//     hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
//     hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
//     hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
//     hadc1.Init.NbrOfConversion       = 1;
//     hadc1.Init.DMAContinuousRequests = DISABLE;
//     hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;

//     HAL_ADC_Init(&hadc1);

//     /* ADC channel configuration */
//     ADC_ChannelConfTypeDef sConfig = {0};
//     sConfig.Channel      = ADC_CHANNEL_3;
//     sConfig.Rank         = 1;
//     sConfig.SamplingTime = ADC_SAMPLETIME_144CYCLES;

//     HAL_ADC_ConfigChannel(&hadc1, &sConfig);
// }

// /* Read raw ADC value (0–4095) */
// uint32_t ADC1_ReadRaw(void)
// {
//     HAL_ADC_Start(&hadc1);
//     HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);

//     uint32_t value = HAL_ADC_GetValue(&hadc1);

//     HAL_ADC_Stop(&hadc1);
//     return value;
// }

// /* Read voltage (V)
//  * vref usually = 3.3f
//  */
// float ADC1_ReadVoltage(float vref)
// {
//     uint32_t raw = ADC1_ReadRaw();
//     return ((float)raw * vref) / 4095.0f;
// }
