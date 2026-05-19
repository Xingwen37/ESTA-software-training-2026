/*
 * menu.h
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */

#ifndef _DSO_ADC_H_
#define _DSO_ADC_H_
#include "ti_msp_dl_config.h"
#include "main.h"
#include <stdint.h>
#include <stdbool.h>
#include "Drivers/DSO_MENU/DSO_MENU.h"
#include "arm_math.h"           
#include "arm_const_structs.h"  
#include <ti/driverlib/dl_adc12.h>

#define ADC_BUF_LEN           400
#define FFT_N 256



typedef struct {
    float V_Base; // 基波电压幅值 (1次)
    float V_H2;   // 2次谐波电压
    float V_H3;   // 3次谐波电压
    float V_H4;   // 4次谐波电压
    float V_H5;   // 5次谐波电压
} Harmonic_Result_t;

extern uint8_t adc_flag;
extern uint16_t adc_buf[ADC_BUF_LEN];      // DMA搬运目标缓冲区
extern uint16_t adc_buf2[ADC_BUF_LEN];
extern volatile bool dma_done_flag;            // DMA传输完成标志
extern volatile bool trigger_armed_flag;
extern Harmonic_Result_t current_harmonics;
extern volatile bool test_trigger_flag;
extern uint32_t real_sample_rate_hz;
extern uint32_t current_calib_freq_khz;

void DSO_ADC_Init(void);
void DSO_Software_Wait_Trigger(void);
void Arm_Single_Trigger(void);
void DMA_IRQHandler(void);
void DSO_Set_Timebase(float new_t_div_us);
float DSO_Calculate_Phase_Diff(uint16_t *p_ch1, uint16_t *p_ch2);
void DSO_Set_Calib_Freq(uint32_t freq_khz);
void Force_Software_Capture(void);
void DSO_Execute_AUTO(void);
void DSO_Execute_FFT_Analysis(uint16_t *adc_buf, DSO_Vertical_Gear_e v_gear);
#endif
