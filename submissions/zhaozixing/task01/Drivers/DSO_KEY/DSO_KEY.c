/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */


#include "main.h"
float current_t_div_us = 200.0f; // 默认开机为 0.2ms/div
float t_div_step_us = 10.0f;     // 默认步进值


Key_Value_e DSO_Key_Scan(void)
{
    static uint8_t key_lock = 0;   // 按键自锁标志
    static uint8_t hold_time = 0;  // 长按计时器
    static Key_Value_e last_key = KEY_NONE;

    Key_Value_e current_key = KEY_NONE;
    
    // 读取引脚状态
    if (DL_GPIO_readPins(KEY_UP_PORT, KEY_UP_UP_PIN) == 0)               current_key = KEY_UP_VAL;
    else if (DL_GPIO_readPins(KEY_DOWN_PORT, KEY_DOWN_DOWN_PIN) == 0)    current_key = KEY_DOWN_VAL;
    else if (DL_GPIO_readPins(KEY_ENTER_PORT, KEY_ENTER_ENTER_PIN) == 0) current_key = KEY_ENTER_VAL;
    else if (DL_GPIO_readPins(KEY_BACK_PORT, KEY_BACK_BACK_PIN) == 0)    current_key = KEY_BACK_VAL;
    else if (DL_GPIO_readPins(KEY_KEY1_PORT, KEY_KEY1_PIN) == 0)         current_key = KEY_KEY1_VAL;
    else if (DL_GPIO_readPins(KEY_KEY0_PORT, KEY_KEY0_PIN) == 0)         current_key = KEY_KEY0_VAL;

    // 状态机
    if (current_key != KEY_NONE) 
    {
        if (key_lock == 0) 
        {
            delayms(20); //按下消抖
            key_lock = 1;
            hold_time = 0;
            last_key = current_key;
            return current_key; 
        }
        else if (current_key == last_key)
        {
            // 长按连发功能
            if (current_key == KEY_UP_VAL || current_key == KEY_DOWN_VAL) 
            {
                delayms(40);  
                hold_time++;
                if (hold_time > 10) 
                {
                    hold_time = 8; 
                    return current_key;
                }
            }
        }
    }
    else 
    {
        if (key_lock == 1) 
        {
            delayms(20); //松手消抖
            key_lock = 0; 
            hold_time = 0;
        }
    }

    return KEY_NONE;

}


void DSO_Control_Timebase_Switch(Key_Value_e key)
{
    if (key == KEY_UP_VAL) {
        DSO_Set_Timebase(current_t_div_us + t_div_step_us);
    } 
    else if (key == KEY_DOWN_VAL) {
        DSO_Set_Timebase(current_t_div_us - t_div_step_us);
    }
    else if (key == KEY_KEY0_VAL) {
        // 循环切换步进大小
        if(t_div_step_us == 10.0f)        t_div_step_us = 100.0f;
        else if(t_div_step_us == 100.0f)  t_div_step_us = 1000.0f;
        else if(t_div_step_us == 1000.0f) t_div_step_us = 10000.0f;
        else                              t_div_step_us = 10.0f;
        
        DSO_UI_Draw_Focus_State(); 
    }
}


