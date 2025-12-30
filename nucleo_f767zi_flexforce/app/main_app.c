/*
main_app.c 
phronomorphz 
*/

#include "main_app.h"
#include "adc_read.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
// #include <unistd.h>

extern TIM_HandleTypeDef htim6;
extern UART_HandleTypeDef huart3;
extern ADC_HandleTypeDef hadc1;

static uint32_t cnt = 0;
adc_raw adc_data_raw;
uint16_t isADCFinished = 0;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        cnt = (cnt == 999999999) ? 0 : cnt + 1;
        // cnt++;
    }
}

void init_timer(TIM_HandleTypeDef *htim){
  HAL_TIM_Base_Start_IT(htim);
  HAL_TIM_Base_Start(htim);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	isADCFinished = 1;
}

void MainApp_Init(void){
    // ADC1_Init();
    init_timer(&htim6);

    adc_data_raw.header = HEADER;
    adc_data_raw.n_channels = N_CHANELS;
    adc_data_raw.sequence = 0;
    for(int i = 0; i < N_CHANELS; ++i){
        adc_data_raw.adc_raw[i] = i;
    }
}
void MainApp_Run(void){
  printf("Hello from MainApp_Run!\r\n");

  uint32_t adc_buffer[N_CHANELS] = {0};

  HAL_ADC_Start_DMA(&hadc1, adc_buffer, N_CHANELS);
  MainApp_Init();
  uint16_t seq = 0;
  while(1){
    // uint32_t raw = ADC1_ReadRaw();
    // float voltage = ADC1_ReadVoltage(3.3f);
    // printf("ADC Raw: %lu, Voltage: %.2f V\r\n", raw, voltage);
    // HAL_Delay(100);

    // printf("cnt: %lu\r\n", cnt);
    // if(isADCFinished){
    //   isADCFinished = 0;
    //   printf("ADC Value: \r\n");
    //   for(int i = 0; i < N_CHANELS; ++i){
    //       printf("Channel %d: %d\r\n", i, adc_buffer[i]);
    //   }
    //   printf("\r\n");
    //   HAL_Delay(1000);
    // }
    
    // continue;

    if(cnt % 20 == 1){
      
      // uint32_t raw = ADC1_ReadRaw();
      // adc_data_raw.adc_raw[0] = (uint16_t)raw;
      for(int i = 0; i < N_CHANELS; ++i){
          adc_data_raw.adc_raw[i] = (uint16_t)adc_buffer[i];
      }
      adc_data_raw.sequence +=1;//= seq++;
      CDC_Transmit_FS((uint8_t*)&adc_data_raw, sizeof(adc_data_raw));
    }
  }
}

#if defined(__GNUC__)
int _write(int fd, char * ptr, int len) {
  HAL_UART_Transmit( & huart3, (uint8_t * ) ptr, len, HAL_MAX_DELAY);
  return len;
}
#elif defined(__ICCARM__)#include "LowLevelIOInterface.h"

size_t __write(int handle,
  const unsigned char * buffer, size_t size) {
  HAL_UART_Transmit( & huart7, (uint8_t * ) buffer, size, HAL_MAX_DELAY);
  return size;
}
#elif defined(__CC_ARM)
int fputc(int ch, FILE * f) {
  HAL_UART_Transmit( & huart7, (uint8_t * ) & ch, 1, HAL_MAX_DELAY);
  return ch;
}
#endif