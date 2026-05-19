/*
 * menu.c
 *
 *  Created on: Nov 12, 2025
 *      Author: 32155
 */


#include "adg409.h"

void selectChannelA(uint8_t channel){
    switch (channel) {
    case 1:

        DL_GPIO_clearPins(ADG409_PORT,ADG409_A02_PIN);
        DL_GPIO_clearPins(ADG409_PORT,ADG409_A12_PIN);
        break;
    
    case 2:
        
        DL_GPIO_setPins(ADG409_PORT, ADG409_A02_PIN);
        DL_GPIO_clearPins(ADG409_PORT, ADG409_A12_PIN);
        break;

    case 3:
        DL_GPIO_setPins(ADG409_PORT, ADG409_A02_PIN);
        DL_GPIO_setPins(ADG409_PORT, ADG409_A12_PIN);
        
        break;

    case 4:
        DL_GPIO_clearPins(ADG409_PORT, ADG409_A02_PIN);
        DL_GPIO_setPins(ADG409_PORT, ADG409_A12_PIN);
       
        break;

    default:
        break;

}
}

void selectChannelB(uint8_t channel)
{
    switch (channel) {
    case 2:
    
        DL_GPIO_clearPins(ADG409_PORT, ADG409_A01_PIN);
        DL_GPIO_clearPins(ADG409_PORT, ADG409_A11_PIN);
        break;

    case 1:
        
        DL_GPIO_setPins(ADG409_PORT, ADG409_A01_PIN);
        DL_GPIO_clearPins(ADG409_PORT, ADG409_A11_PIN);
        break;

    case 3:
        
        DL_GPIO_clearPins(ADG409_PORT, ADG409_A01_PIN);
        DL_GPIO_setPins(ADG409_PORT, ADG409_A11_PIN);
        break;

    case 4:
       
        DL_GPIO_setPins(ADG409_PORT, ADG409_A01_PIN);
        DL_GPIO_setPins(ADG409_PORT, ADG409_A11_PIN);
        break;

    default:
        break;
    }
}

void Switch_Hardware_Gain(DSO_Vertical_Gear_e gear)
{
    switch (gear) {
        case V_GEAR_1X:
            selectChannelA(1);
            break;
            
        case V_GEAR_10X:
            selectChannelA(2);
            break;
            
        case V_GEAR_100X:
            selectChannelA(3);
            break;
            
        default:
            selectChannelA(1);
            break;
    }
}