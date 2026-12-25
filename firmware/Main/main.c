/******************************************************************************
 * File        : main.c
 * Layer       : APP
 * Description : AVR GSM Phone - start-up, modem bring-up and the main loop.
 *               Board  : FARESPCB Eta32 (ATmega32A, 16 MHz, 5 V)
 *               Display: MAR2808 2.8" ILI9341 8-bit + resistive touch
 *               Modem  : SIM800L
 *
 *  Main loop (cooperative, no RTOS):
 *    always       GSM_voidTask()      parse modem lines -> events -> UI
 *    every 20 ms  touch + buttons  -> UI
 *    every 1 s    UI_voidTick()       call timer, multi-tap commit, toasts
 *    every 10 s   status refresh   signal, battery (+ time/operator every 30 s)
 *****************************************************************************/
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../MCAL/DIO/DIO.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../MCAL/ADC/ADC_int.h"
#include "../utilities/MCU.h"
#include "../MCAL/WDT/WDT_interface.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/TOUCH/TOUCH_interface.h"
#include "../HAL/BUTTON/BUTTON_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "../APP/theme.h"
#include "../APP/storage.h"
#include "../APP/ui.h"
#include "../APP/power.h"

#define REG_WAIT_S 30u /* max wait for network at boot */

/*------------------------------ splash -----------------------------------*/
static void Splash_voidStep(u8 n, const char *labelP)
{
	GFX_voidDrawString_P(30, (s16)(150 + n * 20), labelP, C_SUBTEXT, C_BG, 1);
	GFX_voidDrawString_P(176, (s16)(150 + n * 20), PSTR("...   "), C_SUBTEXT, C_BG, 1);
}

static void Splash_voidResult(u8 n, u8 ok)
{
	GFX_voidDrawString_P(176, (s16)(150 + n * 20), ok ? PSTR("OK    ") : PSTR("FAIL  "), ok ? C_GREEN : C_RED, C_BG, 1);
}

static void Splash_voidShow(void)
{
	GFX_voidFillScreen(C_BG);
	UI_voidIconPhone(116, 70, C_ACCENT, C_BG);
	GFX_voidDrawStringCentered_P(0, TFT_W, 104, PSTR("AVR GSM Phone"), C_TEXT, C_BG, 2);
	GFX_voidDrawStringCentered_P(0, TFT_W, 126, PSTR("ATmega32A + SIM800L"), C_SUBTEXT, C_BG, 1);
}

static u8 Boot_u8CountUnread(const GSM_SmsHeader_t *h, const char *text)
{
	(void)text;
	if (h->unread && (g_status.unread < 99u))
	{
		g_status.unread++;
	}
	return TRUE;
}

static void Modem_voidApplySettings(void)
{
	(void)GSM_u8SetSpeakerVolume(g_settings.speakerVol);
	(void)GSM_u8SetRingerVolume(g_settings.ringerVol);
	(void)GSM_u8SetMicGain(g_settings.micGain);
}

static void Modem_voidBringUp(void)
{
	u8 reg = GSM_REG_NONE;

	Splash_voidStep(1, PSTR("Modem (SIM800L)"));
	GSM_voidHardReset();
	g_status.modemOk = (GSM_u8Sync() == E_OK) ? TRUE : FALSE; /* it answers */
	if (g_status.modemOk)
	{
		(void)GSM_u8Configure();
	} /* SMS part may finish later (SMS Ready) */
	Splash_voidResult(1, g_status.modemOk);
	if (!g_status.modemOk)
	{
		return;
	}

	Splash_voidStep(2, PSTR("SIM card"));
	Splash_voidResult(2, GSM_u8CheckSim() == E_OK);

	Splash_voidStep(3, PSTR("Network"));
	for (u8 i = 0; i < REG_WAIT_S; i++)
	{
		reg = GSM_u8GetRegistration();
		if ((reg == GSM_REG_HOME) || (reg == GSM_REG_ROAMING))
		{
			break;
		}
		SYSTICK_voidDelayMs(1000);
	}
	Splash_voidResult(3, (reg == GSM_REG_HOME) || (reg == GSM_REG_ROAMING));

	Modem_voidApplySettings();
	(void)GSM_u8ListSms(Boot_u8CountUnread);
}

/*------------------------------ main -------------------------------------*/
int main(void)
{
	TOUCH_Point_t pt;
	GSM_Event_t evt;
	u32 t20 = 0, t1s = 0, t10s = 0, tRetry = 0;
	u8 slowCount = 0;

	DIO_voidDisableJTAG(); /* PC2..PC5 are LCD data lines */
	SYSTICK_voidInit();
	ADC_u8Init();
	sei();
	WDT_u8Enable(POWER_WDT_TIMEOUT); /* resets the phone if the loop hangs */

	TFT_voidInit();
	TOUCH_voidInit();
	ST_voidLoad(); /* settings + touch calibration */
	BUTTON_voidInit();
	UI_voidInit();
	g_status.lcdId = TFT_u16ReadID();

	Splash_voidShow();
	Splash_voidStep(0, PSTR("Display"));
	Splash_voidResult(0, g_status.lcdId == 0x9341u);

	GSM_voidInit();
	Modem_voidBringUp();
	UI_voidRefreshStatus(TRUE);
	SYSTICK_voidDelayMs(800);

	if (!ST_u8HasCalibration())
	{
		g_returnScreen = SCR_HOME;
		UI_voidGoTo(SCR_CALIBRATE);
	}
	else
	{
		UI_voidGoTo(SCR_HOME);
	}

	for (;;)
	{
		u32 now;

		WDT_voidRefresh();
		GSM_voidTask();
		while (GSM_u8GetEvent(&evt))
		{
			UI_voidOnGsmEvent(&evt);
			POWER_voidActivity();
		}

		now = SYSTICK_u32Millis();
		if ((now - t20) >= 20u)
		{
			u8 b;
			t20 = now;
			if (g_screen == SCR_CALIBRATE)
			{
				UI_voidPoll20ms();
			}
			else
			{
				u8 e = TOUCH_u8GetEvent(&pt);
				if (e == TOUCH_EVT_DOWN)
				{
					POWER_voidActivity();
					UI_voidOnTouch(pt.x, pt.y);
				}
				else if (e == TOUCH_EVT_UP)
				{
					UI_voidOnTouchUp();
				}
			}
			b = BUTTON_u8GetPressed();
			if (b != BUTTON_NONE)
			{
				POWER_voidActivity();
				UI_voidOnButton(b);
			}
		}

		if ((now - t1s) >= 1000u)
		{
			t1s = now;
			UI_voidTick();
		}

		if (((now - t10s) >= 10000u) && (g_screen != SCR_CALIBRATE))
		{
			t10s = now;
			UI_voidRefreshStatus((slowCount++ % 3u) == 0u);
		}

		/* modem missing at boot (e.g. no supply yet): retry every 30 s */
		if (!g_status.modemOk && (g_call == CALL_IDLE) && ((now - tRetry) >= 30000u))
		{
			tRetry = now;
			if (GSM_u8Sync() == E_OK)
			{
				(void)GSM_u8Configure();
				g_status.modemOk = TRUE;
				Modem_voidApplySettings();
				UI_voidToast_P(PSTR("Modem connected"));
			}
		}

		POWER_voidTask(); /* screen off + power-down after 30 s idle */
		POWER_voidIdle(); /* CPU sleeps until the next interrupt (<= 1 ms) */
	}
	return 0;
}
