/******************************************************************************
 * File        : scr_home.c
 * Layer       : APP
 * Description : Home screen (clock + 4 app tiles) and the dialer.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "theme.h"
#include "ui.h"

/*============================== HOME ======================================*/
static const Rect_t HOME_astTile[4] PROGMEM = {
    {8, 128, 108, 88},   /* Phone    */
    {124, 128, 108, 88}, /* Messages */
    {8, 224, 108, 88},   /* Contacts */
    {124, 224, 108, 88}  /* Settings */
};
static u8 HOME_u8LastMin = 0xFF;

static void Home_voidTileRect(u8 i, Rect_t *r)
{
	memcpy_P(r, &HOME_astTile[i], sizeof *r);
}

static void Home_voidDrawClock(void)
{
	char t[16];
	static const char mon[] PROGMEM = "JanFebMarAprMayJunJulAugSepOctNovDec";
	GFX_voidFillRect(0, STATUS_H, TFT_W, 104, C_BG);
	if (g_status.timeValid)
	{
		UI_voidFormatTime(t, g_status.hour, g_status.min);
	}
	else
	{
		strcpy_P(t, PSTR("--:--"));
	}
	GFX_voidDrawStringCentered(0, TFT_W, 36, t, C_TEXT, C_BG, 6);
	if (g_status.timeValid && (g_status.month >= 1u) && (g_status.month <= 12u))
	{
		t[0] = (char)('0' + g_status.day / 10u);
		t[1] = (char)('0' + g_status.day % 10u);
		t[2] = ' ';
		memcpy_P(&t[3], &mon[(g_status.month - 1u) * 3u], 3);
		t[6] = '\0';
		GFX_voidDrawStringCentered(0, TFT_W, 96, t, C_SUBTEXT, C_BG, 2);
	}
	else
	{
		GFX_voidDrawStringCentered_P(0, TFT_W, 96, PSTR("AVR GSM Phone"), C_SUBTEXT, C_BG, 2);
	}
	HOME_u8LastMin = g_status.timeValid ? g_status.min : 0xFE;
}

void Home_voidUpdateBadge(void)
{
	Rect_t r;
	Home_voidTileRect(1, &r);
	if (g_status.unread)
	{
		GFX_voidFillCircle((s16)(r.x + r.w - 16), (s16)(r.y + 16), 12, C_RED);
		if (g_status.unread < 10u)
		{
			UI_voidDrawU8((s16)(r.x + r.w - 21), (s16)(r.y + 9), g_status.unread, C_WHITE, C_RED, 2);
		}
		else
		{
			UI_voidDrawU8((s16)(r.x + r.w - 22), (s16)(r.y + 12), g_status.unread, C_WHITE, C_RED, 1);
		}
	}
}

void Home_voidEnter(void)
{
	static const u16 col[4] PROGMEM = {C_GREEN, C_BLUE, C_ORANGE, C_GRAY};
	static const char l0[] PROGMEM = "Phone";
	static const char l1[] PROGMEM = "Messages";
	static const char l2[] PROGMEM = "Contacts";
	static const char l3[] PROGMEM = "Settings";
	static const char *const lab[4] PROGMEM = {l0, l1, l2, l3};
	Rect_t r;

	GFX_voidFillRect(0, STATUS_H, TFT_W, TFT_H - STATUS_H, C_BG);
	UI_voidDrawStatusBar();
	Home_voidDrawClock();
	for (u8 i = 0; i < 4u; i++)
	{
		u16 c = pgm_read_word(&col[i]);
		s16 cx, cy;
		Home_voidTileRect(i, &r);
		GFX_voidFillRoundRect(r.x, r.y, r.w, r.h, 12, c);
		cx = (s16)(r.x + r.w / 2);
		cy = (s16)(r.y + 32);
		if (i == 0u)
		{
			UI_voidIconPhone(cx - 4, cy, C_WHITE, c);
		}
		else if (i == 1u)
		{
			UI_voidIconMail(cx, cy, C_WHITE, c);
		}
		else if (i == 2u)
		{
			UI_voidIconPerson(cx, cy - 2, C_WHITE, c);
		}
		else
		{
			UI_voidIconGear(cx, cy, C_WHITE, c);
		}
		GFX_voidDrawStringCentered_P(r.x, r.w, (s16)(r.y + 64), (const char *)pgm_read_ptr(&lab[i]), C_WHITE, c, 2);
	}
	Home_voidUpdateBadge();
}

void Home_voidTouch(s16 x, s16 y)
{
	Rect_t r;
	for (u8 i = 0; i < 4u; i++)
	{
		Home_voidTileRect(i, &r);
		if (!UI_u8Hit(&r, x, y))
		{
			continue;
		}
		switch (i)
		{
		case 0:
			g_number[0] = '\0';
			UI_voidGoTo(SCR_DIALER);
			break;
		case 1:
			UI_voidGoTo(SCR_INBOX);
			break;
		case 2:
			UI_voidGoTo(SCR_CONTACTS);
			break;
		default:
			UI_voidGoTo(SCR_SETTINGS);
			break;
		}
		return;
	}
}

void Home_voidTick(void)
{
	u8 now = g_status.timeValid ? g_status.min : 0xFE;
	if (now != HOME_u8LastMin)
	{
		Home_voidDrawClock();
	}
}

/*============================== DIALER ====================================*/
#define DIAL_TOP   76
#define DIAL_KEY_H 44
#define DIAL_GAP   5

static const Rect_t DIAL_stBack PROGMEM = {3, 272, 74, 44};
static const Rect_t DIAL_stCall PROGMEM = {83, 272, 74, 44};
static const Rect_t DIAL_stDel PROGMEM = {163, 272, 74, 44};

static const char DS_2[] PROGMEM = "ABC";
static const char DS_3[] PROGMEM = "DEF";
static const char DS_4[] PROGMEM = "GHI";
static const char DS_5[] PROGMEM = "JKL";
static const char DS_6[] PROGMEM = "MNO";
static const char DS_7[] PROGMEM = "PQRS";
static const char DS_8[] PROGMEM = "TUV";
static const char DS_9[] PROGMEM = "WXYZ";
static const char DS_S[] PROGMEM = "x2 = +";
static const char DS_N[] PROGMEM = "";
static const char *const DIAL_apcSub[12] PROGMEM = {DS_N, DS_2, DS_3, DS_4, DS_5, DS_6,
                                                    DS_7, DS_8, DS_9, DS_S, DS_N, DS_N};
static u32 DIAL_u32LastStar = 0;

static void Dialer_voidDrawKey(u8 k, u16 bg)
{
	Rect_t r;
	UI_voidGridRect(DIAL_TOP, DIAL_KEY_H, DIAL_GAP, k, &r);
	UI_voidDrawKey(r.x, r.y, r.w, r.h, UI_pcKeyMain(k), (const char *)pgm_read_ptr(&DIAL_apcSub[k]), bg, 3);
}

static void Dialer_voidDrawNumber(void)
{
	u8 len = (u8)strlen(g_number);
	const char *p = g_number;
	GFX_voidFillRect(0, STATUS_H, TFT_W, 52, C_PANEL);
	if (len == 0u)
	{
		GFX_voidDrawStringCentered_P(0, TFT_W, 38, PSTR("Enter number"), C_SUBTEXT, C_PANEL, 2);
		return;
	}
	if (len > 12u)
	{
		p += len - 12u;
		len = 12;
	}
	GFX_voidDrawString((s16)(TFT_W - 8 - GFX_u16TextWidth(len, 3)), 34, p, C_TEXT, C_PANEL, 3);
}

void Dialer_voidEnter(void)
{
	Rect_t r;
	GFX_voidFillRect(0, STATUS_H, TFT_W, TFT_H - STATUS_H, C_BG);
	UI_voidDrawStatusBar();
	Dialer_voidDrawNumber();
	for (u8 k = 0; k < 12u; k++)
	{
		Dialer_voidDrawKey(k, C_KEY);
	}
	memcpy_P(&r, &DIAL_stBack, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Back"), C_GRAY, C_WHITE, 2);
	memcpy_P(&r, &DIAL_stCall, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Call"), C_GREEN, C_WHITE, 2);
	memcpy_P(&r, &DIAL_stDel, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Del"), C_GRAY, C_WHITE, 2);
}

void Dialer_voidTouch(s16 x, s16 y)
{
	Rect_t r;
	u8 k = UI_u8GridHit(DIAL_TOP, DIAL_KEY_H, DIAL_GAP, x, y);
	u8 len = (u8)strlen(g_number);

	if (k != 0xFFu)
	{
		Dialer_voidDrawKey(k, C_KEY_DOWN);
		if ((k == 9u) && len && (g_number[len - 1u] == '*') && !SYSTICK_u8Elapsed(DIAL_u32LastStar, 800))
		{
			g_number[len - 1u] = '+'; /* ** -> + */
		}
		else if (len < (GSM_NUM_LEN - 1u))
		{
			g_number[len] = UI_acKeyChars[k];
			g_number[len + 1u] = '\0';
		}
		if (k == 9u)
		{
			DIAL_u32LastStar = SYSTICK_u32Millis();
		}
		Dialer_voidDrawNumber();
		SYSTICK_voidDelayMs(40);
		Dialer_voidDrawKey(k, C_KEY);
		return;
	}
	memcpy_P(&r, &DIAL_stDel, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		if (len)
		{
			g_number[len - 1u] = '\0';
			Dialer_voidDrawNumber();
		}
		return;
	}
	memcpy_P(&r, &DIAL_stCall, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidStartCall(g_number);
		return;
	}
	memcpy_P(&r, &DIAL_stBack, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidGoTo(SCR_HOME);
		return;
	}
}

void Dialer_voidTick(void)
{
}
