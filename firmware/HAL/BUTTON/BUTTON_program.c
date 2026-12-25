/******************************************************************************
 * File        : BUTTON_program.c
 * Layer       : HAL
 * Description : Debounced push-button driver.
 *****************************************************************************/
#include "../../utilities/STD_TYPES.h"
#include "../../MCAL/DIO/DIO.h"
#include "../SYSTICK/SYSTICK_interface.h"
#include "BUTTON_interface.h"
#include "BUTTON_config.h"

#if BUTTON_ENABLED
static const u8 BUTTON_au8Port[BUTTON_COUNT] = BUTTON_PORTS;
static const u8 BUTTON_au8Pin[BUTTON_COUNT] = BUTTON_PINS;
static u8 BUTTON_au8Stable[BUTTON_COUNT];
static u32 BUTTON_au32Change[BUTTON_COUNT];
#endif

void BUTTON_voidInit(void)
{
#if BUTTON_ENABLED
	for (u8 i = 0; i < BUTTON_COUNT; i++)
	{
		DIO_u8SetPinDirection(BUTTON_au8Port[i], BUTTON_au8Pin[i], INPUT);
		BUTTON_au8Stable[i] = HIGH;
		BUTTON_au32Change[i] = 0;
	}
#endif
}

u8 BUTTON_u8GetPressed(void)
{
#if BUTTON_ENABLED
	u8 v = HIGH;
	for (u8 i = 0; i < BUTTON_COUNT; i++)
	{
		/* a failed read leaves v HIGH = not pressed */
		v = HIGH;
		DIO_u8GetPinValue(BUTTON_au8Port[i], BUTTON_au8Pin[i], &v);
		if (v != BUTTON_au8Stable[i])
		{
			if (BUTTON_au32Change[i] == 0u)
			{
				BUTTON_au32Change[i] = SYSTICK_u32Millis();
			}
			else if (SYSTICK_u8Elapsed(BUTTON_au32Change[i], BUTTON_DEBOUNCE_MS))
			{
				BUTTON_au8Stable[i] = v;
				BUTTON_au32Change[i] = 0;
				if (v == LOW)
				{
					return i;
				}
			}
		}
		else
		{
			BUTTON_au32Change[i] = 0;
		}
	}
#endif
	return BUTTON_NONE;
}
