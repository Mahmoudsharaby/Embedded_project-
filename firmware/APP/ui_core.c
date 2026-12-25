/******************************************************************************
 * File        : ui_core.c
 * Layer       : APP
 * Description : Screen manager, shared state, call control and event routing.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../MCAL/ADC/ADC_int.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/BUTTON/BUTTON_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "theme.h"
#include "storage.h"
#include "ui.h"

#define BATT_ADC_CH ADC_CH0 /* PA0: 18650 + through 100k (or VR1 to simulate) */

Status_t g_status;
Screen_t g_screen = SCR_HOME;
Screen_t g_returnScreen = SCR_HOME;
CallState_t g_call = CALL_IDLE;
u32 g_callStart = 0;
char g_number[GSM_NUM_LEN];
char g_text[GSM_SMS_LEN];
GSM_SmsHeader_t g_sms;
u8 g_contactSel = 0;

u32 g_toastUntil = 0;
char g_toast[24];

typedef void (*VoidFn_t)(void);
typedef void (*TouchFn_t)(s16, s16);

static const VoidFn_t UI_apfEnter[SCR_COUNT] PROGMEM = {
    Home_voidEnter,     Dialer_voidEnter,  Call_voidEnter,     Incoming_voidEnter,    Inbox_voidEnter,
    SmsRead_voidEnter,  Compose_voidEnter, Contacts_voidEnter, ContactView_voidEnter, ContactEdit_voidEnter,
    Settings_voidEnter, About_voidEnter,   Calibrate_voidEnter};
static const TouchFn_t UI_apfTouch[SCR_COUNT] PROGMEM = {
    Home_voidTouch,     Dialer_voidTouch,  Call_voidTouch,     Incoming_voidTouch,    Inbox_voidTouch,
    SmsRead_voidTouch,  Compose_voidTouch, Contacts_voidTouch, ContactView_voidTouch, ContactEdit_voidTouch,
    Settings_voidTouch, About_voidTouch,   Calibrate_voidTouch};
static const VoidFn_t UI_apfTick[SCR_COUNT] PROGMEM = {
    Home_voidTick,     Dialer_voidTick,  Call_voidTick,     Incoming_voidTick,    Inbox_voidTick,
    SmsRead_voidTick,  Compose_voidTick, Contacts_voidTick, ContactView_voidTick, ContactEdit_voidTick,
    Settings_voidTick, About_voidTick,   Calibrate_voidTick};

/*------------------------------ manager ----------------------------------*/
void UI_voidInit(void)
{
	memset(&g_status, 0, sizeof g_status);
	g_number[0] = '\0';
	g_text[0] = '\0';
}

void UI_voidGoTo(Screen_t s)
{
	VoidFn_t f;
	g_screen = s;
	f = (VoidFn_t)pgm_read_ptr(&UI_apfEnter[s]);
	f();
}

void UI_voidOnTouch(s16 x, s16 y)
{
	TouchFn_t f = (TouchFn_t)pgm_read_ptr(&UI_apfTouch[g_screen]);
	f(x, y);
}

void UI_voidOnTouchUp(void)
{
}

void UI_voidTick(void)
{
	VoidFn_t f = (VoidFn_t)pgm_read_ptr(&UI_apfTick[g_screen]);
	if ((g_toastUntil != 0u) && (SYSTICK_u32Millis() >= g_toastUntil))
	{
		g_toastUntil = 0;
		if (g_screen != SCR_CALIBRATE)
		{
			UI_voidDrawStatusBar();
		}
	}
	f();
}

void UI_voidPoll20ms(void)
{
	if (g_screen == SCR_CALIBRATE)
	{
		Calibrate_voidPoll();
	}
}

void UI_voidToast_P(const char *msgP)
{
	strncpy_P(g_toast, msgP, sizeof g_toast - 1u);
	g_toast[sizeof g_toast - 1u] = '\0';
	g_toastUntil = SYSTICK_u32Millis() + 2500u;
	if (g_screen != SCR_CALIBRATE)
	{
		UI_voidDrawStatusBar();
	}
}

void UI_voidRefreshStatus(u8 full)
{
	u8 h, m, d, mo;
	ADC_u8ReadMilliVolt(BATT_ADC_CH, &g_status.battMv);
	if (g_status.modemOk)
	{
		g_status.rssi = GSM_u8GetSignal();
		g_status.bars = GSM_u8SignalBars(g_status.rssi);
		if (full)
		{
			if (GSM_u8GetTime(&h, &m, &d, &mo) == E_OK)
			{
				g_status.hour = h;
				g_status.min = m;
				g_status.day = d;
				g_status.month = mo;
				g_status.timeValid = TRUE;
			}
			if (g_status.op[0] == '\0')
			{
				(void)GSM_u8GetOperator(g_status.op, sizeof g_status.op);
			}
		}
	}
	if (g_screen != SCR_CALIBRATE)
	{
		UI_voidDrawStatusBar();
	}
}

void UI_voidDisplayName(const char *number, char *out)
{
	if (!PB_u8FindName(number, out))
	{
		if (number[0])
		{
			strncpy(out, number, GSM_NUM_LEN - 1u);
			out[GSM_NUM_LEN - 1u] = '\0';
		}
		else
		{
			strcpy_P(out, PSTR("Unknown"));
		}
	}
}

/*------------------------------ calls ------------------------------------*/
void UI_voidStartCall(const char *number)
{
	if (number[0] == '\0')
	{
		return;
	}
	if (!g_status.modemOk)
	{
		UI_voidToast_P(PSTR("Modem not ready"));
		return;
	}
	if (number != g_number)
	{
		strncpy(g_number, number, GSM_NUM_LEN - 1u);
		g_number[GSM_NUM_LEN - 1u] = '\0';
	}
	if (g_screen != SCR_CALL)
	{
		g_returnScreen = g_screen;
	}
	g_call = CALL_DIALING;
	Call_voidReset();
	UI_voidGoTo(SCR_CALL);
	if (GSM_u8Dial(g_number) != E_OK)
	{
		g_call = CALL_IDLE;
		UI_voidToast_P(PSTR("Call failed"));
		UI_voidGoTo(g_returnScreen);
	}
}

void UI_voidEndCall(void)
{
	(void)GSM_u8HangUp();
	(void)GSM_u8SetMute(FALSE);
	g_call = CALL_IDLE;
	UI_voidGoTo((g_returnScreen == SCR_CALL || g_returnScreen == SCR_INCOMING) ? SCR_HOME : g_returnScreen);
}

/*------------------------------ events -----------------------------------*/
void UI_voidOnGsmEvent(const GSM_Event_t *e)
{
	switch (e->type)
	{
	case GSM_EVT_INCOMING_CALL:
		if ((g_call == CALL_IDLE) || (g_call == CALL_INCOMING))
		{
			strncpy(g_number, GSM_pcGetCallerNumber(), GSM_NUM_LEN - 1u);
			g_number[GSM_NUM_LEN - 1u] = '\0';
			if (g_screen == SCR_INCOMING)
			{
				Incoming_voidUpdate();
			}
			else
			{
				if (g_screen != SCR_CALL)
				{
					g_returnScreen = g_screen;
				}
				g_call = CALL_INCOMING;
				UI_voidGoTo(SCR_INCOMING);
			}
		}
		break;

	case GSM_EVT_REMOTE_RINGING:
		if (g_call == CALL_DIALING)
		{
			g_call = CALL_RINGING;
			if (g_screen == SCR_CALL)
			{
				Call_voidUpdate();
			}
		}
		break;

	case GSM_EVT_CALL_CONNECTED:
		if ((g_call == CALL_DIALING) || (g_call == CALL_RINGING))
		{
			g_call = CALL_ACTIVE;
			g_callStart = SYSTICK_u32Millis();
			if (g_screen == SCR_CALL)
			{
				Call_voidUpdate();
			}
		}
		break;

	case GSM_EVT_CALL_ENDED:
		if (g_call != CALL_IDLE)
		{
			Screen_t back = g_returnScreen;
			g_call = CALL_IDLE;
			(void)GSM_u8SetMute(FALSE);
			UI_voidGoTo((back == SCR_CALL || back == SCR_INCOMING) ? SCR_HOME : back);
			if (e->param == GSM_END_BUSY)
			{
				UI_voidToast_P(PSTR("Line busy"));
			}
			else if (e->param == GSM_END_NO_ANSWER)
			{
				UI_voidToast_P(PSTR("No answer"));
			}
			else
			{
				UI_voidToast_P(PSTR("Call ended"));
			}
		}
		break;

	case GSM_EVT_NEW_SMS:
		if (g_status.unread < 99u)
		{
			g_status.unread++;
		}
		UI_voidToast_P(PSTR("New message"));
		if (g_screen == SCR_HOME)
		{
			Home_voidUpdateBadge();
		}
		if (g_screen == SCR_INBOX)
		{
			Inbox_voidReload();
		}
		break;

	case GSM_EVT_MODEM_READY: /* "SMS Ready": after boot OR after the modem rebooted */
		/* a reboot erases ATE0, caller ID, SMS text mode and volumes: put them all back */
		(void)GSM_u8Configure();
		(void)GSM_u8SetSpeakerVolume(g_settings.speakerVol);
		(void)GSM_u8SetRingerVolume(g_settings.ringerVol);
		(void)GSM_u8SetMicGain(g_settings.micGain);
		if (g_call != CALL_IDLE) /* a reboot also kills any call in progress */
		{
			g_call = CALL_IDLE;
			UI_voidGoTo(SCR_HOME);
			UI_voidToast_P(PSTR("Modem restarted"));
		}
		break;

	case GSM_EVT_POWER_WARNING:
		UI_voidToast_P(PSTR("Modem supply low!"));
		break;

	default:
		break;
	}
}

/*------------------------------ hardware keys ----------------------------*/
void UI_voidOnButton(u8 btn)
{
	switch (btn)
	{
	case BUTTON_SW1: /* Home */
		if ((g_call == CALL_IDLE) && (g_screen != SCR_HOME))
		{
			UI_voidGoTo(SCR_HOME);
		}
		break;
	case BUTTON_SW2: /* Back / end call */
		if (g_call != CALL_IDLE)
		{
			UI_voidEndCall();
		}
		else if (g_screen != SCR_HOME)
		{
			UI_voidGoTo(SCR_HOME);
		}
		break;
	case BUTTON_SW3: /* Volume - */
	case BUTTON_SW4: /* Volume + */
		if ((btn == BUTTON_SW4) && (g_settings.speakerVol <= 90u))
		{
			g_settings.speakerVol += 10u;
		}
		if ((btn == BUTTON_SW3) && (g_settings.speakerVol >= 10u))
		{
			g_settings.speakerVol -= 10u;
		}
		(void)GSM_u8SetSpeakerVolume(g_settings.speakerVol);
		UI_voidToast_P((btn == BUTTON_SW4) ? PSTR("Volume +") : PSTR("Volume -"));
		break;
	default:
		break;
	}
}
