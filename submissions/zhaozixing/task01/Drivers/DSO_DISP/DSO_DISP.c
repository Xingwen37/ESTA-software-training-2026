/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */


#include "Drivers/ili9341/ili9341_driver.h"
#include "DSO_DISP.h"

static uint16_t old_y_coords[WAVE_WIDTH] = {0};
static uint16_t old_ch1_y[WAVE_WIDTH] = {0};
static uint16_t old_ch2_y[WAVE_WIDTH] = {0};
static bool is_first_frame = true;

const char* V_GEAR_TEXT[] = {"5V/div", "0.5V/div", "50mV/div"};

typedef enum {
    SW_GEAR_1X   = 1,    // 对应 1V/div (假设)
    SW_GEAR_10X  = 10,   // 对应 0.1V/div
    SW_GEAR_100X = 100   // 对应 0.01V/div
} DSO_Software_Gear_e;

extern float dac_out_voltage;

/**
 * @brief 初始化 UI 框架 (只画一次静态部分)
 */
void DSO_UI_Init(void) {
    ILI9341_clear(BLACK);
    DSO_Draw_Grid(); 
}

/**
 * @brief 绘制竖屏网格 (10div高, 10div宽)
 */
void DSO_Draw_Grid(void)
{
    uint16_t x, y;
    uint16_t x_step = 20;
    uint16_t y_step = 32;

    // 画水平网格线 (10div)
    for(y = 0; y <= 10; y++) {
        uint16_t y_pos = WAVE_Y_START + y * y_step;
        // 防越界保护
        if(y_pos >= 320) y_pos = 319; 
        for(x = WAVE_X_START; x <= WAVE_X_START + WAVE_WIDTH; x += 4) {
            ILI9341_draw_point(x, y_pos, GRID_COLOR);
        }
    }

    // 画垂直网格线
    for(x = 0; x <= (WAVE_WIDTH / x_step); x++) {
        uint16_t x_pos = WAVE_X_START + x * x_step;
        for(y = WAVE_Y_START; y <= WAVE_Y_START + WAVE_HEIGHT; y += 4) {
            if(y >= 320) break;
            ILI9341_draw_point(x_pos, y, GRID_COLOR);
        }
    }
}

/**
 * @brief 将 ADC 数据映射到屏幕并连线绘制
 * @param adc_buf: DMA 采集完成的 400 长度的数组
 */

void DSO_Draw_Waveform(uint16_t *adc_buf,uint16_t *adc_buf2) 
{
    uint16_t i;
    uint16_t new_ch1_y[WAVE_WIDTH];
    uint16_t new_ch2_y[WAVE_WIDTH];
    uint16_t trig_index = 0;
    
    // 保证稳定上升沿
    uint16_t max_adc=0, min_adc=4095;
    for(i=0; i<ADC_BUF_LEN; i++) {
        if(adc_buf[i] > max_adc) max_adc = adc_buf[i];
        if(adc_buf[i] < min_adc) min_adc = adc_buf[i];
    }
    uint16_t trig_level = (uint16_t)((dac_out_voltage / 3.3f) * 4095.0f);

    if (trig_level >= max_adc || trig_level <= min_adc) {
        trig_level = (max_adc + min_adc) / 2;
    }


    uint16_t center_adc1 = (max_adc + min_adc) / 2;

    uint16_t max_adc2 = 0, min_adc2 = 4095;
    for(i = 0; i < ADC_BUF_LEN; i++) {
        if(adc_buf2[i] > max_adc2) max_adc2 = adc_buf2[i];
        if(adc_buf2[i] < min_adc2) min_adc2 = adc_buf2[i];
    }
    uint16_t center_adc2 = (max_adc2 + min_adc2) / 2;
    
    for(i = 0; i < (ADC_BUF_LEN - WAVE_WIDTH); i++) {
        if(adc_buf[i] < trig_level && adc_buf[i+1] >= trig_level) {
            trig_index = i;
            break; 
        }
    }
    for(i = 0; i < WAVE_WIDTH; i++) {
        // --- CH1 处理 ---
        int32_t raw_val1 = adc_buf[trig_index + i];

        int32_t y_pos1 = 320 - (raw_val1 * 320) / 4096;
        
        if(y_pos1 <= 0) y_pos1 = 1; 
        if(y_pos1 >= 320) y_pos1 = 319; 
        
        new_ch1_y[i] = (uint16_t)y_pos1;

        // --- CH2 处理 ---
        int32_t raw_val2 = adc_buf2[trig_index + i];
        int32_t y_pos2 = 320 - (raw_val2 * 320) / 4096;
        
        if(y_pos2 <= 0) y_pos2 = 1; 
        if(y_pos2 >= 320) y_pos2 = 319; 
        
        new_ch2_y[i] = (uint16_t)y_pos2;
    }


    // 擦除旧波形
    if(!is_first_frame) {
        for(i = 0; i < WAVE_WIDTH - 1; i++) {
            ILI9341_draw_line(WAVE_X_START + i, old_ch1_y[i], WAVE_X_START + i + 1, old_ch1_y[i+1], BLACK);
            ILI9341_draw_line(WAVE_X_START + i, old_ch2_y[i], WAVE_X_START + i + 1, old_ch2_y[i+1], BLACK);
        }
    }
    is_first_frame = false;
    
    // 补画网格
    DSO_Draw_Grid();
    
    //绘制新波形，并保存当前坐标供下一帧擦除使用
    for(i = 0; i < WAVE_WIDTH - 1; i++) {
        ILI9341_draw_line(WAVE_X_START + i, new_ch1_y[i], WAVE_X_START + i + 1, new_ch1_y[i+1], YELLOW); // CH1 黄色
        ILI9341_draw_line(WAVE_X_START + i, new_ch2_y[i], WAVE_X_START + i + 1, new_ch2_y[i+1], CYAN);   // CH2 青色
                          
        old_ch1_y[i] = new_ch1_y[i];
        old_ch2_y[i] = new_ch2_y[i];
    }
    old_ch1_y[WAVE_WIDTH - 1] = new_ch1_y[WAVE_WIDTH - 1]; 
    old_ch2_y[WAVE_WIDTH - 1] = new_ch2_y[WAVE_WIDTH - 1];
}


/**
 * @brief 刷新参数区与状态区
 * @param vpp 测量出的峰峰值
 * @param freq 测量出的频率
 * @param gear 垂直灵敏度档位
 */
void DSO_UI_Refresh_Params(
    float vpp1, float f1, 
    float vpp2, float f2, float phase)
{

}

/**
 * @brief 在屏幕上绘制 1~5 次谐波的柱状图和具体数值
 * @note  建议清屏后全屏显示此界面
 */
void DSO_Draw_Spectrum_Screen(void)
{
    ILI9341_clear(BLACK);
    ILI9341_draw_string(60, 10, "Harmonic Analysis", CYAN);
    ILI9341_draw_line(10, 30, 230, 30, WHITE);

    // 以基波电压作为柱状图的 100% 高度参照
    float max_v = current_harmonics.V_Base;
    if(max_v < 0.001f) max_v = 1.0f;
    
    int bar_bottom = 200; // 柱状图底部 Y 坐标
    int max_height = 100; // 柱状图最大高度 100 像素
    int bar_width = 20;   // 每个柱子的宽度
    int spacing = 35;     // 柱子间距
    int start_x = 30;

    float values[5] = {current_harmonics.V_Base, current_harmonics.V_H2, 
                       current_harmonics.V_H3, current_harmonics.V_H4, current_harmonics.V_H5};
    const char* labels[5] = {"1st", "2nd", "3rd", "4th", "5th"};

    for(int i = 0; i < 5; i++) {
        int x = start_x + i * spacing;
        
        // 计算柱子高度
        int h = (int)((values[i] / max_v) * max_height);
        if (h > max_height) h = max_height;
        
        // 绘制柱状图
        ILI9341_fill(x, bar_bottom - max_height, x + bar_width, bar_bottom - h, BLACK);
        ILI9341_fill(x, bar_bottom - h, x + bar_width, bar_bottom, (i==0)?YELLOW:BLUE);
        
        // 画底下标签
        ILI9341_draw_string(x - 2, bar_bottom + 5, labels[i], WHITE);
    }

    // 在下方列表显示精确电压数值
    ILI9341_draw_line(10, 230, 230, 230, WHITE);
    
   ILI9341_draw_string(10, 235, "1st Harm:", YELLOW);
    ILI9341_float_3_display(90, 235, current_harmonics.V_Base, YELLOW);
    ILI9341_draw_char(150, 235, 'V', 0, YELLOW);

    ILI9341_draw_string(10, 251, "2nd Harm:", CYAN);
    ILI9341_float_3_display(90, 251, current_harmonics.V_H2, CYAN);
    ILI9341_draw_char(150, 251, 'V', 0, CYAN);

    ILI9341_draw_string(10, 267, "3rd Harm:", YELLOW);
    ILI9341_float_3_display(90, 267, current_harmonics.V_H3, YELLOW);
    ILI9341_draw_char(150, 267, 'V', 0, YELLOW);

    ILI9341_draw_string(10, 283, "4th Harm:", CYAN);
    ILI9341_float_3_display(90, 283, current_harmonics.V_H4, CYAN);
    ILI9341_draw_char(150, 283, 'V', 0, CYAN);

    ILI9341_draw_string(10, 299, "5th Harm:", YELLOW);
    ILI9341_float_3_display(90, 299, current_harmonics.V_H5, YELLOW);
    ILI9341_draw_char(150, 299, 'V', 0, YELLOW);
}



/**
 * @brief  即时更新示波器扫描速度数值 (适配新的双通道底部UI排版)
 */
void DSO_UI_Show_Timebase_Text(float t_us)
{
    char buf[30]; 
    ILI9341_fill(0, 304, 135, 319, BLACK); 

    if (t_us >= 100000.0f) { 
        float s = t_us / 1000000.0f;
        sprintf(buf, "T/div:%d.%03ds", (int)s, (int)((s - (int)s)*1000));
    } 
    else if (t_us >= 1000.0f) { 
        float ms = t_us / 1000.0f;
        sprintf(buf, "T/div:%d.%03dms", (int)ms, (int)((ms - (int)ms)*1000));
    } 
    else { 
        sprintf(buf, "T/div:%dus", (int)t_us);
    }
    
    ILI9341_draw_string(5, 304, buf, WHITE);
}

void DSO_UI_Fast_Refresh_Advanced_Menu(uint8_t current_ac_dc)
{

    ILI9341_fill(136, 288, 240, 319, BLACK);
    
    ILI9341_draw_string(140, 288, "Mode:", WHITE);
    if (current_ac_dc == 1) ILI9341_draw_string(185, 288, "DC", CYAN);
    else                    ILI9341_draw_string(185, 288, "AC", YELLOW);

    ILI9341_draw_string(140, 304, "Stat:STOP", RED);

}

void DSO_UI_Draw_Measure_Page(void)
{
    ILI9341_clear(BLACK);
    ILI9341_draw_string(40, 10, "--- MEASUREMENTS ---", YELLOW);

    // 假设这些变量已在 main.c 中定义并由 main.c 更新
    extern float g_ch1_vpp, g_ch1_freq, g_ch1_max, g_ch1_min;
    extern float g_ch2_vpp, g_ch2_freq, g_phase;

    char buf[40];

    // CH1 参数区
    ILI9341_draw_string(10, 40, "[Channel 1]", YELLOW);
    sprintf(buf, "Freq : %.2f Hz", g_ch1_freq);
    ILI9341_draw_string(20, 60, buf, WHITE);
    sprintf(buf, "Vpp  : %.4f V", g_ch1_vpp);
    ILI9341_draw_string(20, 80, buf, WHITE);


    // CH2 参数区
    ILI9341_draw_string(10, 150, "[Channel 2]", CYAN);
    sprintf(buf, "Freq : %.2f Hz", g_ch2_freq);
    ILI9341_draw_string(20, 170, buf, WHITE);
    sprintf(buf, "Vpp  : %.4f V", g_ch2_vpp);
    ILI9341_draw_string(20, 190, buf, WHITE);

    // 全局参数
    ILI9341_draw_string(10, 230, "[Global]", GREEN);
    sprintf(buf, "Phase: %.1f Deg", g_phase);
    ILI9341_draw_string(20, 250, buf, WHITE);

    ILI9341_draw_string(60, 300, "Press BACK to exit", GREEN);
}