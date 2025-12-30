/*
main_app.h 
phronomorphz
*/
#ifndef MAIN_APP_H_
#define MAIN_APP_H_

#define N_CHANELS 16

#include "main.h"

#define HEADER 0xA5A5

void MainApp_Init(void);
void MainApp_Run(void);

#pragma pack(push, 1)
typedef struct {
    uint16_t header;
    uint16_t sequence;
    uint16_t n_channels;
    uint16_t adc_raw[N_CHANELS];
}adc_raw;
#pragma pack(pop)

extern adc_raw adc_data_raw;

#endif 