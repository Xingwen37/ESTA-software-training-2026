/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */



#include "DSO_ADC.h"
#include <stdlib.h>

#define DMA_TRANSFER_SIZE  400   // 每次的ADC数据数量


Harmonic_Result_t current_harmonics;
uint16_t gDstData[DMA_TRANSFER_SIZE]; 
uint16_t adc_buf[ADC_BUF_LEN] = {0};  // DMA存ADC结果
uint16_t adc_buf2[ADC_BUF_LEN] = {0}; 

volatile bool dma_done_flag = false;      // DMA完成标志
volatile bool trigger_armed_flag = false;// 是否已经按下单次触发键
volatile bool test_trigger_flag= false;

static float fft_cplx_buf[FFT_N * 2]; 
static float fft_mag_buf[FFT_N]; // 存放幅频特性结果

extern float dac_out_voltage; 
extern float current_t_div_us;

uint32_t real_sample_rate_hz = 1000000;
uint32_t current_calib_freq_khz = 10; 


/**
 * @brief  进入按键调用准备状态
 * @note   调用此函数后，系统进入等待硬件边沿信号的状态
 */

void Arm_Single_Trigger(void)
{
dma_done_flag = false;

    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_disableChannel(DMA, DMA_CH1_CHAN_ID);

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0X40556280);
    DL_DMA_setSrcAddr(DMA, DMA_CH1_CHAN_ID, (uint32_t)0x40558280);
    
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&adc_buf[0]);
    DL_DMA_setDestAddr(DMA, DMA_CH1_CHAN_ID, (uint32_t)&adc_buf2[0]);

    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, ADC_BUF_LEN);
    DL_DMA_setTransferSize(DMA, DMA_CH1_CHAN_ID, ADC_BUF_LEN);

    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_ADC12_enableConversions(ADC12_1_INST);

    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_enableChannel(DMA, DMA_CH1_CHAN_ID);

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    trigger_armed_flag = true;
}


/**
 * @brief  计算真实波形参数（校准前）
 * @param  adc_buf:             DMA 数组
 * @param  v_max, v_min, vpp:   输出的真实电压参数指针 (单位: V)
 * @param  freq:                输出的频率指针 (单位: Hz)
 * @param  current_sample_rate: 当前定时器触发 ADC 的真实采样率
 * @param  v_gear:              当前的垂直放大档位
 */
void DSO_Calculate_Params_Raw(uint16_t *adc_buf, float *v_max, float *v_min, float *vpp, 
                          float *freq, uint32_t current_sample_rate, DSO_Vertical_Gear_e v_gear)
{
    uint16_t max_adc = 0;
    uint16_t min_adc = 4095;
    uint16_t i;
    
    // 寻找 ADC 原始数据的极值
    for(i = 0; i < ADC_BUF_LEN; i++) {
        if(adc_buf[i] > max_adc) max_adc = adc_buf[i];
        if(adc_buf[i] < min_adc) min_adc = adc_buf[i];
    }
    
    // 根据档位计算真实输入电压
    float gain = 1.0f;
    switch(v_gear) {
        case V_GEAR_1X:   gain = 1.0f;   break;
        case V_GEAR_10X:  gain = 10.1f;  break;
        case V_GEAR_100X: gain = 101.0f; break;
        default:          gain = 1.0f;   break;
    }
    
    // 比例 p = ADC值 / 4096.0
    float p_max = (float)max_adc / 4096.0f;
    float p_min = (float)min_adc / 4096.0f;
    
    *v_max = (p_max * 10.0f - 5.0f) / gain;
    *v_min = (p_min * 10.0f - 5.0f) / gain;
    *vpp   = *v_max - *v_min; 
    

    uint16_t v_mid = (max_adc + min_adc) / 2;
    uint16_t hysteresis = (max_adc - min_adc) / 10; // 10% 的迟滞窗口
    if (hysteresis < 10) hysteresis = 10;           // 保底迟滞，防止纯白噪声误触发

    uint16_t threshold_high = v_mid + hysteresis; // 高阈值
    uint16_t threshold_low  = v_mid - hysteresis; // 低阈值

    int16_t first_edge_idx = -1;
    int16_t last_edge_idx = -1;
    int cycle_count = 0;
    bool is_low = (adc_buf[0] < v_mid); // 初始电平状态评估

    for(i = 1; i < ADC_BUF_LEN; i++) {
        if (is_low) {
            if (adc_buf[i] >= threshold_high) {
                is_low = false; // 状态翻转为高
                if (first_edge_idx == -1) {
                    first_edge_idx = i;
                    last_edge_idx = i;
                } else {
                    last_edge_idx = i;
                    cycle_count++; // 完整记录一个周期
                }
            }
        } else {

            if (adc_buf[i] <= threshold_low) {
                is_low = true; // 状态翻转为低
            }
        }
    }

    if (cycle_count > 0 && first_edge_idx != last_edge_idx) {
     
        float avg_period_pts = (float)(last_edge_idx - first_edge_idx) / (float)cycle_count;
        
        float calculated_freq = (float)current_sample_rate / avg_period_pts;
        
  
        *freq = calculated_freq; 
        
   
    } else {
        *freq = 0.0f; 
    }
}


/**
 * @brief  计算真实波形参数（校准后）
 * @param  adc_buf:             DMA 数组
 * @param  v_max, v_min, vpp:   输出的真实电压参数指针 (单位: V)
 * @param  freq:                输出的频率指针 (单位: Hz)
 * @param  current_sample_rate: 当前定时器触发 ADC 的真实采样率
 * @param  v_gear:              当前的垂直放大档位
 */
void DSO_Calculate_Params(uint16_t *adc_buf, float *v_max, float *v_min, float *vpp, 
                          float *freq, uint32_t current_sample_rate, DSO_Vertical_Gear_e v_gear)
{
    uint16_t max_adc = 0;
    uint16_t min_adc = 4095;
    uint16_t i;
    

    for(i = 0; i < ADC_BUF_LEN; i++) {
        if(adc_buf[i] > max_adc) max_adc = adc_buf[i];
        if(adc_buf[i] < min_adc) min_adc = adc_buf[i];
    }
    

    uint16_t trig_level = (max_adc + min_adc) / 2; 
    int16_t edge1_idx = -1;
    int16_t edge2_idx = -1;
    
    for(i = 1; i < ADC_BUF_LEN; i++) {
        if(adc_buf[i-1] < trig_level && adc_buf[i] >= trig_level) {
            if(edge1_idx == -1) {
                edge1_idx = i;
            } else if(edge2_idx == -1) {
                if((i - edge1_idx) > 4) { 
                    edge2_idx = i;
                    break; 
                }
            }
        }
    }

    if(edge1_idx != -1 && edge2_idx != -1) {
        float raw_freq = (float)current_sample_rate / (float)(edge2_idx - edge1_idx);
        *freq = raw_freq * cal_f_gain;
    } else {
        *freq = 0.0f; 
    }


    float f_khz = (*freq) / 1000.0f;
    float comp_k = 1.0f;


    if (f_khz > 75.0f) {
        comp_k = 1.0f + (f_khz - 75.0f) * 0.072f;
        if (comp_k > 20.0f) comp_k = 20.0f; 
    }


    if (comp_k > 1.01f) {
        float center_adc = 2048.0f; 
        
        max_adc = 0; 
        min_adc = 4095;
        
        for(i = 0; i < ADC_BUF_LEN; i++) {
            int32_t val = adc_buf[i];
            
            if (val < 2048) {
                val = (int32_t)(center_adc - (center_adc - val) * comp_k);
                if(val < 0) val = 0;
            }
            
            adc_buf[i] = (uint16_t)val;
            
            if(adc_buf[i] > max_adc) max_adc = adc_buf[i];
            if(adc_buf[i] < min_adc) min_adc = adc_buf[i];
        }
    }


    float gain = 1.0f;
    if(v_gear == V_GEAR_10X)  gain = 10.1f;
    if(v_gear == V_GEAR_100X) gain = 101.0f;
    
  
    float p_max = (float)max_adc / 4096.0f;
    float p_min = (float)min_adc / 4096.0f;
    
    *v_max = (p_max * 10.0f - 5.0f) / gain;
    *v_min = (p_min * 10.0f - 5.0f) / gain;
    
    *vpp   = (*v_max - *v_min) * cal_v_gain; 
}


/**
 * @brief 在 FFT 结果中智能寻找谐波峰值
 * @param mag_buf  FFT 幅值数组
 * @param base_bin 基波所在的位置索引
 * @param n        要找的谐波倍数 
 */
static float get_harmonic_mag(float *mag_buf, int base_bin, int n) {
   int center_bin = base_bin * n;
    int search_range = n; // 倍数越大，可能的偏差越大，搜索范围也相应扩大
    float max_v = 0.0f;
    
    for(int i = center_bin - search_range; i <= center_bin + search_range; i++) {
        if(i > 1 && i < FFT_N / 2) { // 避开直流分量和奈奎斯特折叠频率
            if(mag_buf[i] > max_v) {
                max_v = mag_buf[i];
            }
        }
    }
    return max_v;
    
}

void DSO_Execute_FFT_Analysis(uint16_t *adc_buf, DSO_Vertical_Gear_e v_gear)
{
    float raw_v_max, raw_v_min, raw_vpp, raw_freq;

    // 等待提示
    ILI9341_clear(BLACK);
    ILI9341_draw_string(60, 150, "Optimizing FFT...", YELLOW);


    DSO_Set_Timebase(10.0f); // 极高速防混叠
    delayms(30);
    Force_Software_Capture();
    DSO_Calculate_Params_Raw(adc_buf, &raw_v_max, &raw_v_min, &raw_vpp, &raw_freq, real_sample_rate_hz, v_gear);

    if (raw_freq < 500.0f) {
        DSO_Set_Timebase(5000.0f); // 切到慢速抓低频
        delayms(30);
        Force_Software_Capture();
        DSO_Calculate_Params_Raw(adc_buf, &raw_v_max, &raw_v_min, &raw_vpp, &raw_freq, real_sample_rate_hz, v_gear);
    }


    if (raw_freq > 1.0f) {
       
        float optimal_t_div_us = 1000000.0f / raw_freq; 
        DSO_Set_Timebase(optimal_t_div_us);
    }

    
    delayms(50);
    Force_Software_Capture();

  
    
    //根据硬件档位确定缩放系数
    float gain = 1.0f;
    if(v_gear == V_GEAR_1X)   gain = 1.0f;
    if(v_gear == V_GEAR_10X)  gain = 10.1f;
    if(v_gear == V_GEAR_100X) gain = 101.0f;

    //求平均值去直流
    float dc_sum = 0;
    for(int i = 0; i < FFT_N; i++) {
        dc_sum += adc_buf[i];
    }
    float dc_avg = dc_sum / (float)FFT_N;

    //数据装填与加汉宁窗
    for(int i = 0; i < FFT_N; i++) {
        float voltage = (((float)adc_buf[i] - dc_avg) / 4096.0f * 10.0f) / gain;
        float window = 0.5f * (1.0f - cos(2.0f * PI * (float)i / (float)(FFT_N - 1)));
        voltage = voltage * window;
        
        fft_cplx_buf[2 * i]     = voltage; // 实部
        fft_cplx_buf[2 * i + 1] = 0.0f;    // 虚部
    }

    //执行 FFT
    arm_cfft_f32(&arm_cfft_sR_f32_len256, fft_cplx_buf, 0, 1);

    //计算复数的模长
    arm_cmplx_mag_f32(fft_cplx_buf, fft_mag_buf, FFT_N);

    // 归一化处理以还原真实的物理电压幅值
    float scale = (2.0f / (float)FFT_N) * 2.0f; 
    for(int i = 0; i < FFT_N / 2; i++) {
        fft_mag_buf[i] *= scale;
    }
    fft_mag_buf[0] = 0.0f;

    // 寻找基波索引
    float max_mag = 0;
    int base_idx = 1; 
    for(int i = 1; i < FFT_N / 2; i++) {
        if(fft_mag_buf[i] > max_mag) {
            max_mag = fft_mag_buf[i];
            base_idx = i;
        }
    }

    // 提取 1 ~ 5 次谐波 
    current_harmonics.V_Base = max_mag;
    current_harmonics.V_H2 = get_harmonic_mag(fft_mag_buf, base_idx, 2);
    current_harmonics.V_H3 = get_harmonic_mag(fft_mag_buf, base_idx, 3);
    current_harmonics.V_H4 = get_harmonic_mag(fft_mag_buf, base_idx, 4);
    current_harmonics.V_H5 = get_harmonic_mag(fft_mag_buf, base_idx, 5);
}


/**
 * @brief  动态更新示波器扫描速度 (Time/div)
 * @param  new_t_div_us 新的扫描速度，单位微秒
 */
void DSO_Set_Timebase(float new_t_div_us)
{


    if(new_t_div_us < 10.0f) new_t_div_us = 10.0f;
    if(new_t_div_us > 200000.0f) new_t_div_us = 200000.0f;
    
    current_t_div_us = new_t_div_us;


    float t_sample_us = current_t_div_us / 20.0f;


    real_sample_rate_hz = (uint32_t)(1000000.0f / t_sample_us);

    uint32_t load_value = (uint32_t)(t_sample_us * 80.0f) - 1;


    DL_TimerG_setLoadValue(TIMER_0_INST, load_value);

    DSO_UI_Show_Timebase_Text(current_t_div_us);
}


/**
 * @brief  软件强制采集一帧数据（专用于 AUTO 探测模式）
 * @note   无视外部触发引脚的状态，直接强行启动定时器开始采样
 */
void Force_Software_Capture(void)
{
    delayms(10);
  
    DL_TimerA_stopCounter(TIMER_0_INST);     

    Arm_Single_Trigger();

    DL_TimerA_startCounter(TIMER_0_INST);
    

    uint32_t timeout = 0;
    while (dma_done_flag == false) {
        timeout++;
        if (timeout > 5000000) { 
            DL_TimerA_stopCounter(TIMER_0_INST); 
            break; 
        }
    }
    
    dma_done_flag = false;
    trigger_armed_flag = false;
}

/**
 * @brief  执行一键 AUTO 自动设置
 */
void DSO_Execute_AUTO(void)
{
    float raw_v_max, raw_v_min, raw_vpp, raw_freq;
    
    ILI9341_draw_string(100, 150, " AUTOing", YELLOW);
    

    current_v_gear = V_GEAR_1X;
    Switch_Hardware_Gain(current_v_gear); 
    DSO_Set_Timebase(500.0f); // 给一个适中的时基探测初始幅度
    delayms(40);
    Force_Software_Capture();
    DSO_Calculate_Params_Raw(adc_buf, &raw_v_max, &raw_v_min, &raw_vpp, &raw_freq, real_sample_rate_hz, current_v_gear);

    // 第一级判别
    if (raw_vpp < 0.8f) {
        current_v_gear = V_GEAR_10X;
        Switch_Hardware_Gain(current_v_gear); 
        delayms(40); 
        Force_Software_Capture();
        DSO_Calculate_Params_Raw(adc_buf, &raw_v_max, &raw_v_min, &raw_vpp, &raw_freq, real_sample_rate_hz, current_v_gear);

        // 第二级判别
        if (raw_vpp < 0.09f) {
            current_v_gear = V_GEAR_100X;
            Switch_Hardware_Gain(current_v_gear); 
            delayms(40);
        }
    }
    float test_timebases[] = {20.0f, 200.0f, 2000.0f, 20000.0f, 200000.0f, 500000.0f};
    int num_tb = sizeof(test_timebases) / sizeof(test_timebases[0]);
    bool freq_found = false;

    for (int i = 0; i < num_tb; i++) {
        DSO_Set_Timebase(test_timebases[i]);
        delayms(40); 
        Force_Software_Capture();
        DSO_Calculate_Params_Raw(adc_buf, &raw_v_max, &raw_v_min, &raw_vpp, &raw_freq, real_sample_rate_hz, current_v_gear);

        if (raw_freq > 0.1f) {
            freq_found = true;
            break; // 停止向更慢的时基扫描，防止无谓的阻塞
        }
    }

    if (freq_found && raw_freq >= 0.4f) { 
        float target_t_div_us = 300000.0f / raw_freq;
        
        // 对算出的时基进行强制封顶保护
        if (target_t_div_us > 1000000.0f) {
            target_t_div_us = 1000000.0f; // 最大允许 1s/div
        }
        
        DSO_Set_Timebase(target_t_div_us);
    } else {
        // 保底防御：如果是纯直流，给定默认中低速档位
        DSO_Set_Timebase(50000.0f);
    }

   


    float gain = 1.0f;
    if (current_v_gear == V_GEAR_10X)  gain = 10.1f;  
    if (current_v_gear == V_GEAR_100X) gain = 101.0f; 

    float v_avg = (raw_v_max + raw_v_min) / 2.0f;
    
    // 补偿直流偏移并映射到 0~3.3V
    float target_dac_v = ((v_avg * gain) + 5.0f) / 10.0f * 3.3f;
    
    if(target_dac_v < 0.0f) target_dac_v = 0.0f;
    if(target_dac_v > 3.3f) target_dac_v = 3.3f;
    
    dac_out_voltage = target_dac_v;
    uint16_t dac_code = (uint16_t)((dac_out_voltage / 3.3f) * 4095.0f);
    DL_DAC12_output12(DAC0, dac_code); 


    delayms(60); // 彻底等待 DAC 输出与定时器同步稳定
    Force_Software_Capture();
    
    ILI9341_fill(100, 150, 200, 170, BLACK); // 擦除 AUTOing 提示字样
}

float DSO_Calculate_Phase_Diff(uint16_t *p_ch1, uint16_t *p_ch2)
{
    uint32_t sum1 = 0, sum2 = 0;
    uint16_t dc1_center, dc2_center;
    int16_t ch1_edge1_idx = -1; // CH1 第一个上升沿索引
    int16_t ch1_edge2_idx = -1; // CH1 第二个上升沿索引 (用于算周期)
    int16_t ch2_edge_idx  = -1; // CH2 离 CH1 第一个沿最近的上升沿索引
    int i;

    for(i = 0; i < ADC_BUF_LEN; i++) {
        sum1 += p_ch1[i];
        sum2 += p_ch2[i];
    }
    dc1_center = sum1 / ADC_BUF_LEN;
    dc2_center = sum2 / ADC_BUF_LEN;

    for(i = 1; i < ADC_BUF_LEN; i++) {
        if(p_ch1[i-1] < dc1_center && p_ch1[i] >= dc1_center) {
            if(ch1_edge1_idx == -1) {
                // 找到了第一条边沿
                ch1_edge1_idx = i;
            } 
            else if (ch1_edge2_idx == -1) {
                // 找到第一条后，必须加入防抖距离，防止高频毛刺被误判为新周期
                if((i - ch1_edge1_idx) > 5) { 
                    ch1_edge2_idx = i; // 找到了第二条边沿 (完成一个完整周期)
                    break; 
                }
            }
        }
    }

    // 容错保护：如果 CH1 连一个完整的周期都没有(比如直线或频率太低)，直接退出
    if(ch1_edge1_idx == -1 || ch1_edge2_idx == -1) {
        return 0.0f; 
    }

    // 算出 CH1 一个完整周期占用的数组点数 (Time Period in points)
    float period_pts = (float)(ch1_edge2_idx - ch1_edge1_idx);

   
    for(i = 1; i < ADC_BUF_LEN; i++) {
        if(p_ch2[i-1] < dc2_center && p_ch2[i] >= dc2_center) {
            ch2_edge_idx = i;
            if (abs(ch2_edge_idx - ch1_edge1_idx) <= (period_pts / 2.0f) + 2) {
                break;
            }
        }
    }

    // 容错保护：如果 CH2 没有找到合格的边沿
    if(ch2_edge_idx == -1) return 0.0f;


    float delta_pts = (float)(ch2_edge_idx - ch1_edge1_idx);
    float phase_deg = (delta_pts / period_pts) * 360.0f;


    phase_deg = fabsf(phase_deg);
    if(phase_deg > 180.0f) {
        phase_deg = 360.0f - phase_deg;
    }

    return phase_deg;
}

/**
 * @brief 设置校准信号(PWM)频率，并强制保持 50% 占空比
 * @param freq_khz 目标频率 (10 - 200)
 */
void DSO_Set_Calib_Freq(uint32_t freq_khz)
{
    // 1. 限制范围
    if (freq_khz < 10) freq_khz = 10;
    if (freq_khz > 200) freq_khz = 200;
    current_calib_freq_khz = freq_khz;

    uint32_t total_ticks = 40000000 / (freq_khz * 1000);
    
    uint32_t load_value = total_ticks - 1;
    uint32_t cc_value = total_ticks / 2; 


    DL_TimerA_stopCounter(PWM_0_INST);

    DL_TimerA_setLoadValue(PWM_0_INST, load_value);
    DL_TimerA_setCaptureCompareValue(PWM_0_INST, cc_value, DL_TIMER_CC_1_INDEX);

    DL_TimerA_startCounter(PWM_0_INST);
}