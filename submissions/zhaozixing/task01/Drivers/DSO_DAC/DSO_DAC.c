/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */


#include "DSO_DAC.h"
float dac_out_voltage = 1.65f;
int32_t trig_step_mv = 100;  
static int32_t current_trigger_mv = 0; 

/**
 * @brief  精准调节触发目标电压、反算 DAC 并更新屏幕
 */
float DSO_Update_Trigger_Level(Key_Value_e key, DSO_Vertical_Gear_e gear)
{

    float gain = 1.0f;
    if (gear == V_GEAR_1X)   gain = 1.0f;
    if (gear == V_GEAR_10X)  gain = 10.0f;
    if (gear == V_GEAR_100X) gain = 100.0f;

    int32_t max_limit_mv = (int32_t)(5000.0f / gain);
    int32_t min_limit_mv = -max_limit_mv;

    // 3. 响应按键
    if (key == KEY_UP_VAL) {
        current_trigger_mv += trig_step_mv;
    } 
    else if (key == KEY_DOWN_VAL) {
        current_trigger_mv -= trig_step_mv;
    }
    else if (key == KEY_KEY0_VAL) {
        if (trig_step_mv == 10)       trig_step_mv = 100;
        else if (trig_step_mv == 100) trig_step_mv = 1000;
        else                          trig_step_mv = 10;
        
        DSO_UI_Draw_Focus_State(); 
    }

 
    if (current_trigger_mv > max_limit_mv) current_trigger_mv = max_limit_mv;
    if (current_trigger_mv < min_limit_mv) current_trigger_mv = min_limit_mv;

    float real_trig_v = (float)current_trigger_mv / 1000.0f;


    dac_out_voltage = ((real_trig_v * gain) + 5.0f) / 10.0f * 3.3f;


    if (dac_out_voltage > 3.3f) dac_out_voltage = 3.3f;
    if (dac_out_voltage < 0.0f) dac_out_voltage = 0.0f;

    uint16_t dac_code = (uint16_t)((dac_out_voltage / 3.3f) * 4095.0f);
    if (dac_code > 4095) dac_code = 4095;
    
               
    DL_DAC12_output12(DAC0, dac_code); 
    DL_DAC12_enable(DAC0);  

    ILI9341_fill(0, 0, 100, 16, BLACK); 
    char buf[20];
    sprintf(buf, "%.2fV", real_trig_v); 
    ILI9341_draw_string(5, 0, buf, GREEN);

    return real_trig_v;
}