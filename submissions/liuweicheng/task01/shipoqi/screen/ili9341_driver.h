#ifndef __LCD_H
#define __LCD_H		

#include <stdint.h>
#include <stdbool.h>
#include "ti_msp_dl_config.h"
#include <stdio.h>
#include <string.h>
#include <math.h>


//CS - GND,LED VCC 3.3
#define LCD_X_SIZE	        240
#define LCD_Y_SIZE	        320

#define USE_HORIZONTAL  		1	//定义是否使用横屏 		0,不使用.1,使用.


#ifdef USE_HORIZONTAL//如果定义了横屏 
#define X_MAX_PIXEL	        LCD_Y_SIZE
#define Y_MAX_PIXEL	        LCD_X_SIZE
#else
#define X_MAX_PIXEL	        LCD_X_SIZE
#define Y_MAX_PIXEL	        LCD_Y_SIZE
#endif




#define ILI9341_RS_H   DL_GPIO_setPins(GPIO_LCD_PORT, GPIO_LCD_DCRS_PIN)
#define ILI9341_RS_L   DL_GPIO_clearPins(GPIO_LCD_PORT, GPIO_LCD_DCRS_PIN)

// 复位引脚 (你的命名是 RST)
#define ILI9341_RST_H  DL_GPIO_setPins(GPIO_LCD_PORT, GPIO_LCD_RST_PIN)
#define ILI9341_RST_L  DL_GPIO_clearPins(GPIO_LCD_PORT, GPIO_LCD_RST_PIN)

// 背光引脚 (你的命名是 LED)
#define ILI9341_LED_H  DL_GPIO_setPins(GPIO_LCD_PORT, GPIO_LCD_LED_PIN)
#define ILI9341_LED_L  DL_GPIO_clearPins(GPIO_LCD_PORT, GPIO_LCD_LED_PIN)

// 片选引脚 (假设你按照上面的建议，在 GPIO_LCD 组中新增了 CS 引脚)
#define ILI9341_CS_H   DL_GPIO_setPins(GPIO_LCD_PORT, GPIO_LCD_CS_PIN)
#define ILI9341_CS_L   DL_GPIO_clearPins(GPIO_LCD_PORT, GPIO_LCD_CS_PIN)

// 注意：SPI 的 MOSI (PICO) 和 SCLK 引脚由底层硬件接管，不需要在这里定义拉高拉低宏

#define OSC_H_DIV      10    // 水平格子数
#define OSC_V_DIV      8     // 垂直格子数
#define OSC_H_RES      30    // 水平分辨率改为 30 像素/div (10*30 = 300宽)
#define OSC_V_RES      25    // 垂直分辨率改为 25 像素/div (8*25 = 200高)

#define OSC_WIDTH      (OSC_H_DIV * OSC_H_RES) // 总宽度 300 (屏幕总宽320)
#define OSC_HEIGHT     (OSC_V_DIV * OSC_V_RES) // 总高度 200 (屏幕总高240)

#define uint_8   unsigned char
#define uint_16  unsigned short
#define uint_32  unsigned int
#define int_8    signed char
#define int_16   signed short
#define int_32   signed int
	

extern  uint_16 BACK_COLOR, POINT_COLOR;   //背景色，画笔色

void ILI9341_init(uint16_t Color);
void ILI9341_clear(uint_16 Color);
void ILI9341_address_set(unsigned int x1,unsigned int y1,unsigned int x2,unsigned int y2);
void ILI9341_wr_data8(char da);
void ILI9341_wr_data(int da);
void ILI9341_wr_reg(char da);
void ILI9341_draw_point(uint16_t x,uint16_t y,uint16_t COLOR);//画点
void ILI9341_draw_point_big(uint_16 x,uint_16 y,uint16_t COLOR);//画一个大点
void ILI9341_draw_circle(uint16_t x0,uint16_t y0,uint8_t r,uint16_t COLOR);//画圈
void ILI9341_draw_line(uint_16 x1, uint_16 y1, uint_16 x2, uint_16 y2,uint16_t COLOR);//画线
void ILI9341_draw_rectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,uint16_t COLOR);	//画矩形	   
void ILI9341_fill(uint_16 xsta,uint_16 ysta,uint_16 xend,uint_16 yend,uint_16 color);//填充
void ILI9341_draw_char(uint16_t x,uint16_t y,char num,uint8_t mode,uint16_t COLOR);//显示一个字符
void ILI9341_draw_num(uint16_t x,uint16_t y,uint32_t num,uint8_t len,uint16_t COLOR);//只能显示16位数据 //从后往前显示 
void ILI9341_draw2_Num(uint_16 x,uint_16 y,uint_16 num,uint_8 len,uint16_t COLOR);// UINT 8   UNSIGNED CHAR
void ILI9341_draw_string(uint_16 x,uint_16 y,const char *p,uint16_t COLOR);		 //显示一个字符串,16字体
 
void ILI9341_draw_hanzi(unsigned int x,unsigned int y,unsigned char *displayStr,unsigned char index,uint16_t COLOR);
void ILI9341_draw_hanzi_string(uint16_t x,uint16_t y,unsigned char *displayStr,uint16_t sizeOfStr,uint16_t COLOR);
void ili9341_cursor_pos(char address);      //没啥用吧                                           

uint32_t mypow(uint8_t m,uint8_t n);
///以下几个函数是自己写的
void ili9341_draw_32num(uint_16 x,uint_16 y,uint32_t num,uint_8 len,uint16_t COLOR);//显示32位数据 不彳亍
void ILI9341_draw_real(uint16_t x,uint16_t y,double f_num,uint16_t bp_len,uint16_t ap_len,uint16_t COLOR);   //ap bp是描述小数点前后保留几位用的
float ili9341_Sc_Pr(uint16_t x,uint16_t y,uint8_t dis,uint16_t COLOR);
void ili9341_display_some(uint16_t SR,uint16_t ER);///局部区域显示
void ili9341_display_all(void);///退出局部区域显示
void ili9341_VSCRDEF(uint16_t TFA,uint16_t VSA,uint16_t BFA,uint16_t VSP);///垂直滚动
char* get_num2str(double input,char *output,int set); //代替sprintf 
/****************************Wunyje's part********************************/
void ILI9341_clear_w1(uint16_t Color);
void ILI9341_int_display(unsigned int x,unsigned int y,int a,uint16_t color);
void ILI9341_float_3_display(unsigned int x,unsigned int y,float a,uint16_t color);//保留几位小数
void ILI9341_float_5_display(unsigned int x,unsigned int y,float a,uint16_t color);
void ILI9341_float_7_display(unsigned int x,unsigned int y,float a,uint16_t color);
void ILI9341_float_4_display(unsigned int x,unsigned int y,float a,uint16_t color);

/*************************************************************************/

//画笔颜色

#define RGB888_To_RGB565(R,G,B)  (uint16_t)((R & 0x1f)<<11|(G & 0x3f)<<5|(B & 0x1f))  //自选RGB888转RGB565

#define WHITE         	 0xFFFF
#define BLACK         	 0x0000	  
#define BLUE         	 0x001F  
#define BRED             0XF81F//粉紫
#define GRED 			 0XFFE0 //黄色
#define GBLUE			 0X07FF //浅浅蓝
#define RED           	 0xF800
//#define MAGENTA       	 0xF81F
#define GREEN         	 0x07E0
#define CYAN          	 0x7FFF//浅浅浅蓝
#define YELLOW        	 0xFFE0
#define BROWN 			 0XBC40 //棕色
#define BRRED 			 0XFC07 //棕红色
#define GRAY  			 0X8430 //灰色
#define ORANGE           0XFD20 //橙色
#define PURPLE           0X8010 
//GUI颜色

#define DARKBLUE      	 0X01CF	//深蓝色
#define LIGHTBLUE      	 0X7D7C	//深浅浅蓝
#define GRAYBLUE       	 0X5458 //浅蓝
//以上三色为PANEL的颜色 
 
#define LIGHTGREEN     	 0X841F //浅紫
#define LGRAY 			 0XC618 //近白(PANNEL),窗体背景色

#define cE        0XA651 //青色
#define LBBLUE           0X2B12 //半浅蓝(选择条目的反色)


					  		 
#endif  
	 
	 



