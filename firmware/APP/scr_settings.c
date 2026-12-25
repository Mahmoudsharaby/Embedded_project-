/******************************************************************************
 * File        : scr_settings.c
 * Layer       : APP
 * Description : Settings (volumes, mic gain), About page and the 3-point
 *               touch calibration.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/TOUCH/TOUCH_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "theme.h"
#include "storage.h"
#include "ui.h"

/*============================== SETTINGS ==================================*/
#define SET_Y0    62
#define SET_ROW_H 46

static u8 *Settings_pu8Value(u8 row)
{
	return (row == 0u) ? &g_settings.speakerVol : (row == 1u) ? &g_settings.ringerVol : &g_settings.micGain;
}

static void Settings_voidDrawValue(u8 row)
{
	s16 y = (s16)(SET_Y0 + row * SET_ROW_H);
	GFX_voidFillRect(166, (s16)(y + 14), 38, 16, C_BG);
	UI_voidDrawU8(168, (s16)(y + 14), *Settings_pu8Value(row), C_TEXT, C_BG, 2);
}

void Settings_voidEnter(void)
{
	static const char r0[] PROGMEM = "Speaker";
	static const char r1[] PROGMEM = "Ringer";
	static const char r2[] PROGMEM = "Mic gain";
	static const char *const rows[3] PROGMEM = {r0, r1, r2};

	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("Settings"), TRUE, NULL_PTR);
	UI_voidClearContent();
	for (u8 i = 0; i < 3u; i++)
	{
		s16 y = (s16)(SET_Y0 + i * SET_ROW_H);
		GFX_voidDrawString_P(10, (s16)(y + 14), (const char *)pgm_read_ptr(&rows[i]), C_TEXT, C_BG, 2);
		GFX_voidFillRoundRect(126, (s16)(y + 6), 36, 32, 6, C_KEY);
		GFX_voidDrawChar(138, (s16)(y + 14), '-', C_WHITE, C_KEY, 2);
		GFX_voidFillRoundRect(202, (s16)(y + 6), 36, 32, 6, C_KEY);
		GFX_voidDrawChar(214, (s16)(y + 14), '+', C_WHITE, C_KEY, 2);
		Settings_voidDrawValue(i);
		GFX_voidDrawHLine(10, (s16)(y + SET_ROW_H - 1), 220, C_DIVIDER);
	}
	for (u8 i = 3; i < 5u; i++)
	{
		s16 y = (s16)(SET_Y0 + i * SET_ROW_H);
		GFX_voidDrawString_P(10, (s16)(y + 14), (i == 3u) ? PSTR("Calibrate touch") : PSTR("About"), C_TEXT, C_BG, 2);
		GFX_voidDrawChar(216, (s16)(y + 14), '>', C_ACCENT, C_BG, 2);
		GFX_voidDrawHLine(10, (s16)(y + SET_ROW_H - 1), 220, C_DIVIDER);
	}
}

void Settings_voidTouch(s16 x, s16 y)
{
	u8 row;
	if (UI_u8TitleHit(x, y) == 1u)
	{
		ST_voidSaveSettings();
		UI_voidGoTo(SCR_HOME);
		return;
	}
	if (y < SET_Y0)
	{
		return;
	}
	row = (u8)((y - SET_Y0) / SET_ROW_H);
	if (row < 3u)
	{
		u8 *v = Settings_pu8Value(row);
		u8 step = (row == 2u) ? 1u : 10u;
		u8 max = (row == 2u) ? 15u : 100u;
		if ((x >= 120) && (x < 166) && (*v >= step))
		{
			*v = (u8)(*v - step);
		}
		else if ((x >= 196) && ((u8)(*v + step) <= max))
		{
			*v = (u8)(*v + step);
		}
		else
		{
			return;
		}
		Settings_voidDrawValue(row);
		if (row == 0u)
		{
			(void)GSM_u8SetSpeakerVolume(*v);
		}
		else if (row == 1u)
		{
			(void)GSM_u8SetRingerVolume(*v);
		}
		else
		{
			(void)GSM_u8SetMicGain(*v);
		}
	}
	else if (row == 3u)
	{
		ST_voidSaveSettings();
		g_returnScreen = SCR_SETTINGS;
		UI_voidGoTo(SCR_CALIBRATE);
	}
	else if (row == 4u)
	{
		ST_voidSaveSettings();
		UI_voidGoTo(SCR_ABOUT);
	}
}

void Settings_voidTick(void)
{
}

/*============================== ABOUT =====================================*/
static void About_voidLine(u8 i, const char *labelP, const char *value)
{
	s16 y = (s16)(CONTENT_Y + 10 + i * 24);
	GFX_voidDrawString_P(10, y, labelP, C_SUBTEXT, C_BG, 1);
	GFX_voidDrawString(84, y, value, C_TEXT, C_BG, 1);
}

static void About_voidHex(char *out, u16 v)
{
	static const char hx[] PROGMEM = "0123456789ABCDEF";
	for (u8 i = 0; i < 4u; i++)
	{
		out[i] = (char)pgm_read_byte(&hx[(v >> (12u - 4u * i)) & 0xFu]);
	}
	out[4] = '\0';
}

static void About_voidNum(char *out, u16 v)
{
	char t[6];
	u8 n = 0, i = 0;
	do
	{
		t[n++] = (char)('0' + v % 10u);
		v /= 10u;
	} while (v);
	while (n)
	{
		out[i++] = t[--n];
	}
	out[i] = '\0';
}

void About_voidEnter(void)
{
	char b[24];
	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("About"), TRUE, NULL_PTR);
	UI_voidClearContent();

	strcpy_P(b, PSTR("v1.0  AVR GSM Phone"));
	About_voidLine(0, PSTR("Firmware"), b);
	strcpy_P(b, PSTR("ATmega32A @ 16 MHz"));
	About_voidLine(1, PSTR("MCU"), b);
	strcpy_P(b, PSTR("ILI9341  ID 0x"));
	About_voidHex(&b[14], g_status.lcdId);
	About_voidLine(2, PSTR("Display"), b);
	strcpy_P(b, g_status.modemOk ? PSTR("SIM800L  ready") : PSTR("not responding"));
	About_voidLine(3, PSTR("Modem"), b);
	if (!g_status.modemOk || (GSM_u8GetImei(b) != E_OK))
	{
		strcpy_P(b, PSTR("-"));
	}
	About_voidLine(4, PSTR("IMEI"), b);
	About_voidLine(5, PSTR("Operator"), g_status.op[0] ? g_status.op : "-");
	About_voidNum(b, g_status.rssi);
	strcat_P(b, PSTR(" / 31  ("));
	About_voidNum(&b[strlen(b)], g_status.bars);
	strcat_P(b, PSTR("/4)"));
	About_voidLine(6, PSTR("Signal"), b);
	About_voidNum(b, g_status.battMv);
	strcat_P(b, PSTR(" mV"));
	About_voidLine(7, PSTR("Battery"), b);
	About_voidNum(b, PB_u8Count());
	strcat_P(b, PSTR(" / 20"));
	About_voidLine(8, PSTR("Contacts"), b);
	GFX_voidDrawStringCentered_P(0, TFT_W, 290, PSTR("AAST - Embedded Systems ECE5206"), C_GRAY, C_BG, 1);
}

void About_voidTouch(s16 x, s16 y)
{
	if (UI_u8TitleHit(x, y) == 1u)
	{
		UI_voidGoTo(SCR_SETTINGS);
	}
}

void About_voidTick(void)
{
}

/*============================== CALIBRATE =================================*/
static const s16 CAL_as16Pt[3][2] PROGMEM = {{20, 20}, {220, 20}, {20, 300}};
static u16 CAL_au16Raw[3][2];
static u8 CAL_u8Step;
static u8 CAL_u8Count;
static u32 CAL_u32SumX, CAL_u32SumY;
static u8 CAL_u8WaitRelease; /* ignore touch until finger lifted */
static u8 CAL_u8ReleaseCnt;

static void Calibrate_voidCross(u8 i, u16 c)
{
	s16 x = (s16)pgm_read_word(&CAL_as16Pt[i][0]);
	s16 y = (s16)pgm_read_word(&CAL_as16Pt[i][1]);
	GFX_voidDrawHLine((s16)(x - 12), y, 25, c);
	GFX_voidDrawVLine(x, (s16)(y - 12), 25, c);
	GFX_voidFillRect((s16)(x - 1), (s16)(y - 1), 3, 3, (c == C_BLACK) ? C_BLACK : C_RED);
}

void Calibrate_voidEnter(void)
{
	CAL_u8Step = 0;
	CAL_u8Count = 0;
	CAL_u8WaitRelease = 1;
	CAL_u8ReleaseCnt = 0;
	CAL_u32SumX = CAL_u32SumY = 0;
	GFX_voidFillScreen(C_BLACK);
	GFX_voidDrawStringCentered_P(0, TFT_W, 130, PSTR("Touch calibration"), C_WHITE, C_BLACK, 2);
	GFX_voidDrawStringCentered_P(0, TFT_W, 158, PSTR("Press each cross with a stylus"), C_SUBTEXT, C_BLACK, 1);
	GFX_voidDrawStringCentered_P(0, TFT_W, 172, PSTR("and lift"), C_SUBTEXT, C_BLACK, 1);
	Calibrate_voidCross(0, C_WHITE);
}

static s32 Calibrate_s32Edge(s32 rA, s32 rB, s32 pA, s32 pB, s32 target)
{
	/* raw value at screen coordinate 'target', from two measured points */
	s32 v = rA + (rB - rA) * (target - pA) / (pB - pA);
	if (v < 0)
	{
		v = 0;
	}
	if (v > 1023)
	{
		v = 1023;
	}
	return v;
}

static void Calibrate_voidFinish(void)
{
	TOUCH_Calib_t cal;
	u16(*r)[2] = CAL_au16Raw;
	s16 dxRawX = (s16)(r[1][0] - r[0][0]); /* raw X change moving along screen X */
	s16 dxRawY = (s16)(r[1][1] - r[0][1]);
	if (dxRawX < 0)
	{
		dxRawX = (s16)-dxRawX;
	}
	if (dxRawY < 0)
	{
		dxRawY = (s16)-dxRawY;
	}
	cal.swapXY = (dxRawY > dxRawX) ? 1u : 0u;
	if (cal.swapXY)
	{
		for (u8 i = 0; i < 3u; i++)
		{
			u16 t = r[i][0];
			r[i][0] = r[i][1];
			r[i][1] = t;
		}
	}
	cal.rawX0 = (u16)Calibrate_s32Edge(r[0][0], r[1][0], 20, 220, 0);
	cal.rawX1 = (u16)Calibrate_s32Edge(r[0][0], r[1][0], 20, 220, TFT_W - 1);
	cal.rawY0 = (u16)Calibrate_s32Edge(r[0][1], r[2][1], 20, 300, 0);
	cal.rawY1 = (u16)Calibrate_s32Edge(r[0][1], r[2][1], 20, 300, TFT_H - 1);
	TOUCH_voidSetCalibration(&cal);
	ST_voidSaveCalibration(&cal);
	UI_voidGoTo((g_returnScreen == SCR_SETTINGS) ? SCR_SETTINGS : SCR_HOME);
	UI_voidToast_P(PSTR("Touch calibrated"));
}

void Calibrate_voidPoll(void)
{
	u16 rx, ry;
	u8 pressed = TOUCH_u8ReadRaw(&rx, &ry);
	if (CAL_u8WaitRelease)
	{
		if (pressed)
		{
			CAL_u8ReleaseCnt = 0;
		}
		else if (++CAL_u8ReleaseCnt >= 5u)
		{
			CAL_u8WaitRelease = 0;
		}
		return;
	}
	if (pressed)
	{
		if (CAL_u8Count < 16u)
		{
			CAL_u32SumX += rx;
			CAL_u32SumY += ry;
			CAL_u8Count++;
		}
		return;
	}
	if (CAL_u8Count >= 4u) /* released after a real press */
	{
		CAL_au16Raw[CAL_u8Step][0] = (u16)(CAL_u32SumX / CAL_u8Count);
		CAL_au16Raw[CAL_u8Step][1] = (u16)(CAL_u32SumY / CAL_u8Count);
		Calibrate_voidCross(CAL_u8Step, C_BLACK);
		CAL_u8Step++;
		if (CAL_u8Step >= 3u)
		{
			Calibrate_voidFinish();
			return;
		}
		Calibrate_voidCross(CAL_u8Step, C_WHITE);
		CAL_u8WaitRelease = 1;
		CAL_u8ReleaseCnt = 0;
	}
	CAL_u8Count = 0;
	CAL_u32SumX = CAL_u32SumY = 0;
}

void Calibrate_voidTouch(s16 x, s16 y)
{
	(void)x;
	(void)y;
}
void Calibrate_voidTick(void)
{
}
