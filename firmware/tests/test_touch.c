/******************************************************************************
 * Driver test 2 - resistive touch          build: make test_touch
 * Shows raw X / Y (0..1023) while pressed and draws a dot at the mapped point
 * (default calibration). Use it to confirm the touch pins: raw X must change
 * when moving left-right, raw Y when moving up-down. If both stay at 0 or the
 * screen corrupts, the X+/X-/Y+/Y- pins in TOUCH_config.h are wrong.
 *****************************************************************************/
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../MCAL/DIO/DIO.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../utilities/MCU.h"
#include "../MCAL/ADC/ADC_int.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/TOUCH/TOUCH_interface.h"

static void PrintU16(s16 x, s16 y, u16 v)
{
	char b[6];
	for (s8 i = 3; i >= 0; i--)
	{
		b[i] = (char)('0' + v % 10u);
		v /= 10u;
	}
	b[4] = '\0';
	GFX_voidDrawString(x, y, b, 0xFFFF, 0x0000, 2);
}

int main(void)
{
	u16 rx, ry;
	TOUCH_Point_t p;
	DIO_voidDisableJTAG();
	SYSTICK_voidInit();
	ADC_u8Init();
	sei();
	TFT_voidInit();
	TOUCH_voidInit();
	GFX_voidFillScreen(0x0000);
	GFX_voidDrawString_P(10, 6, PSTR("Touch test"), 0x07FF, 0x0000, 2);
	GFX_voidDrawString_P(10, 30, PSTR("X:"), 0xFFFF, 0x0000, 2);
	GFX_voidDrawString_P(120, 30, PSTR("Y:"), 0xFFFF, 0x0000, 2);
	for (;;)
	{
		if (TOUCH_u8ReadRaw(&rx, &ry))
		{
			PrintU16(36, 30, rx);
			PrintU16(146, 30, ry);
			if (TOUCH_u8Read(&p) && (p.y > 50))
			{
				GFX_voidFillRect((s16)(p.x - 1), (s16)(p.y - 1), 3, 3, 0xFFE0);
			}
		}
		SYSTICK_voidDelayMs(20);
	}
}
