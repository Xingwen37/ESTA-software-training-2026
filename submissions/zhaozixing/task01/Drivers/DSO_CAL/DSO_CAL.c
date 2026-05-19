/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */


#include "main.h"

/**
 * @brief  全自动示波器自校正程序
 * @note   自动探测当前频率，同步 PWM，并修正 -5~5V 映射误差
 */
void DSO_Execute_Self_Calibration(void)
{
    float measure_v_max, measure_v_min, measure_vpp, measure_freq;
    

    DSO_Calculate_Params_Raw(adc_buf, &measure_v_max, &measure_v_min, &measure_vpp, &measure_freq, real_sample_rate_hz, V_GEAR_1X);

    uint32_t sync_freq_khz = (measure_freq > 10.0f) ? (uint32_t)(measure_freq / 1000.0f) : 10;
    if (sync_freq_khz > 200) sync_freq_khz = 200; // 硬件最高限速
    if (sync_freq_khz < 10)  sync_freq_khz = 10;  // 硬件最低限速
    
    DSO_Set_Calib_Freq(sync_freq_khz); 
    delayms(100); // 等待定时器与外围硬件稳定

    // 等待用户接入 PWM 探头
    ILI9341_clear(BLACK);
    char buf[40];
    sprintf(buf, "Output PWM: %d kHz", sync_freq_khz);
    ILI9341_draw_string(20, 70, buf, CYAN);
    ILI9341_draw_string(20, 100, "1. Connect Probe to PWM", YELLOW);
    ILI9341_draw_string(20, 130, "2. Press ENTER to Calib", WHITE);
    
    while(DL_GPIO_readPins(KEY_ENTER_PORT, KEY_ENTER_ENTER_PIN) != 0); 
    delayms(200); // 消除按键抖动
    while(DL_GPIO_readPins(KEY_ENTER_PORT, KEY_ENTER_ENTER_PIN) == 0); 

    ILI9341_fill(0, 130, 240, 160, BLACK);
    ILI9341_draw_string(20, 130, "Calibrating...", GREEN);

 
    Force_Software_Capture(); 
    DSO_Calculate_Params_Raw(adc_buf, &measure_v_max, &measure_v_min, &measure_vpp, &measure_freq, real_sample_rate_hz, V_GEAR_1X);

    float target_vpp = 10.0f;


    if(measure_vpp > 0.5f) {
        cal_v_gain = target_vpp / measure_vpp; 
    }


    float target_freq_hz = (float)sync_freq_khz * 1000.0f;
    if(measure_freq > 10.0f) { 
        cal_f_gain = target_freq_hz / measure_freq;
    }

    // 6. UI 展示校准结果
    ILI9341_clear(BLACK);
    ILI9341_draw_string(20, 20, "Calibration Done!", GREEN);
    
    ILI9341_draw_string(20, 50, "V_Gain:", WHITE);
    ILI9341_float_3_display(100, 50, cal_v_gain, YELLOW); 
    

    
    ILI9341_draw_string(20, 110, "F_Gain:", WHITE);
    ILI9341_float_3_display(100, 110, cal_f_gain, YELLOW);
    
    delayms(2500); 
    ILI9341_clear(BLACK);
}