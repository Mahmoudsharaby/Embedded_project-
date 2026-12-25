/******************************************************************************
 * File        : scr_call.c
 * Layer       : APP
 * Description : Outgoing / active call screen (with DTMF pad) and the
 *               incoming call screen.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "theme.h"
#include "storage.h"
#include "ui.h"

/*------------------------------ shared ------------------------------------*/
static void UI_voidDrawCaller(s16 cy, u8 showAvatar)
{
	char name[GSM_NUM_LEN];
	u8 len;
	UI_voidDisplayName(g_number, name);
	len = (u8)strlen(name);
	GFX_voidFillRect(0, (s16)(cy - 36), TFT_W, 120, C_BG);
	if (showAvatar)
	{
		char ini[2] = {name[0], '\0'};
		if ((ini[0] >= 'a') && (ini[0] <= 'z'))
		{
			ini[0] = (char)(ini[0] - 32);
		}
		GFX_voidFillCircle(120, cy, 32, C_PANEL);
		GFX_voidDrawString(108, (s16)(cy - 16), ini, C_ACCENT, C_PANEL, 4);
	}
	GFX_voidDrawStringCentered(0, TFT_W, (s16)(cy + 44), name, C_TEXT, C_BG, (len <= 12u) ? 3 : 2);
	if (strcmp(name, g_number) != 0)
	{
		GFX_voidDrawStringCentered(0, TFT_W, (s16)(cy + 72), g_number, C_SUBTEXT, C_BG, 2);
	}
}

/*============================== CALL ======================================*/
#define PAD_TOP   84
#define PAD_KEY_H 40
#define PAD_GAP   4

static u8 CALL_u8Pad = 0;
static u8 CALL_u8Muted = 0;
static char CALL_acDtmf[13];

static const Rect_t CALL_stEnd PROGMEM = {40, 276, 160, 40};
static const Rect_t CALL_stPadEnd PROGMEM = {116, 268, 116, 46};
static const Rect_t CALL_stHide PROGMEM = {8, 268, 100, 46};

static s16 Call_s16CtrlX(u8 i)
{
	return (s16)(36 + 56 * i);
}

static void Call_voidDrawControls(void)
{
	static const char g0[] PROGMEM = "M";
	static const char g1[] PROGMEM = "-";
	static const char g2[] PROGMEM = "+";
	static const char g3[] PROGMEM = "#";
	static const char t0[] PROGMEM = "Mute";
	static const char t1[] PROGMEM = "Vol-";
	static const char t2[] PROGMEM = "Vol+";
	static const char t3[] PROGMEM = "Keys";
	static const char *const glyph[4] PROGMEM = {g0, g1, g2, g3};
	static const char *const text[4] PROGMEM = {t0, t1, t2, t3};
	for (u8 i = 0; i < 4u; i++)
	{
		s16 cx = Call_s16CtrlX(i);
		u16 bg = ((i == 0u) && CALL_u8Muted) ? C_ACCENT : C_KEY;
		GFX_voidFillCircle(cx, 234, 24, bg);
		GFX_voidDrawStringCentered_P((s16)(cx - 24), 48, 226, (const char *)pgm_read_ptr(&glyph[i]), C_WHITE, bg, 2);
		GFX_voidDrawStringCentered_P((s16)(cx - 28), 56, 262, (const char *)pgm_read_ptr(&text[i]), C_SUBTEXT, C_BG, 1);
	}
}

void Call_voidReset(void)
{
	CALL_u8Pad = 0;
	CALL_u8Muted = 0;
	CALL_acDtmf[0] = '\0';
}

void Call_voidUpdate(void)
{
	char t[12];
	s16 y = CALL_u8Pad ? 28 : 190;
	u16 col = C_SUBTEXT;
	switch (g_call)
	{
	case CALL_DIALING:
		strcpy_P(t, PSTR("Calling..."));
		break;
	case CALL_RINGING:
		strcpy_P(t, PSTR("Ringing..."));
		break;
	case CALL_ACTIVE:
	{
		u32 s = (SYSTICK_u32Millis() - g_callStart) / 1000u;
		u8 mm = (u8)((s / 60u) % 100u), ss = (u8)(s % 60u);
		UI_voidFormatTime(t, mm, ss);
		col = C_GREEN;
		break;
	}
	default:
		t[0] = '\0';
		break;
	}
	GFX_voidFillRect(0, y, TFT_W, 16, C_BG);
	GFX_voidDrawStringCentered(0, TFT_W, y, t, col, C_BG, 2);
}

static void Call_voidDrawPad(void)
{
	Rect_t r;
	GFX_voidFillRect(0, STATUS_H, TFT_W, TFT_H - STATUS_H, C_BG);
	GFX_voidDrawStringCentered(0, TFT_W, 52, CALL_acDtmf, C_TEXT, C_BG, 3);
	for (u8 k = 0; k < 12u; k++)
	{
		UI_voidGridRect(PAD_TOP, PAD_KEY_H, PAD_GAP, k, &r);
		UI_voidDrawKey(r.x, r.y, r.w, r.h, UI_pcKeyMain(k), NULL_PTR, C_KEY, 3);
	}
	memcpy_P(&r, &CALL_stHide, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Hide"), C_GRAY, C_WHITE, 2);
	memcpy_P(&r, &CALL_stPadEnd, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("End"), C_RED, C_WHITE, 2);
}

void Call_voidEnter(void)
{
	Rect_t r;
	UI_voidDrawStatusBar();
	if (CALL_u8Pad)
	{
		Call_voidDrawPad();
	}
	else
	{
		GFX_voidFillRect(0, STATUS_H, TFT_W, TFT_H - STATUS_H, C_BG);
		UI_voidDrawCaller(74, TRUE);
		Call_voidDrawControls();
		memcpy_P(&r, &CALL_stEnd, sizeof r);
		UI_voidDrawButton_P(&r, PSTR("End"), C_RED, C_WHITE, 2);
	}
	Call_voidUpdate();
}

void Call_voidTouch(s16 x, s16 y)
{
	Rect_t r;
	if (CALL_u8Pad)
	{
		u8 k = UI_u8GridHit(PAD_TOP, PAD_KEY_H, PAD_GAP, x, y);
		if (k != 0xFFu)
		{
			u8 n = (u8)strlen(CALL_acDtmf);
			if (n >= 12u)
			{
				memmove(CALL_acDtmf, CALL_acDtmf + 1, 12);
				n = 11;
			}
			CALL_acDtmf[n] = UI_acKeyChars[k];
			CALL_acDtmf[n + 1u] = '\0';
			(void)GSM_u8SendDtmf(UI_acKeyChars[k]);
			GFX_voidFillRect(0, 52, TFT_W, 24, C_BG);
			GFX_voidDrawStringCentered(0, TFT_W, 52, CALL_acDtmf, C_TEXT, C_BG, 3);
			return;
		}
		memcpy_P(&r, &CALL_stHide, sizeof r);
		if (UI_u8Hit(&r, x, y))
		{
			CALL_u8Pad = 0;
			Call_voidEnter();
			return;
		}
		memcpy_P(&r, &CALL_stPadEnd, sizeof r);
		if (UI_u8Hit(&r, x, y))
		{
			UI_voidEndCall();
		}
		return;
	}

	memcpy_P(&r, &CALL_stEnd, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidEndCall();
		return;
	}

	if ((y >= 206) && (y < 274))
	{
		for (u8 i = 0; i < 4u; i++)
		{
			s16 cx = Call_s16CtrlX(i);
			if ((x < (cx - 28)) || (x >= (cx + 28)))
			{
				continue;
			}
			switch (i)
			{
			case 0:
				CALL_u8Muted = (u8)!CALL_u8Muted;
				(void)GSM_u8SetMute(CALL_u8Muted);
				Call_voidDrawControls();
				break;
			case 1:
			case 2:
				if ((i == 2u) && (g_settings.speakerVol <= 90u))
				{
					g_settings.speakerVol += 10u;
				}
				if ((i == 1u) && (g_settings.speakerVol >= 10u))
				{
					g_settings.speakerVol -= 10u;
				}
				(void)GSM_u8SetSpeakerVolume(g_settings.speakerVol);
				UI_voidToast_P((i == 2u) ? PSTR("Volume +") : PSTR("Volume -"));
				break;
			default:
				CALL_u8Pad = 1;
				Call_voidEnter();
				break;
			}
			return;
		}
	}
}

void Call_voidTick(void)
{
	if (g_call == CALL_ACTIVE)
	{
		Call_voidUpdate();
	}
}

/*============================== INCOMING ==================================*/
static const Rect_t INC_stAnswer PROGMEM = {14, 236, 100, 72};
static const Rect_t INC_stReject PROGMEM = {126, 236, 100, 72};

void Incoming_voidUpdate(void)
{
	UI_voidDrawCaller(118, TRUE);
}

void Incoming_voidEnter(void)
{
	Rect_t r;
	GFX_voidFillRect(0, STATUS_H, TFT_W, TFT_H - STATUS_H, C_BG);
	UI_voidDrawStatusBar();
	GFX_voidDrawStringCentered_P(0, TFT_W, 44, PSTR("Incoming call"), C_ACCENT, C_BG, 2);
	Incoming_voidUpdate();
	memcpy_P(&r, &INC_stAnswer, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Answer"), C_GREEN, C_WHITE, 2);
	memcpy_P(&r, &INC_stReject, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Reject"), C_RED, C_WHITE, 2);
}

void Incoming_voidTouch(s16 x, s16 y)
{
	Rect_t r;
	memcpy_P(&r, &INC_stAnswer, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		if (GSM_u8Answer() == E_OK)
		{
			g_call = CALL_ACTIVE;
			g_callStart = SYSTICK_u32Millis();
			Call_voidReset();
			UI_voidGoTo(SCR_CALL);
		}
		else
		{
			UI_voidToast_P(PSTR("Answer failed"));
		}
		return;
	}
	memcpy_P(&r, &INC_stReject, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidEndCall();
	}
}

void Incoming_voidTick(void)
{
}
