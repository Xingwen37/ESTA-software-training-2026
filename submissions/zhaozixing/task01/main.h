#ifndef _MAIN_H_
#define _MAIN_H_

#include "Drivers/ili9341/ili9341_driver.h"

#include "ti_msp_dl_config.h"
#include "Drivers/DSO_MENU/DSO_MENU.h"
#include "Drivers/adg409/adg409.h"
#include "Drivers/DSO_KEY/DSO_KEY.h"
#include "Drivers/DSO_CAL/DSO_CAL.h"
#include "Drivers/DSO_ADC/DSO_ADC.h"
#include "Drivers/DSO_DISP/DSO_DISP.h"
#include "Drivers/DSO_DAC/DSO_DAC.h"

extern float cal_v_gain;
extern float cal_f_gain;
extern float cal_v_offset;
#endif  /* #ifndef _MAIN_H_ */
