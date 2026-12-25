/******************************************************************************
 * File        : TOUCH_config.h
 * Layer       : HAL
 * Description : 4-wire resistive touch of the MAR2808 (no controller IC).
 *               The panel shares pins with the LCD:
 *                  X+ = LCD_D0 (PC0)     X- = LCD_RS (PA2, ADC2)
 *                  Y+ = LCD_CS (PA1, ADC1)  Y- = LCD_D1 (PC1)
 *               VERIFY with a multimeter (power off): ~300-700 ohm between
 *               X+/X- and between Y+/Y-. If your board differs, change here.
 *****************************************************************************/
#ifndef TOUCH_CONFIG_H_
#define TOUCH_CONFIG_H_

#include "../../MCAL/DIO/DIO.h"
#include "../../MCAL/ADC/ADC_int.h"

#define TOUCH_XP_PORT PORTC_ID
#define TOUCH_XP_PIN  PIN0_ID

#define TOUCH_YM_PORT PORTC_ID
#define TOUCH_YM_PIN  PIN1_ID

#define TOUCH_XM_PORT PORTA_ID /* must be an ADC pin */
#define TOUCH_XM_PIN  PIN2_ID
#define TOUCH_XM_ADC  ADC_CH2

#define TOUCH_YP_PORT PORTA_ID /* must be an ADC pin */
#define TOUCH_YP_PIN  PIN1_ID
#define TOUCH_YP_ADC  ADC_CH1

/* Pressure threshold (higher = needs a firmer press) */
#define TOUCH_Z_MIN 150u
/* Max spread between samples of one reading (noise rejection) */
#define TOUCH_MAX_SPREAD 40u
/* Debounce: consecutive 20 ms samples needed for press / release */
#define TOUCH_PRESS_COUNT   2u
#define TOUCH_RELEASE_COUNT 3u

/* Default calibration (raw ADC at screen edges) used until the user runs
 * Settings -> Calibrate touch. */
#define TOUCH_DEF_XMIN 120u
#define TOUCH_DEF_XMAX 910u
#define TOUCH_DEF_YMIN 100u
#define TOUCH_DEF_YMAX 920u

#endif /* TOUCH_CONFIG_H_ */
