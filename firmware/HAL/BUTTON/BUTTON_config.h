/******************************************************************************
 * File        : BUTTON_config.h
 * Layer       : HAL
 * Description : Physical keys = Eta32 keypad in DIRECT mode (MODE jumper on
 *               "DIRECT"): SW1..SW4 read on the column lines, which already
 *               have 10k pull-ups on the kit. Pressed = LOW.
 *****************************************************************************/
#ifndef BUTTON_CONFIG_H_
#define BUTTON_CONFIG_H_

#include "../../MCAL/DIO/DIO.h"

#define BUTTON_ENABLED 1

#define BUTTON_COUNT 4u
#define BUTTON_PORTS                                                                                                   \
	{                                                                                                                  \
		PORTD_ID, PORTD_ID, PORTD_ID, PORTD_ID                                                                         \
	}
#define BUTTON_PINS                                                                                                    \
	{                                                                                                                  \
		PIN7_ID, PIN6_ID, PIN5_ID, PIN3_ID                                                                             \
	}

#define BUTTON_DEBOUNCE_MS 30u

#endif /* BUTTON_CONFIG_H_ */
