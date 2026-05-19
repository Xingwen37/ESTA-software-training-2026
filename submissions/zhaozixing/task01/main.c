/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "main.h"
#include "arm_math.h"


float cal_v_gain = 1.0f;
float cal_f_gain = 1.0f;
float cal_v_offset = 0.0f;

float g_ch1_vpp = 0.0f, g_ch1_freq = 0.0f, g_ch1_max = 0.0f, g_ch1_min = 0.0f;
float g_ch2_vpp = 0.0f, g_ch2_freq = 0.0f, g_phase = 0.0f;

int main(void)
{
    SYSCFG_DL_init();
    ILI9341_init(BLACK);
    DSO_UI_Init();       
    DSO_UI_Draw_Focus_State(); 
    ILI9341_fill(150, 0, 240, 16, BLACK);
    
    Switch_Hardware_Gain(current_v_gear); 

    dma_done_flag = false;

    ILI9341_fill(140, 304, 240, 319, BLACK);
    ILI9341_draw_string(140, 304, "Stat:WAIT", RED);

    Arm_Single_Trigger(); 
    DL_TimerG_startCounter(PWM_0_INST); 

    uint8_t last_trig_state = 1;
    while (1)
    {
if (trigger_armed_flag == true) 
        {
            // 读取当前引脚真实电平 
            uint8_t current_trig_state = (DL_GPIO_readPins(EXT_TRIG_PORT, EXT_TRIG_PIN_PIN) != 0);

            // 捕捉下降沿
 
            if (last_trig_state == 1 && current_trig_state == 0)
            {
                DL_TimerG_startCounter(TIMER_0_INST); 
                trigger_armed_flag = false;           
            }
            
            // 更新历史状态
            last_trig_state = current_trig_state;
        }
        
  

        Key_Value_e key = DSO_Key_Scan(); 
        Menu_Process_Key(key);


        if (current_sys_state == SYS_STATE_WAVEFORM && dma_done_flag == true)
        {
            float ch1_v_max, ch1_v_min, ch1_vpp, ch1_freq;
            float ch2_v_max, ch2_v_min, ch2_vpp, ch2_freq;
            float phase_diff = 0.0f;
            // 计算
            DSO_Calculate_Params(adc_buf, &ch1_v_max, &ch1_v_min, &ch1_vpp, &ch1_freq, 
                                 real_sample_rate_hz, current_v_gear);
            DSO_Calculate_Params(adc_buf2, &ch2_v_max, &ch2_v_min, &ch2_vpp, &ch2_freq, 
                                 real_sample_rate_hz, current_v_gear);
            phase_diff = DSO_Calculate_Phase_Diff(adc_buf, adc_buf2);

            g_ch1_max = ch1_v_max; g_ch1_min = ch1_v_min; 
            g_ch1_vpp = ch1_vpp;   g_ch1_freq = ch1_freq;
            g_ch2_vpp = ch2_vpp;   g_ch2_freq = ch2_freq;
            g_phase = phase_diff;

            DSO_Draw_Waveform(adc_buf, adc_buf2);

            dma_done_flag = false;
            
    
           
        }

        
    }
    
}
/**
 * @brief ADC/DMA 完成中断（400个点搬运完成）
 */
void ADC12_0_INST_IRQHandler(void)
{
    // 检查是否是 DMA DONE 触发的 ADC 中断
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) 
    {
        case DL_ADC12_IIDX_DMA_DONE:

            DL_TimerA_stopCounter(TIMER_0_INST);
            DL_ADC12_clearInterruptStatus(ADC12_0_INST, DL_ADC12_INTERRUPT_DMA_DONE);    
            dma_done_flag = true;
            
            break;
            
        default:
            break;
    }
}
