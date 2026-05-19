/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */

#include "DSO_MENU.h"
#include "Drivers/ili9341/ili9341_driver.h"
#include "Drivers/DSO_DAC/DSO_DAC.h"

DSO_Vertical_Gear_e current_v_gear = V_GEAR_1X;  // 默认1X档位
System_State_e current_sys_state = SYS_STATE_WAVEFORM; // 默认在波形界面
Param_Focus_e current_focus = FOCUS_TIMEBASE;    // 默认焦点在时基上

// 高级菜单相关变量
#define MENU_ITEM_COUNT 7
const char* menu_items[MENU_ITEM_COUNT] = {
   "1. Execute AUTO Setup",
    "2. FFT Spectrum Analysis",
    "3. System Calibration",
    "4. AC/DC Coupling Switch",  
    "5. Vertical Sensitivity", 
    "6. Adj Calib Freq",
    "7. Measurement Params"   
};
uint8_t menu_cursor = 0; // 菜单光标
uint8_t current_ac_dc = 1; // 默认 1:DC, 2:AC

/**
 * @brief  处理主波形界面下的按键
 */
static void Process_Waveform_State(Key_Value_e key) 
{
    switch (key) {
        case KEY_ENTER_VAL:
            current_focus = (Param_Focus_e)((current_focus + 1) % 2);
            DSO_UI_Draw_Focus_State();
            break;

        case KEY_UP_VAL:
            if (current_focus == FOCUS_TIMEBASE) {
                DSO_Control_Timebase_Switch(KEY_UP_VAL);
            } else if (current_focus == FOCUS_TRIGGER) {
                // 批注：调用已在 DSO_DAC.h 中声明的函数
                DSO_Update_Trigger_Level(KEY_UP_VAL, current_v_gear);
            }
            break;

        case KEY_DOWN_VAL:
         if (current_focus == FOCUS_TIMEBASE) {
                DSO_Control_Timebase_Switch(KEY_DOWN_VAL);
            } else if (current_focus == FOCUS_TRIGGER) {
                DSO_Update_Trigger_Level(KEY_DOWN_VAL, current_v_gear);
            }
            break;

        case KEY_KEY0_VAL:
            if (current_focus == FOCUS_TIMEBASE) {
                DSO_Control_Timebase_Switch(KEY_KEY0_VAL); 
            } 
            else if (current_focus == FOCUS_TRIGGER) {
                DSO_Update_Trigger_Level(KEY_KEY0_VAL, current_v_gear); 
            }
            break;
            
        case KEY_BACK_VAL:
            ILI9341_draw_string(140, 300, "Mode: WAIT", RED);
            Arm_Single_Trigger();
            break;

        case KEY_KEY1_VAL:
            current_sys_state = SYS_STATE_MENU;
            menu_cursor = 0;
            ILI9341_clear(BLACK);
            DSO_UI_Draw_System_Menu(menu_cursor);
            break;
       
        default:
            break;
    }
}

/**
 * @brief  处理高级菜单界面下的按键
 */
static void Process_Menu_State(Key_Value_e key) 
{
    switch (key) {
        case KEY_UP_VAL:
            if (menu_cursor > 0) menu_cursor--;
            else menu_cursor = MENU_ITEM_COUNT - 1;
            DSO_UI_Draw_System_Menu(menu_cursor);
            break;

        case KEY_DOWN_VAL:
            if (menu_cursor < MENU_ITEM_COUNT - 1) menu_cursor++;
            else menu_cursor = 0;
            DSO_UI_Draw_System_Menu(menu_cursor);
            break;
        //翻页
        case KEY_ENTER_VAL:
            if (menu_cursor == 0) {
                DSO_Execute_AUTO(); 
                current_sys_state = SYS_STATE_WAVEFORM;
                DSO_UI_Init();
                dma_done_flag = true;
            } //auto
            else if (menu_cursor == 1) {
                current_sys_state = SYS_STATE_FFT;
                DSO_Execute_FFT_Analysis(adc_buf, current_v_gear);
                DSO_Draw_Spectrum_Screen();
            } //fft
            else if (menu_cursor == 2) {
                current_sys_state = SYS_STATE_CAL;
                DSO_Execute_Self_Calibration(); 
                current_sys_state = SYS_STATE_WAVEFORM;
                DSO_UI_Init();
            }//自校正
            else if (menu_cursor == 3) {
                if(current_ac_dc == 1) {
                    current_ac_dc = 2;
                    selectChannelB(1); 
                    ILI9341_fill(20, 200, 240, 220, BLACK); 
                    ILI9341_draw_string(20, 200, "Coupling: DC", GREEN);
                } else {
                    current_ac_dc = 1;
                    selectChannelB(2); 
                    ILI9341_fill(20, 200, 240, 220, BLACK);
                    ILI9341_draw_string(20, 200, "Coupling: AC", GREEN);
                }
            }//交直流耦合
            else if (menu_cursor == 4) {
                if (current_v_gear == V_GEAR_1X) current_v_gear = V_GEAR_10X;
                else if (current_v_gear == V_GEAR_10X) current_v_gear = V_GEAR_100X;
                else current_v_gear = V_GEAR_1X;

                Switch_Hardware_Gain(current_v_gear); 

                ILI9341_fill(20, 200, 240, 220, BLACK); 
                if(current_v_gear == V_GEAR_1X) {
                    ILI9341_draw_string(20, 200, "V_Gear: 1V/div", GREEN);
                } else if(current_v_gear == V_GEAR_10X) {
                    ILI9341_draw_string(20, 200, "V_Gear: 0.1V/div", GREEN);
                } else {
                    ILI9341_draw_string(20, 200, "V_Gear: 10mV/div", GREEN);
                }
            }
            else if (menu_cursor == 5) {
                current_sys_state = SYS_STATE_CAL_FREQ;
                DSO_UI_Draw_Calib_Freq_Page();
            }
            else if (menu_cursor == 6) {
                current_sys_state = SYS_STATE_MEASURE;
                extern void DSO_UI_Draw_Measure_Page(void);
                DSO_UI_Draw_Measure_Page();
            }
            break;
            
        case KEY_BACK_VAL:
        case KEY_KEY1_VAL:
            current_sys_state = SYS_STATE_WAVEFORM;
            DSO_UI_Init();
            break;

        default:
            break;
    }
}

/**
 * @brief  总的按键分发函数
 */
void Menu_Process_Key(Key_Value_e key) 
{
    if (key == KEY_NONE) return;

    switch (current_sys_state) {
        case SYS_STATE_WAVEFORM:
            Process_Waveform_State(key);
            break;

        case SYS_STATE_MENU:
            Process_Menu_State(key);
            break;

        case SYS_STATE_FFT:
            if (key == KEY_BACK_VAL || key == KEY_KEY1_VAL) {
                current_sys_state = SYS_STATE_WAVEFORM;
                DSO_UI_Init();
            }
            break;
            
        case SYS_STATE_CAL:
        case SYS_STATE_CAL_FREQ:
            if (key == KEY_UP_VAL) {
                if (current_calib_freq_khz < 200) {
                    current_calib_freq_khz += 10;
                    DSO_Set_Calib_Freq(current_calib_freq_khz);
                    DSO_UI_Draw_Calib_Freq_Page();
                }
            } 
            else if (key == KEY_DOWN_VAL) {
                if (current_calib_freq_khz > 10) {
                    current_calib_freq_khz -= 10;
                    DSO_Set_Calib_Freq(current_calib_freq_khz);
                    DSO_UI_Draw_Calib_Freq_Page();
                }
            } 
            else if (key == KEY_ENTER_VAL || key == KEY_BACK_VAL) {
                current_sys_state = SYS_STATE_MENU;
                ILI9341_clear(BLACK);
                DSO_UI_Draw_System_Menu(menu_cursor);
            }
            break;

        case SYS_STATE_MEASURE:
            if (key == KEY_BACK_VAL || key == KEY_ENTER_VAL || key == KEY_KEY1_VAL) {
                current_sys_state = SYS_STATE_MENU;
                ILI9341_clear(BLACK);
                DSO_UI_Draw_System_Menu(menu_cursor);
            }
            break;
            
        default:
            break;
    }
}

/**
 * @brief  在屏幕右上角显示当前 UP/DOWN 键控制的焦点是什么
 */
void DSO_UI_Draw_Focus_State(void) 
{
    ILI9341_fill(0, 288, 135, 303, BLACK); 
    ILI9341_draw_string(0, 288, "Set:", WHITE);
    char buf[20]; 

    if (current_focus == FOCUS_TIMEBASE) {
        ILI9341_draw_string(35, 288, "Time", CYAN);
        if (t_div_step_us >= 1000.0f) {
            sprintf(buf, "(%dms)", (int)(t_div_step_us / 1000.0f));
        } else {
            sprintf(buf, "(%dus)", (int)t_div_step_us);
        }
        ILI9341_draw_string(75, 288, buf, GREEN); 
    } else if (current_focus == FOCUS_TRIGGER) {
        ILI9341_draw_string(35, 288, "Trig", YELLOW);
        float step_v = (float)trig_step_mv / 1000.0f;
        sprintf(buf, "(%.2fV)", step_v); 
        ILI9341_draw_string(75, 288, buf, GREEN);
    }
}

/**
 * @brief  绘制高级设置菜单列表
 */
void DSO_UI_Draw_System_Menu(uint8_t menu_index) 
{
    ILI9341_draw_string(50, 20, "--- SYSTEM MENU ---", YELLOW);
    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
        if (i == menu_index) {
            ILI9341_draw_string(20, 60 + i * 30, menu_items[i], RED);
            ILI9341_draw_char(5, 60 + i * 30, '>', 0, RED);
        } else {
            ILI9341_draw_string(20, 60 + i * 30, menu_items[i], WHITE);
            ILI9341_draw_char(5, 60 + i * 30, ' ', 0, BLACK);
        }
    }
}

void DSO_UI_Draw_Calib_Freq_Page(void) {
    ILI9341_clear(BLACK);
    ILI9341_draw_string(40, 50, "--- Calib Freq ---", YELLOW);
    char buf[30];
    sprintf(buf, "Freq: %d kHz", current_calib_freq_khz);
    ILI9341_draw_string(60, 120, buf, CYAN);
    ILI9341_draw_string(30, 200, "UP/DN: +/- 10kHz", WHITE);
    ILI9341_draw_string(30, 230, "ENTER: Back", GREEN);
}