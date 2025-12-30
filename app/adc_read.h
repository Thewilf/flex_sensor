/*
adc_read.h
phronomorphz
*/

#ifndef ADC_READ_H_
#define ADC_READ_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f7xx_hal.h"
#include <stdint.h>

/* Backwards-compatible single-channel ADC1 API */
void     ADC1_Init(void);
uint32_t ADC1_ReadRaw(void);
float    ADC1_ReadVoltage(float vref);

/* ADC2 single helpers (minimal) */
void     ADC2_Init(void);
uint32_t ADC2_ReadRaw(void);
float    ADC2_ReadVoltage(float vref);

/* Multi-channel APIs
 * - channels: pointer to array of ADC_CHANNEL_x constants (e.g. ADC_CHANNEL_3)
 * - num_channels: number of channels (1..16)
 *
 * Notes:
 * - GPIO pins for the selected ADC channels must be configured as analog inputs
 *   by the caller (CubeMX or manual HAL GPIO init).
 * - ReadMulti returns number of values written to out_buf, or -1 on error.
 */
void     ADC1_InitMulti(const uint32_t *channels, uint8_t num_channels);
int      ADC1_ReadMulti(uint32_t *out_buf, uint8_t buf_len);

void     ADC2_InitMulti(const uint32_t *channels, uint8_t num_channels);
int      ADC2_ReadMulti(uint32_t *out_buf, uint8_t buf_len);

#ifdef __cplusplus
}
#endif

#endif /* ADC_READ_H_ */















// /*
// adc_read.h
// phronomorphz
// */

// #ifndef ADC_READ_H_
// #define ADC_READ_H_

// #ifdef __cplusplus
// extern "C" {
// #endif

// #include "stm32f7xx_hal.h"

// /* Public functions */
// void     ADC1_Init(void);
// uint32_t ADC1_ReadRaw(void);
// float    ADC1_ReadVoltage(float vref);

// #ifdef __cplusplus
// }
// #endif

// #endif 