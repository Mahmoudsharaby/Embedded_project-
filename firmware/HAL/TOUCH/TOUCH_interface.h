/******************************************************************************
 * File        : TOUCH_interface.h
 * Layer       : HAL
 * Description : Resistive touch driver: raw reading, calibration, tap events.
 *****************************************************************************/
#ifndef TOUCH_INTERFACE_H_
#define TOUCH_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

typedef struct
{
	s16 x;
	s16 y;
} TOUCH_Point_t;

typedef struct
{
	u16 rawX0, rawX1; /* raw value at screen x = 0 and x = 239 */
	u16 rawY0, rawY1; /* raw value at screen y = 0 and y = 319 */
	u8 swapXY;        /* 1 if the panel axes are swapped */
} TOUCH_Calib_t;

#define TOUCH_EVT_NONE 0u
#define TOUCH_EVT_DOWN 1u /* new press (debounced), point valid */
#define TOUCH_EVT_UP   2u /* finger lifted */

void TOUCH_voidInit(void);
void TOUCH_voidSetCalibration(const TOUCH_Calib_t *Copy_pstCal);
void TOUCH_voidGetDefaultCalibration(TOUCH_Calib_t *Copy_pstCal);

/* Raw reading: returns TRUE if pressed. Values 0..1023 */
u8 TOUCH_u8ReadRaw(u16 *Copy_pu16X, u16 *Copy_pu16Y);
/* Calibrated reading in screen pixels: TRUE if pressed */
u8 TOUCH_u8Read(TOUCH_Point_t *Copy_pstPt);
/* Call every ~20 ms. Returns TOUCH_EVT_*; point filled on DOWN */
u8 TOUCH_u8GetEvent(TOUCH_Point_t *Copy_pstPt);
/* TRUE while the finger is down (after a DOWN event) */
u8 TOUCH_u8IsHeld(void);

#endif /* TOUCH_INTERFACE_H_ */
