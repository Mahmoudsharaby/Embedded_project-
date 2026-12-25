/******************************************************************************
 * File        : power.c
 * Layer       : APP
 * Description : See power.h. Current (approx., 5 V side):
 *                 awake, screen on ........ MCU ~10 mA + LCD/backlight ~80 mA
 *                 screen off (prototype) .. MCU ~0.03 mA + LCD driver asleep
 *                                           (backlight wired on the shield)
 *                 screen off (PCB) ........ LCD supply cut -> ~0 mA
 *               Modem (battery side): ~10 mA idle, ~1 mA with DTR sleep.
 *****************************************************************************/
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../MCAL/DIO/DIO.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../MCAL/EXTI/EXTI_INT.h"
#include "../MCAL/SLEEP/SLEEP_interface.h"
#include "../MCAL/WDT/WDT_interface.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/TFT_config.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "ui.h"
#include "power.h"

#define WAKE_BTN_PORT PORTD_ID
#define WAKE_BTN_PIN  PIN3_ID /* SW4, INT1 */

static u32 POWER_u32Last;

void POWER_voidActivity(void)
{
	POWER_u32Last = SYSTICK_u32Millis();
}

static void POWER_voidBtnWake(void)
{
	EXTI_voidDisable(EXTI_INT1); /* level interrupt: stop it repeating */
}

static void POWER_voidScreenOff(void)
{
	u8 v;

	GFX_voidFillScreen(0x0000); /* black: the backlight stays on, so no page is left lit */
	TFT_voidSleep();
	GSM_voidSleepPrepare();                             /* RING (INT0, low level) wakes */
	EXTI_voidSetCallBack(EXTI_INT1, POWER_voidBtnWake); /* SW4 (INT1, low level) wakes */
	EXTI_voidInit(EXTI_INT1, EXTI_LOW_LEVEL);
	EXTI_voidEnable(EXTI_INT1);

	/* the watchdog keeps running in power-down and would reset the phone */
	WDT_voidDisable();
	SLEEP_u8Enter(SLEEP_POWER_DOWN); /* ... until RING or SW4 */
	WDT_u8Enable(POWER_WDT_TIMEOUT);

	EXTI_voidDisable(EXTI_INT1);
	GSM_voidSleepResume();
	TFT_voidWake();
	UI_voidGoTo(g_screen); /* screen was blanked: draw it again */
	UI_voidRefreshStatus(TRUE); /* signal, clock, unread SMS */

	/* if SW4 woke us, wait for release so it is not also taken as a key press */
	for (u8 i = 0; i < 200u; i++)
	{
		(void)DIO_u8GetPinValue(WAKE_BTN_PORT, WAKE_BTN_PIN, &v);
		if (v == HIGH)
		{
			break;
		}
		SYSTICK_voidDelayMs(10);
	}
	SYSTICK_voidDelayMs(40);
	POWER_voidActivity();
}

void POWER_voidTask(void)
{
	if ((g_call != CALL_IDLE) || (g_screen == SCR_CALIBRATE) || (g_screen == SCR_INCOMING))
	{
		POWER_voidActivity(); /* never sleep during calls */
		return;
	}
	if ((SYSTICK_u32Millis() - POWER_u32Last) >= POWER_SCREEN_OFF_MS)
	{
		POWER_voidScreenOff();
	}
}

void POWER_voidIdle(void)
{
	SLEEP_u8Enter(SLEEP_IDLE); /* next 1 ms tick / UART byte wakes the CPU */
}
