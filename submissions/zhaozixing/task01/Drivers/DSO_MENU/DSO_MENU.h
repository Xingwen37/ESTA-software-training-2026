/*
 * menu.h
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */

#ifndef _DSO_MENU_H
#define _DSO_MENU_H


typedef enum {
    V_GEAR_1X   = 0,  // 原信号档
    V_GEAR_10X  = 1,  // 放大10倍
    V_GEAR_100X = 2   // 放大100倍
} DSO_Vertical_Gear_e;

#include "main.h"
#include "Drivers/DSO_KEY/DSO_KEY.h"





// 系统运行状态枚举
typedef enum {
    SYS_STATE_WAVEFORM, // 主波形显示界面
    SYS_STATE_MENU,     // 高级选项菜单界面
    SYS_STATE_FFT,      // FFT频谱显示界面
    SYS_STATE_CAL,       // 自校准界面
    SYS_STATE_CAL_FREQ,  //频率调节状态
    SYS_STATE_MEASURE,
} System_State_e;

// 波形界面下的控制焦点枚举
typedef enum {
    FOCUS_TIMEBASE,     // 正在调节时基
    FOCUS_TRIGGER       // 正在调节触发电平
} Param_Focus_e;

extern DSO_Vertical_Gear_e current_v_gear;
extern System_State_e current_sys_state;
extern Param_Focus_e current_focus;
extern uint8_t current_ac_dc;


// 核心处理函数
void Menu_Process_Key(Key_Value_e key);
void DSO_UI_Draw_Focus_State(void);
void DSO_UI_Draw_System_Menu(uint8_t menu_index);
void DSO_UI_Draw_Calib_Freq_Page(void);
#endif /* INC_MENU_H_ */
