/******************************************************************************
 * File        : ui_widgets.c
 * Layer       : APP
 * Description : Reusable UI pieces: status bar, title bar, buttons, keypad
 *               grid, list footer, wrapped text and simple vector icons.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "theme.h"
#include "ui.h"

const char UI_acKeyChars[12] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '*', '0', '#'};

static const char UI_s1[] PROGMEM = "1";
static const char UI_s2[] PROGMEM = "2";
static const char UI_s3[] PROGMEM = "3";
static const char UI_s4[] PROGMEM = "4";
static const char UI_s5[] PROGMEM = "5";
static const char UI_s6[] PROGMEM = "6";
static const char UI_s7[] PROGMEM = "7";
static const char UI_s8[] PROGMEM = "8";
static const char UI_s9[] PROGMEM = "9";
static const char UI_sS[] PROGMEM = "*";
static const char UI_s0[] PROGMEM = "0";
static const char UI_sH[] PROGMEM = "#";
static const char *const UI_apcKeyMain[12] PROGMEM = {UI_s1, UI_s2, UI_s3, UI_s4, UI_s5, UI_s6,
                                                      UI_s7, UI_s8, UI_s9, UI_sS, UI_s0, UI_sH};

const char *UI_pcKeyMain(u8 key)
{
	return (const char *)pgm_read_ptr(&UI_apcKeyMain[key]);
}

extern u32 g_toastUntil;
extern char g_toast[24];

u8 UI_u8Hit(const Rect_t *r, s16 x, s16 y)
{
	return ((x >= r->x) && (x < (r->x + r->w)) && (y >= r->y) && (y < (r->y + r->h))) ? TRUE : FALSE;
}

void UI_voidFormatTime(char *out, u8 h, u8 m)
{
	out[0] = (char)('0' + h / 10u);
	out[1] = (char)('0' + h % 10u);
	out[2] = ':';
	out[3] = (char)('0' + m / 10u);
	out[4] = (char)('0' + m % 10u);
	out[5] = '\0';
}

void UI_voidDrawU8(s16 x, s16 y, u8 v, u16 fg, u16 bg, u8 size)
{
	char b[4];
	u8 i = 0;
	if (v >= 100u)
	{
		b[i++] = (char)('0' + v / 100u);
	}
	if (v >= 10u)
	{
		b[i++] = (char)('0' + (v / 10u) % 10u);
	}
	b[i++] = (char)('0' + v % 10u);
	b[i] = '\0';
	GFX_voidDrawString(x, y, b, fg, bg, size);
}

/*------------------------------ status bar -------------------------------*/
void UI_voidDrawStatusBar(void)
{
	char t[6];
	u8 pct;
	s16 i;

	GFX_voidFillRect(0, 0, TFT_W, STATUS_H, C_STATUS);

	/* signal bars */
	for (i = 0; i < 4; i++)
	{
		s16 h = (s16)(4 + 3 * i);
		GFX_voidFillRect((s16)(4 + 6 * i), (s16)(16 - h), 4, h, (i < (s16)g_status.bars) ? C_TEXT : C_GRAY);
	}

	if (SYSTICK_u32Millis() < g_toastUntil)
	{
		GFX_voidFillRect(30, 2, 168, 16, C_ACCENT);
		GFX_voidDrawStringCentered(30, 168, 6, g_toast, C_BLACK, C_ACCENT, 1);
	}
	else if (!g_status.modemOk)
	{
		GFX_voidDrawString_P(32, 6, PSTR("No modem"), C_RED, C_STATUS, 1);
	}
	else
	{
		GFX_voidDrawStringN(32, 6, g_status.op[0] ? g_status.op : "Searching", 13, C_SUBTEXT, C_STATUS, 1);
	}

	/* time */
	if (g_status.timeValid)
	{
		UI_voidFormatTime(t, g_status.hour, g_status.min);
	}
	else
	{
		strcpy_P(t, PSTR("--:--"));
	}
	GFX_voidDrawString(172, 6, t, C_TEXT, C_STATUS, 1);

	/* battery 3.3 V = 0 %, 4.2 V = 100 % */
	if (g_status.battMv <= 3300u)
	{
		pct = 0;
	}
	else if (g_status.battMv >= 4200u)
	{
		pct = 100;
	}
	else
	{
		pct = (u8)(((u32)(g_status.battMv - 3300u) * 100u) / 900u);
	}
	GFX_voidDrawRect(208, 5, 24, 11, C_TEXT);
	GFX_voidFillRect(232, 8, 2, 5, C_TEXT);
	GFX_voidFillRect(210, 7, (s16)((pct * 20u) / 100u), 7, (pct > 30u) ? C_GREEN : (pct > 15u) ? C_ORANGE : C_RED);
}

/*------------------------------ title bar --------------------------------*/
static void UI_voidTitleCommon(u8 back, const char *actionP)
{
	GFX_voidFillRect(0, TITLE_Y, TFT_W, TITLE_H, C_PANEL);
	if (back)
	{
		GFX_voidDrawChar(12, TITLE_Y + 5, '<', C_ACCENT, C_PANEL, 3);
	}
	if (actionP)
	{
		u8 len = (u8)strlen_P(actionP);
		GFX_voidDrawString_P((s16)(TFT_W - 8 - GFX_u16TextWidth(len, 2)), TITLE_Y + 9, actionP, C_ACCENT, C_PANEL, 2);
	}
}

void UI_voidDrawTitle_P(const char *titleP, u8 back, const char *actionP)
{
	UI_voidTitleCommon(back, actionP);
	GFX_voidDrawStringCentered_P(44, 152, TITLE_Y + 9, titleP, C_TEXT, C_PANEL, 2);
}

void UI_voidDrawTitle(const char *title, u8 back, const char *actionP)
{
	UI_voidTitleCommon(back, actionP);
	GFX_voidDrawStringCentered(44, 152, TITLE_Y + 9, title, C_TEXT, C_PANEL, 2);
}

u8 UI_u8TitleHit(s16 x, s16 y)
{
	if ((y < TITLE_Y) || (y >= (TITLE_Y + TITLE_H)))
	{
		return 0;
	}
	if (x < 52)
	{
		return 1;
	}
	if (x > 168)
	{
		return 2;
	}
	return 0;
}

void UI_voidClearContent(void)
{
	GFX_voidFillRect(0, CONTENT_Y, TFT_W, TFT_H - CONTENT_Y, C_BG);
}

/*------------------------------ buttons ----------------------------------*/
void UI_voidDrawButton_P(const Rect_t *r, const char *labelP, u16 bg, u16 fg, u8 size)
{
	GFX_voidFillRoundRect(r->x, r->y, r->w, r->h, 8, bg);
	GFX_voidDrawStringCentered_P(r->x, r->w, (s16)(r->y + (r->h - (s16)GFX_CHAR_H(size)) / 2 + size / 2), labelP, fg,
	                             bg, size);
}

void UI_voidDrawKey(s16 x, s16 y, s16 w, s16 h, const char *mainP, const char *subP, u16 bg, u8 mainSize)
{
	s16 mainH = (s16)(7 * mainSize);
	s16 total = (subP && pgm_read_byte(subP)) ? (s16)(mainH + 4 + 7) : mainH;
	s16 ty = (s16)(y + (h - total) / 2);
	GFX_voidFillRoundRect(x, y, w, h, 6, bg);
	GFX_voidDrawStringCentered_P(x, w, ty, mainP, C_TEXT, bg, mainSize);
	if (subP && pgm_read_byte(subP))
	{
		GFX_voidDrawStringCentered_P(x, w, (s16)(ty + mainH + 4), subP, C_SUBTEXT, bg, 1);
	}
}

/*------------------------------ keypad grid ------------------------------*/
#define GRID_X0    3
#define GRID_KEY_W 74
#define GRID_GAP_X 6

void UI_voidGridRect(s16 top, s16 keyH, s16 gap, u8 key, Rect_t *r)
{
	r->x = (s16)(GRID_X0 + (key % 3u) * (GRID_KEY_W + GRID_GAP_X));
	r->y = (s16)(top + (key / 3u) * (keyH + gap));
	r->w = GRID_KEY_W;
	r->h = keyH;
}

u8 UI_u8GridHit(s16 top, s16 keyH, s16 gap, s16 x, s16 y)
{
	Rect_t r;
	for (u8 k = 0; k < 12u; k++)
	{
		UI_voidGridRect(top, keyH, gap, k, &r);
		if (UI_u8Hit(&r, x, y))
		{
			return k;
		}
	}
	return 0xFFu;
}

/*------------------------------ list footer ------------------------------*/
void UI_voidDrawFooter(u8 page, u8 pages)
{
	char b[8];
	u8 i = 0;
	GFX_voidFillRect(0, FOOTER_Y, TFT_W, TFT_H - FOOTER_Y, C_PANEL);
	GFX_voidDrawString_P(6, FOOTER_Y + 4, PSTR("< Prev"), (page > 0u) ? C_ACCENT : C_GRAY, C_PANEL, 2);
	GFX_voidDrawString_P(158, FOOTER_Y + 4, PSTR("Next >"), ((u8)(page + 1u) < pages) ? C_ACCENT : C_GRAY, C_PANEL, 2);
	if (pages == 0u)
	{
		pages = 1;
	}
	b[i++] = (char)('1' + page);
	b[i++] = '/';
	b[i++] = (char)('0' + pages);
	b[i] = '\0';
	GFX_voidDrawStringCentered(88, 64, FOOTER_Y + 8, b, C_SUBTEXT, C_PANEL, 1);
}

u8 UI_u8FooterHit(s16 x, s16 y)
{
	if (y < FOOTER_Y)
	{
		return 0;
	}
	if (x < 90)
	{
		return 1;
	}
	if (x > 150)
	{
		return 2;
	}
	return 0;
}

/*------------------------------ wrapped text -----------------------------*/
void UI_voidDrawWrapped(s16 x, s16 y, s16 w, s16 maxY, const char *text, u16 fg, u16 bg, u8 size)
{
	u8 cols = (u8)(w / (s16)GFX_CHAR_W(size));
	while (*text && ((y + (s16)GFX_CHAR_H(size)) <= maxY))
	{
		u8 n = 0, brk = 0;
		while (text[n] && (text[n] != '\n') && (n < cols))
		{
			if (text[n] == ' ')
			{
				brk = n;
			}
			n++;
		}
		if (text[n] && (text[n] != '\n') && (text[n] != ' ') && brk)
		{
			n = brk;
		}                                                     /* word wrap */
		GFX_voidDrawLineBidi(x, w, y, text, n, fg, bg, size); /* handles Arabic right-to-left */
		text += n;
		while ((*text == ' ') || (*text == '\n'))
		{
			text++;
		}
		y += (s16)(GFX_CHAR_H(size) + 2);
	}
}

/*------------------------------ icons ------------------------------------*/
void UI_voidIconPhone(s16 cx, s16 cy, u16 c, u16 bg)
{
	/* classic handset: thick arc with ear- and mouth-piece, tilted 45 deg */
	static const s8 arc[9][2] PROGMEM = {{-13, -13}, {-14, -7}, {-13, -1}, {-10, 5}, {-5, 10},
	                                     {1, 13},    {7, 14},   {13, 13},  {-9, 8}};
	(void)bg;
	for (u8 i = 0; i < 8u; i++)
	{
		GFX_voidFillCircle((s16)(cx + (s8)pgm_read_byte(&arc[i][0])), (s16)(cy + (s8)pgm_read_byte(&arc[i][1])), 5, c);
	}
	GFX_voidFillRoundRect((s16)(cx - 19), (s16)(cy - 20), 15, 12, 5, c); /* ear-piece  */
	GFX_voidFillRoundRect((s16)(cx + 8), (s16)(cy + 4), 12, 15, 5, c);   /* mouth-piece */
}

void UI_voidIconMail(s16 cx, s16 cy, u16 c, u16 bg)
{
	GFX_voidFillRect((s16)(cx - 20), (s16)(cy - 14), 40, 28, c);
	for (s16 d = 0; d < 2; d++)
	{
		GFX_voidDrawLine((s16)(cx - 20), (s16)(cy - 14 + d), cx, (s16)(cy + 2 + d), bg);
		GFX_voidDrawLine(cx, (s16)(cy + 2 + d), (s16)(cx + 19), (s16)(cy - 14 + d), bg);
	}
}

void UI_voidIconPerson(s16 cx, s16 cy, u16 c, u16 bg)
{
	GFX_voidFillCircle(cx, (s16)(cy - 9), 8, c);
	GFX_voidFillCircle(cx, (s16)(cy + 18), 16, c);
	GFX_voidFillRect((s16)(cx - 17), (s16)(cy + 18), 35, 18, bg);
}

void UI_voidIconGear(s16 cx, s16 cy, u16 c, u16 bg)
{
	static const s8 off[8][2] PROGMEM = {{16, 0},  {11, 11},   {0, 16},  {-11, 11},
	                                     {-16, 0}, {-11, -11}, {0, -16}, {11, -11}};
	GFX_voidFillCircle(cx, cy, 13, c);
	for (u8 i = 0; i < 8u; i++)
	{
		s8 dx = (s8)pgm_read_byte(&off[i][0]);
		s8 dy = (s8)pgm_read_byte(&off[i][1]);
		GFX_voidFillRect((s16)(cx + dx - 3), (s16)(cy + dy - 3), 7, 7, c);
	}
	GFX_voidFillCircle(cx, cy, 5, bg);
}

/*------------------------------ multi-tap keyboard -----------------------*/
void KBD_voidDrawKey(const TextInput_t *t, u8 k, u16 bg)
{
	Rect_t r;
	char lbl[6], sub[5];
	u8 numeric = (t->mode == TI_MODE_DIGITS) || (t->mode == TI_MODE_PHONE);
	u8 size = 2;

	UI_voidGridRect(KBD_TOP, KBD_KEY_H, KBD_GAP, k, &r);
	sub[0] = '\0';
	if (k == 11u)
	{
		strcpy_P(lbl, PSTR("Del"));
	}
	else if (k == 9u)
	{
		if (t->mode == TI_MODE_PHONE)
		{
			strcpy_P(lbl, PSTR("+"));
			size = 3;
		}
		else
		{
			strcpy_P(lbl, PSTR("Aa"));
			strcpy_P(sub, TI_pcModeName(t));
		}
	}
	else if (numeric)
	{
		lbl[0] = UI_acKeyChars[k];
		lbl[1] = '\0';
		size = 3;
	}
	else if (k == 10u)
	{
		strcpy_P(lbl, PSTR("spc"));
		sub[0] = '0';
		sub[1] = '\0';
	}
	else
	{
		u8 n = 0;
		const char *set = TI_pcKeyLetters(k);
		char c;
		while (((c = (char)pgm_read_byte(set++)) != 0) && (n < 4u))
		{
			if ((c >= '0') && (c <= '9'))
			{
				break;
			}
			if ((t->mode == TI_MODE_UPPER) && (c >= 'a') && (c <= 'z'))
			{
				c = (char)(c - 32);
			}
			lbl[n++] = c;
		}
		lbl[n] = '\0';
		sub[0] = UI_acKeyChars[k];
		sub[1] = '\0';
	}

	GFX_voidFillRoundRect(r.x, r.y, r.w, r.h, 6, bg);
	if (sub[0])
	{
		GFX_voidDrawStringCentered(r.x, r.w, (s16)(r.y + 6), lbl, C_TEXT, bg, size);
		GFX_voidDrawStringCentered(r.x, r.w, (s16)(r.y + 26), sub, C_SUBTEXT, bg, 1);
	}
	else
	{
		GFX_voidDrawStringCentered(r.x, r.w, (s16)(r.y + (r.h - 7 * size) / 2), lbl, C_TEXT, bg, size);
	}
}

void KBD_voidDraw(const TextInput_t *t)
{
	for (u8 k = 0; k < 12u; k++)
	{
		KBD_voidDrawKey(t, k, C_KEY);
	}
}

u8 KBD_u8Hit(s16 x, s16 y)
{
	return UI_u8GridHit(KBD_TOP, KBD_KEY_H, KBD_GAP, x, y);
}

void KBD_voidDrawText(s16 y, s16 h, const TextInput_t *t, u8 lines, u16 bg)
{
	const u8 cols = 19; /* (240 - 12) / 12 at size 2 */
	u8 len = t->len;
	u8 total = (u8)(len / cols + 1u);
	u8 first = (total > lines) ? (u8)(total - lines) : 0u;
	u16 start = (u16)first * cols;

	GFX_voidFillRect(0, y, TFT_W, h, bg);
	for (u8 l = 0; l < lines; l++)
	{
		u16 off = start + (u16)l * cols;
		s16 ly = (s16)(y + 6 + l * 18);
		if (off > len)
		{
			break;
		}
		GFX_voidDrawStringN(6, ly, t->buf + off, cols, C_TEXT, bg, 2);
		if ((off + cols) > len) /* line holding the cursor */
		{
			u8 cpos = (u8)(len - off);
			if ((t->pendKey >= 0) && cpos)
			{
				GFX_voidDrawChar((s16)(6 + (cpos - 1u) * 12u), ly, t->buf[len - 1u], C_BLACK, C_ACCENT, 2);
			}
			else if (cpos < cols)
			{
				GFX_voidFillRect((s16)(6 + cpos * 12u), (s16)(ly + 15), 10, 2, C_ACCENT);
			}
		}
	}
}
