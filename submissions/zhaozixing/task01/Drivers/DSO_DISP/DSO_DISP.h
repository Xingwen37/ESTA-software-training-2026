/*
 * menu.h
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */

 /*
 * dso_display.h
 * 示波器 UI 与波形显示应用层
 */

#ifndef _DSO_DISP_H_
#define _DSO_DISP_H_

#define WAVE_WIDTH      200   // 10 div * 20 点/div 
#define WAVE_HEIGHT     320   // 10 div * 32 点/div 

#define WAVE_X_START    20    // (240 - 200) / 2
#define WAVE_Y_START    0    // 留出顶部显示参数的空间

#define GRID_COLOR     WHITE

#include "Drivers/ili9341/ili9341_driver.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>
#include "Drivers/DSO_ADC/DSO_ADC.h"

void DSO_UI_Init(void);
void DSO_Draw_Grid(void);
void DSO_Draw_Waveform(uint16_t *adc_buf, uint16_t *adc_buf2);
void DSO_UI_Refresh_Params(
    float vpp1, float f1, 
    float vpp2, float f2, float phase);

void DSO_Draw_Spectrum_Screen(void);
void DSO_UI_Show_Timebase_Text(float t_us);






#endif
