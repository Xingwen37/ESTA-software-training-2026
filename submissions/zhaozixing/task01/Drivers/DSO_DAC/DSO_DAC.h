/*
 * menu.h
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */
#ifndef _DSO_DAC_H_
#define _DSO_DAC_H_

#include "ti_msp_dl_config.h"
#include "Drivers/ili9341/ili9341_driver.h"
#include "Drivers/DSO_DISP/DSO_DISP.h"
#include <stdint.h>
#include <stdbool.h>
#include "main.h"
extern int32_t trig_step_mv;

void DSO_Execute_AUTO(void);
void DSO_Execute_FFT_Analysis(uint16_t *adc_buf, DSO_Vertical_Gear_e v_gear);
void DSO_Calculate_Params(uint16_t *adc_buf, float *v_max, float *v_min, float *vpp, float *freq, uint32_t current_sample_rate, DSO_Vertical_Gear_e v_gear);


#endif
