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
#include "ti_msp_dl_config.h"
#include "ili9341_driver.h"
#include "string.h"
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#define ZERO_V_LINE_Y (23 + (4 * OSC_V_RES))
#define STD_FREQ    10000.0f  
#define STD_VPP     3.30f     
#define AVG_SAMPLES 8  
#define FFT_N 256
#define PI 3.1415926535f
#define ADC_BUFFER_SIZE  (OSC_WIDTH * 2)
uint16_t adc_buffer[ADC_BUFFER_SIZE] = {0};     
uint16_t wave_data_now[OSC_WIDTH] = {0};  
uint16_t last_y_coords[OSC_WIDTH] = {0};
uint16_t wave_data_last[OSC_WIDTH] = {ZERO_V_LINE_Y};
float v_pp = 0.0f;
float freq = 0.0f;
float vpp_avg_sum = 0, freq_avg_sum = 0;
int avg_count = 0;
uint8_t  speed_gear = 3;     
uint16_t last_y[OSC_WIDTH] = {120};
int v_gear = 2;
float trigger_level_v = 1.65f;
float fft_input_real[FFT_N];
float fft_input_imag[FFT_N];
float fft_output_mag[FFT_N / 2]; 
bool is_ac_coupled = false;
bool is_soft_auto = false;   
float soft_v_scale = 1.0f;   
int soft_center_adc = 2048;  
float vpp_base_noise = 0.0f; 
const float TIME_DIV_SEC[12] = {
     20e-6f,  50e-6f,   
    0.1e-3f, 0.2e-3f, 0.5e-3f,           
    1e-3f,   2e-3f,   5e-3f,             
    10e-3f,  20e-3f,  50e-3f,            
    0.1f,    0.2f                       
};
const char* GEAR_TEXT[12] = {
     " 20us", " 50us",
    "0.1ms", "0.2ms", "0.5ms",
    "  1ms", "  2ms", "  5ms",
    " 10ms", " 20ms", " 50ms",
    " 0.1s", " 0.2s",  
};
bool is_fft_mode = false; 
const char* VOLT_TEXT[3] = {"0.01V/div", "0.1V/div", " 1V/div"};
const uint32_t TIMER_LOAD_VALS[] = {
    21,       // 20us/div
    53,       // 50us/div
    106,      // 0.1ms/div
    213,      // 0.2ms/div
    533,      // 0.5ms/div
    1066,     // 1ms/div
    2133,     // 2ms/div
    5333,     // 5ms/div
    10666,    // 10ms/div
    21333,    // 20ms/div
    53333,    // 50ms/div
    106666,   // 0.1s/div
    213333,   // 0.2s/div  
};
bool is_single_mode = false; 
bool is_frozen = false;      
float vpp_calib_factor = 1.0000f; 
float freq_calib_factor = 1.0000f; 

void Calculate_And_Display_Measurements(void);
void Capture_ADC_Waveform(void);
void Draw_Oscilloscope_Grid(uint16_t start_x, uint16_t start_y, uint16_t gridColor);
void Draw_Waveform(uint16_t start_x, uint16_t start_y, uint16_t waveColor, uint16_t backColor, int trigger_offset);
void Speed_gear(void);
void V_gear(void);
void Perform_Hardware_Calibration(void);
void Perform_Hardware(void);
void Perform_FFT_Analysis(void);
void Draw_FFT_Full_Screen(void);
void FFT_gear(void);
void Update_Trigger_DAC(void);
void Trigger_Level_Control(void);
void Update_Hardware_AFE(void);
void AC_DC_Coupling_Handler(void);
void Apply_Soft_Auto(void) ;
void Soft_Auto_Handler(void);
void Auto_Timebase_SW(void);
int Find_Rising_Edge_Trigger(void) ;
void Run_Mode_Control(void);

int main(void)
{
    
    SYSCFG_DL_init();
    ILI9341_init(BLACK);
    
    DL_ADC12_enablePower(ADC12_0_INST);
    DL_TimerA_startCounter(PWM_0_INST);
    Draw_Oscilloscope_Grid(10, 20, GRAY);
    DL_TimerG_setLoadValue(TIMER_0_INST, TIMER_LOAD_VALS[speed_gear]);  
    while (1)
        {
            Speed_gear();
            V_gear();
            Perform_Hardware();
            FFT_gear();

            Run_Mode_Control();

            static int current_start_idx = 0; 

            if (is_frozen == false) {
                
                Capture_ADC_Waveform();
                current_start_idx = Find_Rising_Edge_Trigger();

                if (is_single_mode == true) {
                    is_frozen = true;
                }
            }
            /*if (is_frozen == false) {
            
            Capture_ADC_Waveform();
            
            int trigger_idx = Find_Rising_Edge_Trigger(); 
            
            if (is_single_mode == true) {
                if (trigger_idx >= 0 && trigger_idx < ADC_BUFFER_SIZE) {
                    current_start_idx = trigger_idx; 
                    is_frozen = true;                
                }
                else {
                }
            } 
            else {
                if (trigger_idx >= 0) {
                    current_start_idx = trigger_idx;
                } else {
                    current_start_idx = 0; 
                }
            }
           }*/
            Trigger_Level_Control();
            AC_DC_Coupling_Handler();
            Soft_Auto_Handler();

            if (is_fft_mode == true)
            {
                Perform_FFT_Analysis();
                Draw_FFT_Full_Screen();
            }
            else
            {
                ILI9341_draw_string(240, 0, "TB:", GREEN);
                ILI9341_draw_string(265, 0, GEAR_TEXT[speed_gear], GREEN);
                ILI9341_draw_string(10, 0, "Mode:", GREEN);
                ILI9341_draw_string(50, 0, VOLT_TEXT[v_gear], GREEN);


                Draw_Waveform(10, 20, YELLOW, BLACK, current_start_idx);

                Draw_Oscilloscope_Grid(10, 20, GRAY);
                Calculate_And_Display_Measurements();

                if (is_frozen) {
                    ILI9341_draw_string(270, 222, "STOP", RED);
                } else {
                    ILI9341_draw_string(270, 222, "RUN ", GREEN);
                }
            }

            delay_cycles(32000000 / 20);
        }
}

void Run_Mode_Control(void) {
    if (DL_GPIO_readPins(GPIO_button_7_PORT, GPIO_button_7_PIN_8_PIN) == 0) {
        delay_cycles(320000); 
        
        if (DL_GPIO_readPins(GPIO_button_7_PORT, GPIO_button_7_PIN_8_PIN) == 0) {
            
            if (is_single_mode == false) {

                is_single_mode = true;
                is_frozen = false; 
            } else {
                is_single_mode = false;
                is_frozen = false;
                
                ILI9341_fill(260, 222, 319, 238, BLACK);
                ILI9341_draw_string(270, 222, "RUN ", GREEN);
            }

            while(DL_GPIO_readPins(GPIO_button_7_PORT, GPIO_button_7_PIN_8_PIN) == 0);
        }
    }
}

void Soft_Auto_Handler(void)
{
    static uint8_t backup_speed_gear = 0; 

    if (DL_GPIO_readPins(GPIO_button_9_PORT, GPIO_button_9_PIN_2_PIN) == 0) {
        delay_cycles(320000); // 10ms 消抖
        
        if (DL_GPIO_readPins(GPIO_button_9_PORT, GPIO_button_9_PIN_2_PIN) == 0) {
            
            if (is_fft_mode == true) {
                is_fft_mode = false;
                ILI9341_fill(0, 0, 320, 240, BLACK);
                ILI9341_fill(140, 10, 230, 26, BLACK);
            }

            if (is_soft_auto == false) {
            
                backup_speed_gear = speed_gear;
                
                Auto_Timebase_SW(); 
                
                Capture_ADC_Waveform();
                Calculate_And_Display_Measurements(); 
                
                Apply_Soft_Auto(); 
                
                ILI9341_fill(140, 10, 230, 26, BLACK);
                ILI9341_draw_string(140, 10, "AUTO SYNC", GREEN);
            } 
            else {
          
                is_soft_auto = false; 
                
                speed_gear = backup_speed_gear;
                DL_TimerG_setLoadValue(TIMER_0_INST, TIMER_LOAD_VALS[speed_gear]);
                

                ILI9341_fill(265, 0, 319, 15, BLACK);
                ILI9341_draw_string(265, 0, GEAR_TEXT[speed_gear], GREEN);

                Capture_ADC_Waveform();
                Calculate_And_Display_Measurements();
                
                ILI9341_fill(140, 10, 230, 26, BLACK);
            }

            ILI9341_fill(10, 20, 310, 220, BLACK);

            for(int i = 0; i < OSC_WIDTH; i++) {
                wave_data_last[i] = ZERO_V_LINE_Y;
            }
            Draw_Waveform(10, 20, YELLOW, BLACK,0);
            

            while(DL_GPIO_readPins(GPIO_button_9_PORT, GPIO_button_9_PIN_2_PIN) == 0);
        }
    }
}

void Update_Trigger_DAC(void) {
    uint32_t dac_val = (uint32_t)((trigger_level_v / 3.3f) * 4095.0f);
    if (dac_val > 4095) dac_val = 4095;
    DL_DAC12_output12(DAC0, dac_val); 
}

void Trigger_Level_Control(void) 
{
    if (DL_GPIO_readPins(GPIO_button_3_PORT, GPIO_button_3_PIN_4_PIN) == 0) {
        delay_cycles(320000);
        if (DL_GPIO_readPins(GPIO_button_3_PORT, GPIO_button_3_PIN_4_PIN) == 0) {
            trigger_level_v += 0.1f; 
            if(trigger_level_v > 3.3f) trigger_level_v = 3.3f;
            Update_Trigger_DAC();
            while(DL_GPIO_readPins(GPIO_button_3_PORT, GPIO_button_3_PIN_4_PIN) == 0);
        }
    }
    if (DL_GPIO_readPins(GPIO_button_2_PORT, GPIO_button_2_PIN_3_PIN) == 0) {
        delay_cycles(320000);
        if (DL_GPIO_readPins(GPIO_button_2_PORT, GPIO_button_2_PIN_3_PIN) == 0) {
            trigger_level_v -= 0.1f; 
            if(trigger_level_v < 0.0f) trigger_level_v = 0.0f;
            Update_Trigger_DAC();
            while(DL_GPIO_readPins(GPIO_button_2_PORT, GPIO_button_2_PIN_3_PIN) == 0);
        }
    }
}

void AC_DC_Coupling_Handler(void) {
    if (DL_GPIO_readPins(GPIO_button_5_PORT, GPIO_button_5_PIN_6_PIN) == 0) {
        
        delay_cycles(320000); 
        
        if(DL_GPIO_readPins(GPIO_button_5_PORT, GPIO_button_5_PIN_6_PIN) == 0) {

            is_ac_coupled = !is_ac_coupled; 
             

            if (is_ac_coupled) {

                DL_GPIO_setPins(GPIO_AFE_PORT, GPIO_AFE_PIN_10_PIN);
                

                ILI9341_draw_string(130, 220, "AC", YELLOW);
            } else {
 
                DL_GPIO_clearPins(GPIO_AFE_PORT, GPIO_AFE_PIN_10_PIN);
                ILI9341_draw_string(130, 220, "DC", YELLOW);
                
            }

            while(DL_GPIO_readPins(GPIO_button_5_PORT, GPIO_button_5_PIN_6_PIN) == 0);
        }
    }
}

void FFT_gear(void) 
{
    if (DL_GPIO_readPins(GPIO_button_8_PORT, GPIO_button_8_PIN_9_PIN) == 0) {
        delay_cycles(320000); 
        if (DL_GPIO_readPins(GPIO_button_8_PORT, GPIO_button_8_PIN_9_PIN) == 0) {
            is_fft_mode = !is_fft_mode; 
    
            ILI9341_fill(0, 0, 320, 240, BLACK); 
            
  
            if (is_fft_mode == false) {
                for(int i=0; i<OSC_WIDTH; i++) wave_data_last[i] = ZERO_V_LINE_Y;
            }


            while(DL_GPIO_readPins(GPIO_button_8_PORT, GPIO_button_8_PIN_9_PIN) == 0); 
        }
    }
}


void Perform_Hardware(void) 
{
    if (DL_GPIO_readPins(GPIO_button_1_PORT, GPIO_button_1_PIN_1_PIN) == 0) {
        delay_cycles(320000); 
        
        if (DL_GPIO_readPins(GPIO_button_1_PORT, GPIO_button_1_PIN_1_PIN) == 0) {
            
            if (is_fft_mode == true) {
                is_fft_mode = false;
            }
            Perform_Hardware_Calibration(); 
            
            ILI9341_fill(0, 0, 320, 240, BLACK);
            
            for(int i = 0; i < OSC_WIDTH; i++) {
                wave_data_last[i] = ZERO_V_LINE_Y;
            }

            while(DL_GPIO_readPins(GPIO_button_1_PORT, GPIO_button_1_PIN_1_PIN) == 0); 
        }
    }
}

void V_gear(void)
{
    if (DL_GPIO_readPins(GPIO_button_0_PORT, GPIO_button_0_PIN_0_PIN) != 0) 
        {
            delay_cycles(320000); 
            if (DL_GPIO_readPins(GPIO_button_0_PORT, GPIO_button_0_PIN_0_PIN) != 0) 
            {
                v_gear++;
                if (v_gear > 2) v_gear = 0;

            ILI9341_fill(50, 0, 155, 15, BLACK);
            ILI9341_draw_string(50, 0, VOLT_TEXT[v_gear], GREEN);
            Update_Hardware_AFE();
            while (DL_GPIO_readPins(GPIO_button_0_PORT, GPIO_button_0_PIN_0_PIN) != 0);
            }
        }
}

void Speed_gear(void){
    if (DL_GPIO_readPins(GPIO_button_4_PORT, GPIO_button_4_PIN_5_PIN) == 0) 
        {
            delay_cycles(320000); 
            if (DL_GPIO_readPins(GPIO_button_4_PORT, GPIO_button_4_PIN_5_PIN) == 0)  
            {
                speed_gear++;
                if (speed_gear > 12) speed_gear = 0;
               DL_TimerG_setLoadValue(TIMER_0_INST, TIMER_LOAD_VALS[speed_gear]);

            ILI9341_fill(265, 0, 319, 15, BLACK);
            ILI9341_draw_string(265, 0, GEAR_TEXT[speed_gear], GREEN);

            while (DL_GPIO_readPins(GPIO_button_4_PORT, GPIO_button_4_PIN_5_PIN) == 0) ;
            }
        }
        if (DL_GPIO_readPins(GPIO_button_6_PORT, GPIO_button_6_PIN_7_PIN) == 0) 
        {
            delay_cycles(320000);
            if (DL_GPIO_readPins(GPIO_button_6_PORT, GPIO_button_6_PIN_7_PIN) == 0)
            {
                speed_gear--;
                if (speed_gear < 0) speed_gear = 11;
               DL_TimerG_setLoadValue(TIMER_0_INST, TIMER_LOAD_VALS[speed_gear]);

            ILI9341_fill(265, 0, 319, 15, BLACK);
            ILI9341_draw_string(265, 0, GEAR_TEXT[speed_gear], GREEN);

            while (DL_GPIO_readPins(GPIO_button_6_PORT, GPIO_button_6_PIN_7_PIN) == 0);
            }
        }
}

void Capture_ADC_Waveform(void)
{
    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_ADC12_disableConversions(ADC12_0_INST);
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);


    DL_DMA_clearInterruptStatus(DMA, (1 << DMA_CH0_CHAN_ID));
    DL_ADC12_clearInterruptStatus(ADC12_0_INST, 0xFFFFFFFF);


    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0x40556280);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&adc_buffer[0]);
    

    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, ADC_BUFFER_SIZE); 
    
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);


    DL_TimerG_setLoadValue(TIMER_0_INST, TIMER_LOAD_VALS[speed_gear]);
    DL_TimerG_setTimerCount(TIMER_0_INST, 0);
    DL_ADC12_setSubscriberChanID(ADC12_0_INST, 1);
    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_TimerG_startCounter(TIMER_0_INST);

    uint32_t timeout = 50000000;
    while (!(DL_DMA_getRawInterruptStatus(DMA, (1 << DMA_CH0_CHAN_ID))) && timeout > 0) {
        timeout--;
    }

    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_ADC12_disableConversions(ADC12_0_INST);
    
    DL_DMA_clearInterruptStatus(DMA, (1 << DMA_CH0_CHAN_ID));

    if (timeout == 0) {
        ILI9341_draw_string(80, 100, "DMA POLLING TIMEOUT", RED);
    }
}

void Draw_Waveform(uint16_t start_x, uint16_t start_y, uint16_t waveColor, uint16_t backColor, int trigger_offset)
{
    int i;
    uint16_t x_pos;
    uint16_t y1_last, y2_last, y1_now, y2_now;
    uint16_t wave_data_now[OSC_WIDTH];


    for (i = 0; i < OSC_WIDTH; i++)
    {
        uint32_t smooth_adc;

        int real_index = i + trigger_offset;

        if (real_index > 0 && real_index < ADC_BUFFER_SIZE - 1) {
            smooth_adc = (adc_buffer[real_index-1] + adc_buffer[real_index] + adc_buffer[real_index+1]) / 3;
        } else {
            smooth_adc = adc_buffer[real_index];
        }

        int draw_y;

        if (is_soft_auto == true) {
            float delta_from_center = (float)((int)smooth_adc - soft_center_adc);
            draw_y = ZERO_V_LINE_Y - (int)(delta_from_center * soft_v_scale);
        }
        else {
            int signed_adc = (int)smooth_adc - 2048;
            int offset = (signed_adc * 330) >> 12;
            draw_y = ZERO_V_LINE_Y - offset;
        }

        if (draw_y < 20)  draw_y = 20;
        if (draw_y > 220) draw_y = 220;

        wave_data_now[i] = (uint16_t)draw_y;
    }


    for (i = 0; i < OSC_WIDTH - 1; i++)
    {
        x_pos = start_x + i;

    
        y1_last = wave_data_last[i];
        y2_last = wave_data_last[i + 1];
        if (y1_last != ZERO_V_LINE_Y || y2_last != ZERO_V_LINE_Y) {
            ILI9341_draw_line(x_pos, y1_last, x_pos + 1, y2_last, backColor);
        }

       
        y1_now = wave_data_now[i];
        y2_now = wave_data_now[i + 1];
        ILI9341_draw_line(x_pos, y1_now, x_pos + 1, y2_now, waveColor);

        wave_data_last[i] = y1_now;
    }
    wave_data_last[OSC_WIDTH - 1] = wave_data_now[OSC_WIDTH - 1];


    float real_trg_v = trigger_level_v - 1.65f;
    if (v_gear == 0) {
        real_trg_v /= 25.0f;     
    } else if (v_gear == 1) {
        real_trg_v /= 2.5f;       
    } else {
        real_trg_v /= 0.25f;     
    }

 
    ILI9341_fill(140, 0, 230, 16, BLACK);

    char trg_buf[20];
    if (real_trg_v > -1.0f && real_trg_v < 1.0f && real_trg_v != 0.0f) {
        sprintf(trg_buf, "Trg:%+.0fmV", real_trg_v * 1000.0f); 
    } else {
        sprintf(trg_buf, "Trg:%+.2fV", real_trg_v);           
    }
    ILI9341_draw_string(140, 0, trg_buf, RED);


    int trg_y;
    int trg_adc_val = (int)((trigger_level_v / 3.3f) * 4095.0f);

    if (is_soft_auto == true) {

        float delta_from_center = (float)(trg_adc_val - soft_center_adc);
        trg_y = ZERO_V_LINE_Y - (int)(delta_from_center * soft_v_scale);
    } 
    else {
        int signed_trg_adc = trg_adc_val - 2048;
        int trg_offset = (signed_trg_adc * 330) >> 12;
        trg_y = ZERO_V_LINE_Y - trg_offset;
    }


    if(trg_y < 20) trg_y = 20;
    if(trg_y > 220) trg_y = 220;


    static int last_trg_y = -1;
    if (last_trg_y != -1 && last_trg_y != trg_y) {
        for (int x = 10; x < 310; x += 4) { 
            ILI9341_draw_line(x, last_trg_y, x + 1, last_trg_y, BLACK);
        }
    }

    for (int x = 10; x < 310; x += 4) {
        ILI9341_draw_line(x, trg_y, x + 1, trg_y, RED);
    }

    last_trg_y = trg_y;
}

void Calculate_And_Display_Measurements(void)
{
    uint16_t max_adc = 0;
    uint16_t min_adc = 4095;

    for(int i = 10; i < ADC_BUFFER_SIZE - 1; i++) {
        uint16_t smoothed_val = (adc_buffer[i-1] + adc_buffer[i] + adc_buffer[i+1]) / 3;

        if(smoothed_val > max_adc) max_adc = smoothed_val;
        if(smoothed_val < min_adc) min_adc = smoothed_val;
    }

    bool is_square_wave = false; 
    

    float amplitude = (float)max_adc - (float)min_adc;


    if (amplitude > 200.0f) {
        

        uint16_t thresh_high = (uint16_t)(max_adc - amplitude * 0.2f);
        uint16_t thresh_low  = (uint16_t)(min_adc + amplitude * 0.2f);
        
        int middle_points = 0;
        int valid_total_points = ADC_BUFFER_SIZE - 10; 


        for (int i = 10; i < ADC_BUFFER_SIZE; i++) {
            if (adc_buffer[i] < thresh_high && adc_buffer[i] > thresh_low) {
                middle_points++;
            }
        }


        if ((float)middle_points / valid_total_points < 0.25f) {
            is_square_wave = true; 
        } else {
            is_square_wave = false; 
        }
    }


    float raw_delta_v = (float)(max_adc - min_adc) * 3.3f / 4095.0f;
    v_pp = raw_delta_v;

    if (v_gear == 0) {
        v_pp /= 24.4525f;
    } else if (v_gear == 1) {
        v_pp /= 2.4295f;
    } else {
        v_pp *= 3.96432111f;
       v_pp -= vpp_base_noise;
    }
    
    if (v_pp < 0.0f) {
        v_pp = 0.0f; 
    } 
    else {
        if (is_square_wave == true) {
            v_pp = v_pp * vpp_calib_factor; 
        }
    }
    float sample_rate = 32000000.0f / (float)(TIMER_LOAD_VALS[speed_gear] + 1);
    freq = 0.0f;

    int cross_count = 0, first = -1, last = -1;
    uint16_t mid = (max_adc + min_adc) / 2;
    uint16_t hysteresis = (max_adc - min_adc) / 10;
    if (hysteresis < 20) hysteresis = 20;

    if ((max_adc - min_adc) > 150) {

        bool is_high = (adc_buffer[10] > mid);

        for(int i = 10; i < ADC_BUFFER_SIZE; i++) {
            if (!is_high && adc_buffer[i] > (mid + hysteresis)) {
                is_high = true;
                if (first == -1) first = i;
                last = i;
                cross_count++;
            }
            else if (is_high && adc_buffer[i] < (mid - hysteresis)) {
                is_high = false;
            }
        }

        if(cross_count > 1) {
            float samples_per_period = (float)(last - first) / (float)(cross_count - 1);
            freq = (sample_rate / samples_per_period) * freq_calib_factor;
        }
    }

    static float display_vpp = 0.0f;
    static float display_freq = 0.0f;

    if (v_pp == 0.0f || freq == 0.0f || display_vpp == 0.0f) {
        display_vpp = v_pp;
        display_freq = freq;
    } else {
        display_vpp = display_vpp * 0.6f + v_pp * 0.4f;
        display_freq = display_freq * 0.6f + freq * 0.4f;
    }

    char str_buf[20];

    ILI9341_fill(50, 222, 130, 238, BLACK);
    ILI9341_fill(180, 222, 310, 238, BLACK);

    if(display_freq >= 1000.0f) {
        sprintf(str_buf, "Freq:%.2fkHz", display_freq / 1000.0f);
    } else {
        sprintf(str_buf, "Freq:%.1fHz", display_freq);
    }
    ILI9341_draw_string(10, 222, str_buf, YELLOW);

    sprintf(str_buf, "Vpp:%.2fV", display_vpp);
    ILI9341_draw_string(180, 222, str_buf, YELLOW);
}

void Perform_Hardware_Calibration(void) {
    v_gear = 2;
    speed_gear = 3;
    vpp_base_noise = 0.0f; 

    uint32_t sum_high = 0, count_high = 0;
    uint32_t sum_low = 0, count_low = 0;

    for (int i = 0; i < 10; i++) {
        Capture_ADC_Waveform();

        uint16_t f_max = 0;
        uint16_t f_min = 4095;
        for (int k = 10; k < ADC_BUFFER_SIZE; k++) {
            if (adc_buffer[k] > f_max) f_max = adc_buffer[k];
            if (adc_buffer[k] < f_min) f_min = adc_buffer[k];
        }

        if ((f_max - f_min) < 200) {
            delay_cycles(1600000);
            continue; 
        }

 
        uint16_t threshold_high = f_max - (f_max - f_min) / 5; 
        uint16_t threshold_low  = f_min + (f_max - f_min) / 5; 


        for (int k = 10; k < ADC_BUFFER_SIZE; k++) {
            if (adc_buffer[k] >= threshold_high) {
                sum_high += adc_buffer[k];
                count_high++;
            } else if (adc_buffer[k] <= threshold_low) {
                sum_low += adc_buffer[k];
                count_low++;
            }
        }
        delay_cycles(1600000);
    }

    ILI9341_fill(0, 0, 320, 240, BLACK);
    
 
    if (count_high > 0 && count_low > 0) {
 
        float avg_high_adc = (float)sum_high / count_high;
        float avg_low_adc  = (float)sum_low  / count_low;


        float pin_high_v = avg_high_adc * 3.3f / 4095.0f;
        float pin_low_v  = avg_low_adc  * 3.3f / 4095.0f;

        float real_high_v = pin_high_v;
        float real_low_v  = pin_low_v;
        
        if (v_gear == 0) {
            real_high_v /= 25.0f; real_low_v /= 25.0f;
        } else if (v_gear == 1) {
            real_high_v /= 2.5f;  real_low_v /= 2.5f;
        } else {
            real_high_v /= 0.25f; real_low_v /= 0.25f;
        }


        float err_high = real_high_v - 3.3f-6.6f;
        float err_low  = real_low_v - 0.0f-6.6f;

        vpp_base_noise = (err_high + err_low) / 2.0f;

    ILI9341_fill(0, 0, 320, 240, BLUE);
    ILI9341_draw_string(60, 100, "CALIBRATING...", WHITE);

    v_gear = 2;      
    speed_gear = 3;  
    vpp_calib_factor = 1.0f;
    freq_calib_factor = 1.0f;

    float sum_vpp = 0, sum_freq = 0;
    int valid_samples = 0;
    for (int i = 0; i < 10; i++) {
        Capture_ADC_Waveform();
        Calculate_And_Display_Measurements(); 
        
        if (v_pp > 0.1f) { 
            sum_vpp += v_pp;
            sum_freq += freq;
            valid_samples++;
        }
        delay_cycles(1600000); 
    }

    ILI9341_fill(0, 0, 320, 240, BLACK);
    if (valid_samples > 5) {
        vpp_calib_factor = 3.30f / (sum_vpp / valid_samples);
        float avg_f = sum_freq / valid_samples;
        if (avg_f > 10.0f) freq_calib_factor = 10000.0f / avg_f;
        else freq_calib_factor = 1.0f;

        char buf[40];
        sprintf(buf, "V-Factor: %.4f", vpp_calib_factor);
        ILI9341_draw_string(60, 110, buf, GREEN);
        sprintf(buf, "F-Factor: %.4f", freq_calib_factor);
        ILI9341_draw_string(60, 140, buf, GREEN);
    } else {
        ILI9341_draw_string(60, 150, "ERROR: NO SIGNAL", RED);
    }

    delay_cycles(64000000); 
}
}
void fft_calculation(float *real, float *imag, int n) {
    int i, j, k;
    float temp_real, temp_imag;
    j = 0;
    for (i = 0; i < n - 1; i++) {
        if (i < j) {
            temp_real = real[i]; real[i] = real[j]; real[j] = temp_real;
            temp_imag = imag[i]; imag[i] = imag[j]; imag[j] = temp_imag;
        }
        k = n / 2;
        while (k <= j) { j -= k; k >>= 1; }
        j += k;
    }
    int step, half_step;
    float angle, w_real, w_imag, t_real, t_imag;
    for (step = 2; step <= n; step <<= 1) {
        half_step = step / 2;
        for (i = 0; i < half_step; i++) {
            angle = -2.0f * PI * i / step;
            w_real = cosf(angle);
            w_imag = sinf(angle);
            for (j = i; j < n; j += step) {
                t_real = w_real * real[j + half_step] - w_imag * imag[j + half_step];
                t_imag = w_real * imag[j + half_step] + w_imag * real[j + half_step];
                
                real[j + half_step] = real[j] - t_real;
                imag[j + half_step] = imag[j] - t_imag;
                
                real[j] += t_real;
                imag[j] += t_imag;
            }
        }
    }
}
void Perform_FFT_Analysis(void)
{
    for (int i = 0; i < FFT_N; i++) {
        float window = 0.5f * (1.0f - cosf(2.0f * PI * i / (FFT_N - 1)));
        fft_input_real[i] = (float)((int)adc_buffer[i] - 2048) * window;
        fft_input_imag[i] = 0;
    }

    fft_calculation(fft_input_real, fft_input_imag, FFT_N);

    for (int i = 0; i < FFT_N / 2; i++) {
        fft_output_mag[i] = sqrtf(fft_input_real[i]*fft_input_real[i] + 
                                  fft_input_imag[i]*fft_input_imag[i]);
    }
}
void Draw_FFT_Full_Screen(void) {
    ILI9341_fill(0, 0, 320, 171, BLACK); 
    
    for (int i = 1; i < FFT_N / 2; i++) {
        int x = (i * 320) / (FFT_N / 2);
        int height = (int)(fft_output_mag[i] / 20.0f); 
        if (height > 160) height = 160; 
        ILI9341_draw_line(x, 170, x, 170 - height, GREEN);
    }
    ILI9341_draw_line(0, 172, 320, 172, GRAY); 

    int peak_idx = 1;
    float max_mag = 0;

    for (int i = 1; i < FFT_N / 3; i++) {
        if (fft_output_mag[i] > max_mag) {
            max_mag = fft_output_mag[i];
            peak_idx = i;
        }
    }

    float sample_rate = 32000000.0f / (float)(TIMER_LOAD_VALS[speed_gear] + 1);
    float freq_res = sample_rate / 256.0f; 

    float freq_1st = peak_idx * freq_res;
    float freq_2nd = peak_idx * 2 * freq_res;
    float freq_3rd = peak_idx * 3 * freq_res;
    float freq_4th = peak_idx * 4 * freq_res;
    float freq_5th = peak_idx * 5 * freq_res;

    float mag_1st = max_mag;
    float mag_2nd = 0, mag_3rd = 0, mag_4th = 0, mag_5th = 0;

    if (peak_idx * 2 < 127) {
        int idx = peak_idx * 2; mag_2nd = fft_output_mag[idx];
        if (fft_output_mag[idx-1] > mag_2nd) mag_2nd = fft_output_mag[idx-1];
        if (fft_output_mag[idx+1] > mag_2nd) mag_2nd = fft_output_mag[idx+1];
    }
    if (peak_idx * 3 < 127) {
        int idx = peak_idx * 3; mag_3rd = fft_output_mag[idx];
        if (fft_output_mag[idx-1] > mag_3rd) mag_3rd = fft_output_mag[idx-1];
        if (fft_output_mag[idx+1] > mag_3rd) mag_3rd = fft_output_mag[idx+1];
    }
    if (peak_idx * 4 < 127) {
        int idx = peak_idx * 4; mag_4th = fft_output_mag[idx];
        if (fft_output_mag[idx-1] > mag_4th) mag_4th = fft_output_mag[idx-1];
        if (fft_output_mag[idx+1] > mag_4th) mag_4th = fft_output_mag[idx+1];
    }
    if (peak_idx * 5 < 127) {
        int idx = peak_idx * 5; mag_5th = fft_output_mag[idx];
        if (fft_output_mag[idx-1] > mag_5th) mag_5th = fft_output_mag[idx-1];
        if (fft_output_mag[idx+1] > mag_5th) mag_5th = fft_output_mag[idx+1];
    }
    static float d_mag1 = 0, d_mag2 = 0, d_mag3 = 0, d_mag4 = 0, d_mag5 = 0;

    if (d_mag1 == 0 || mag_1st == 0) {
        d_mag1 = mag_1st; d_mag2 = mag_2nd; d_mag3 = mag_3rd; d_mag4 = mag_4th; d_mag5 = mag_5th;
    } else {
        d_mag1 = d_mag1 * 0.8f + mag_1st * 0.2f;
        d_mag2 = d_mag2 * 0.8f + mag_2nd * 0.2f;
        d_mag3 = d_mag3 * 0.8f + mag_3rd * 0.2f;
        d_mag4 = d_mag4 * 0.8f + mag_4th * 0.2f;
        d_mag5 = d_mag5 * 0.8f + mag_5th * 0.2f;
    }

    static int ui_refresh_cnt = 0;
    ui_refresh_cnt++;
    
    if (ui_refresh_cnt >= 3) {
        ui_refresh_cnt = 0;
        ILI9341_fill(0, 173, 320, 240, BLACK); 
        
        char buf[40];

        if(freq_1st>1000) sprintf(buf, "1st:%.1fk (M:%d)", freq_1st/1000, (int)d_mag1);
        else sprintf(buf, "1st:%.0f (M:%d)", freq_1st, (int)d_mag1);
        ILI9341_draw_string(5, 180, buf, YELLOW);

        if(freq_3rd>1000) sprintf(buf, "3rd:%.1fk (M:%d)", freq_3rd/1000, (int)d_mag3);
        else sprintf(buf, "3rd:%.0f (M:%d)", freq_3rd, (int)d_mag3);
        ILI9341_draw_string(5, 200, buf, CYAN);

        if(freq_5th>1000) sprintf(buf, "5th:%.1fk (M:%d)", freq_5th/1000, (int)d_mag5);
        else sprintf(buf, "5th:%.0f (M:%d)", freq_5th, (int)d_mag5);
        ILI9341_draw_string(5, 220, buf, RED); 

        if(freq_2nd>1000) sprintf(buf, "2nd:%.1fk (M:%d)", freq_2nd/1000, (int)d_mag2);
        else sprintf(buf, "2nd:%.0f (M:%d)", freq_2nd, (int)d_mag2);
        ILI9341_draw_string(165, 180, buf, GREEN);

        if(freq_4th>1000) sprintf(buf, "4th:%.1fk (M:%d)", freq_4th/1000, (int)d_mag4);
        else sprintf(buf, "4th:%.0f (M:%d)", freq_4th, (int)d_mag4);
        ILI9341_draw_string(165, 200, buf, WHITE);
    }
}

void Update_Hardware_AFE(void)
{
    DL_GPIO_clearPins(GPIOA, GPIO_GRP_PIN_SHUAIJIAN_PIN | GPIO_GRP_PIN_S2A1_PIN);

    DL_GPIO_clearPins(GPIOA, GPIO_GRP_PIN_S2A0_PIN | GPIO_GRP_PIN_S2A2_PIN);

    if (v_gear == 0) {
    
        DL_GPIO_setPins(GPIOA, GPIO_GRP_PIN_SHUAIJIAN_PIN );
        DL_GPIO_setPins(GPIOA, GPIO_GRP_PIN_S2A1_PIN );
        DL_GPIO_setPins(GPIOA, GPIO_GRP_PIN_S2A2_PIN);
    } 
    else if (v_gear == 1) {
        DL_GPIO_setPins(GPIOA, GPIO_GRP_PIN_SHUAIJIAN_PIN);
        
    } 
    else if (v_gear == 2) {
       
    }
}

void Apply_Soft_Auto(void) 
{
    uint16_t max_val = 0, min_val = 4095;
    

    for(int i = 0; i < OSC_WIDTH; i++) {
        if(adc_buffer[i] > max_val) max_val = adc_buffer[i];
        if(adc_buffer[i] < min_val) min_val = adc_buffer[i];
    }

    int delta_adc = max_val - min_val;
    if (delta_adc < 10) delta_adc = 10; 

    soft_center_adc = (max_val + min_val) / 2;

    float target_pixel_height = (float)(OSC_V_DIV * OSC_V_RES) * 0.9f; 
    soft_v_scale = target_pixel_height / (float)delta_adc;


    if (soft_v_scale > 20.0f) soft_v_scale = 20.0f; 


    is_soft_auto = true; 
}

void Auto_Timebase_SW(void) 
{
    if (freq < 1.0f) return; 
    
  
    float target_time_per_div = (2.5f * (1.0f / freq)) / (float)OSC_H_DIV;
    
    speed_gear = 14; 
    
    for (int i = 0; i <= 14; i++) {

        if (TIME_DIV_SEC[i] >= target_time_per_div) {
            speed_gear = i;
            break; 
        }
    }
    
    DL_TimerG_setLoadValue(TIMER_0_INST, TIMER_LOAD_VALS[speed_gear]);
    
  
    ILI9341_fill(265, 0, 319, 15, BLACK);
    ILI9341_draw_string(265, 0, GEAR_TEXT[speed_gear], GREEN);
}

int Find_Rising_Edge_Trigger(void) {
    
    int trg_adc = (int)((trigger_level_v / 3.3f) * 4095.0f);

    int noise_margin = 30; 
    int low_threshold = trg_adc - noise_margin;
    int high_threshold = trg_adc + noise_margin;

    int search_limit = ADC_BUFFER_SIZE - OSC_WIDTH; 
    if (search_limit <= 0) search_limit = 1; 

    for (int i = 10; i < search_limit; i++) {
        

        int prev_val = (adc_buffer[i-3] + adc_buffer[i-2] + adc_buffer[i-1]) / 3;
        int curr_val = (adc_buffer[i-1] + adc_buffer[i] + adc_buffer[i+1]) / 3;
        
 
        if (prev_val <= low_threshold && curr_val >= high_threshold) {
            return i; 
        }
    }


    return 0; 
}
