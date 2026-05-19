/*
 * menu.h
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */
#ifndef _DSO_KEY_H_
#define _DSO_KEY_H_
#include "main.h"
extern uint8_t menu_flag;
extern uint8_t pwm_flag;
extern uint8_t cal_flag;
extern uint8_t fre_value;
extern float current_t_div_us;
extern float t_div_step_us;

typedef enum {
    KEY_NONE = 0,
    KEY_UP_VAL,
    KEY_DOWN_VAL,
    KEY_ENTER_VAL,
    KEY_BACK_VAL,
    KEY_KEY1_VAL,
    KEY_KEY0_VAL
} Key_Value_e;



void DSO_Control_Timebase_Switch(Key_Value_e key);
#endif