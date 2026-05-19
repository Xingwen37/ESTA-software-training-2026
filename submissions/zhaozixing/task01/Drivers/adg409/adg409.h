/*
 * menu.h
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */
#ifndef _ADG409_H_
#define _ADG409_H_
#include "ti_msp_dl_config.h"
#include "Drivers/DSO_MENU/DSO_MENU.h"

void selectChannelA(uint8_t channel);
void selectChannelB(uint8_t channel);
void Switch_Hardware_Gain(DSO_Vertical_Gear_e gear);
#endif