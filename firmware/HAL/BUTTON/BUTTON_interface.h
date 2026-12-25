/******************************************************************************
 * File        : BUTTON_interface.h
 * Layer       : HAL
 * Description : Debounced push-buttons (Eta32 SW1..SW4).
 *****************************************************************************/
#ifndef BUTTON_INTERFACE_H_
#define BUTTON_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

#define BUTTON_NONE 0xFFu
#define BUTTON_SW1  0u /* Home */
#define BUTTON_SW2  1u /* Back / End call */
#define BUTTON_SW3  2u /* Volume - */
#define BUTTON_SW4  3u /* Volume + */

void BUTTON_voidInit(void);
/* Call every ~10 ms. Returns the button that was just pressed, or BUTTON_NONE */
u8 BUTTON_u8GetPressed(void);

#endif /* BUTTON_INTERFACE_H_ */
