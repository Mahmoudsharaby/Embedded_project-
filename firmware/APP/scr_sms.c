/******************************************************************************
 * File        : scr_sms.c
 * Layer       : APP
 * Description : SMS inbox (paged list), message viewer and composer.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../utilities/Marocs.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "theme.h"
#include "ui.h"
#include "textinput.h"

/*============================== INBOX =====================================*/
typedef struct
{
	u8 index;
	u8 unread;
	char sender[GSM_NUM_LEN];
	char preview[22];
} InboxItem_t;

static InboxItem_t INBOX_astItem[LIST_ROWS];
static u8 INBOX_u8Count = 0;
static u8 INBOX_u8Total = 0;
static u8 INBOX_u8Page = 0;
static u8 INBOX_u8Seen = 0;

static u8 Inbox_u8Collect(const GSM_SmsHeader_t *h, const char *text)
{
	if ((INBOX_u8Seen >= (u8)(INBOX_u8Page * LIST_ROWS)) && (INBOX_u8Count < LIST_ROWS))
	{
		InboxItem_t *it = &INBOX_astItem[INBOX_u8Count++];
		it->index = h->index;
		it->unread = h->unread;
		strncpy(it->sender, h->sender, GSM_NUM_LEN - 1u);
		it->sender[GSM_NUM_LEN - 1u] = '\0';
		strncpy(it->preview, text, sizeof it->preview - 1u);
		it->preview[sizeof it->preview - 1u] = '\0';
	}
	INBOX_u8Seen++;
	return TRUE; /* keep going to count all */
}

static void Inbox_voidDrawList(void)
{
	char name[GSM_NUM_LEN];
	GFX_voidFillRect(0, CONTENT_Y, TFT_W, FOOTER_Y - CONTENT_Y, C_BG);
	if (INBOX_u8Count == 0u)
	{
		GFX_voidDrawStringCentered_P(0, TFT_W, 150, g_status.modemOk ? PSTR("No messages") : PSTR("Modem not ready"),
		                             C_SUBTEXT, C_BG, 2);
	}
	for (u8 i = 0; i < INBOX_u8Count; i++)
	{
		s16 y = (s16)(LIST_Y + i * LIST_ROW_H);
		const InboxItem_t *it = &INBOX_astItem[i];
		if (it->unread)
		{
			GFX_voidFillCircle(10, (s16)(y + 13), 4, C_BLUE);
		}
		UI_voidDisplayName(it->sender, name);
		GFX_voidDrawLineBidi(22, 17 * 12, (s16)(y + 6), name, 17, it->unread ? C_TEXT : C_SUBTEXT, C_BG, 2);
		GFX_voidDrawLineBidi(22, 21 * 6, (s16)(y + 28), it->preview, 21, C_SUBTEXT, C_BG, 1);
		GFX_voidDrawHLine(10, (s16)(y + LIST_ROW_H - 1), 220, C_DIVIDER);
	}
	UI_voidDrawFooter(INBOX_u8Page, (u8)((INBOX_u8Total + LIST_ROWS - 1u) / LIST_ROWS));
}

void Inbox_voidReload(void)
{
	INBOX_u8Count = 0;
	INBOX_u8Seen = 0;
	GFX_voidFillRect(0, CONTENT_Y, TFT_W, FOOTER_Y - CONTENT_Y, C_BG);
	GFX_voidDrawStringCentered_P(0, TFT_W, 150, PSTR("Loading..."), C_SUBTEXT, C_BG, 2);
	if (g_status.modemOk)
	{
		(void)GSM_u8ListSms(Inbox_u8Collect);
	}
	INBOX_u8Total = INBOX_u8Seen;
	if ((INBOX_u8Count == 0u) && (INBOX_u8Page > 0u)) /* page vanished after delete */
	{
		INBOX_u8Page--;
		Inbox_voidReload();
		return;
	}
	Inbox_voidDrawList();
}

void Inbox_voidEnter(void)
{
	g_status.unread = 0;
	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("Messages"), TRUE, PSTR("New"));
	Inbox_voidReload();
}

void Inbox_voidTouch(s16 x, s16 y)
{
	u8 t = UI_u8TitleHit(x, y);
	if (t == 1u)
	{
		INBOX_u8Page = 0;
		UI_voidGoTo(SCR_HOME);
		return;
	}
	if (t == 2u)
	{
		Compose_voidStart("");
		return;
	}

	t = UI_u8FooterHit(x, y);
	if ((t == 1u) && (INBOX_u8Page > 0u))
	{
		INBOX_u8Page--;
		Inbox_voidReload();
		return;
	}
	if ((t == 2u) && ((u8)((INBOX_u8Page + 1u) * LIST_ROWS) < INBOX_u8Total))
	{
		INBOX_u8Page++;
		Inbox_voidReload();
		return;
	}

	if ((y >= LIST_Y) && (y < FOOTER_Y))
	{
		u8 row = (u8)((y - LIST_Y) / LIST_ROW_H);
		if (row < INBOX_u8Count)
		{
			g_sms.index = INBOX_astItem[row].index;
			UI_voidGoTo(SCR_SMS_READ);
		}
	}
}

void Inbox_voidTick(void)
{
}

/*============================== READ ======================================*/
static const Rect_t READ_stReply PROGMEM = {3, 270, 74, 44};
static const Rect_t READ_stCall PROGMEM = {83, 270, 74, 44};
static const Rect_t READ_stDelete PROGMEM = {163, 270, 74, 44};

void SmsRead_voidEnter(void)
{
	char name[GSM_NUM_LEN], t[18];
	Rect_t r;
	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("Message"), TRUE, NULL_PTR);
	UI_voidClearContent();
	GFX_voidDrawStringCentered_P(0, TFT_W, 150, PSTR("Loading..."), C_SUBTEXT, C_BG, 2);

	if (GSM_u8ReadSms(g_sms.index, &g_sms, g_text) != E_OK)
	{
		UI_voidToast_P(PSTR("Cannot read SMS"));
		UI_voidGoTo(SCR_INBOX);
		return;
	}
	UI_voidDisplayName(g_sms.sender, name);
	UI_voidDrawTitle(name, TRUE, NULL_PTR);
	UI_voidClearContent();

	strncpy(t, g_sms.time, 14);
	t[14] = '\0'; /* "yy/MM/dd,hh:mm" */
	if (t[8] == ',')
	{
		t[8] = ' ';
	}
	GFX_voidDrawString(8, CONTENT_Y + 6, t, C_SUBTEXT, C_BG, 1);
	if (strcmp(name, g_sms.sender) != 0)
	{
		GFX_voidDrawString(110, CONTENT_Y + 6, g_sms.sender, C_SUBTEXT, C_BG, 1);
	}
	GFX_voidDrawHLine(8, CONTENT_Y + 18, 224, C_DIVIDER);
	UI_voidDrawWrapped(8, CONTENT_Y + 26, 228, 264, g_text, C_TEXT, C_BG, 2);

	memcpy_P(&r, &READ_stReply, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Reply"), C_BLUE, C_WHITE, 2);
	memcpy_P(&r, &READ_stCall, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Call"), C_GREEN, C_WHITE, 2);
	memcpy_P(&r, &READ_stDelete, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Del"), C_RED, C_WHITE, 2);
}

void SmsRead_voidTouch(s16 x, s16 y)
{
	Rect_t r;
	if (UI_u8TitleHit(x, y) == 1u)
	{
		UI_voidGoTo(SCR_INBOX);
		return;
	}
	memcpy_P(&r, &READ_stReply, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		Compose_voidStart(g_sms.sender);
		return;
	}
	memcpy_P(&r, &READ_stCall, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidStartCall(g_sms.sender);
		return;
	}
	memcpy_P(&r, &READ_stDelete, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidToast_P((GSM_u8DeleteSms(g_sms.index) == E_OK) ? PSTR("Message deleted") : PSTR("Delete failed"));
		UI_voidGoTo(SCR_INBOX);
	}
}

void SmsRead_voidTick(void)
{
}

/*============================== COMPOSE ===================================*/
#define COMP_TO_Y  56
#define COMP_TO_H  30
#define COMP_TXT_Y 88
#define COMP_TXT_H 62

static TextInput_t COMP_stNum;
static TextInput_t COMP_stTxt;
static u8 COMP_u8Focus = 1; /* 0 = number, 1 = text */
static Screen_t COMP_eReturn = SCR_INBOX;

static TextInput_t *Compose_pstActive(void)
{
	return COMP_u8Focus ? &COMP_stTxt : &COMP_stNum;
}

static void Compose_voidDrawTo(void)
{
	u16 bg = COMP_u8Focus ? C_BG : C_PANEL;
	u8 len = COMP_stNum.len;
	const char *p = g_number;
	GFX_voidFillRect(0, COMP_TO_Y, TFT_W, COMP_TO_H, bg);
	GFX_voidDrawString_P(6, COMP_TO_Y + 8, PSTR("To:"), C_SUBTEXT, bg, 2);
	if (len > 15u)
	{
		p += len - 15u;
	}
	GFX_voidDrawString(48, COMP_TO_Y + 8, p, C_TEXT, bg, 2);
	if (!COMP_u8Focus)
	{
		GFX_voidFillRect((s16)(48 + MIN(len, 15u) * 12u), COMP_TO_Y + 23, 10, 2, C_ACCENT);
	}
}

static void Compose_voidDrawText(void)
{
	u16 bg = COMP_u8Focus ? C_PANEL : C_BG;
	char cnt[8];
	u8 n = COMP_stTxt.len, i = 0;
	KBD_voidDrawText(COMP_TXT_Y, COMP_TXT_H, &COMP_stTxt, 3, bg);
	if (n >= 100u)
	{
		cnt[i++] = (char)('0' + n / 100u);
	}
	if (n >= 10u)
	{
		cnt[i++] = (char)('0' + (n / 10u) % 10u);
	}
	cnt[i++] = (char)('0' + n % 10u);
	strcpy_P(&cnt[i], PSTR("/160"));
	GFX_voidDrawString((s16)(TFT_W - 6 - GFX_u16TextWidth((u8)strlen(cnt), 1)), COMP_TXT_Y + COMP_TXT_H - 9, cnt,
	                   C_SUBTEXT, bg, 1);
	if (COMP_u8Focus)
	{
		GFX_voidDrawString_P(6, COMP_TXT_Y + COMP_TXT_H - 9, TI_pcModeName(&COMP_stTxt), C_ACCENT, bg, 1);
	}
}

void Compose_voidStart(const char *number)
{
	if (number != g_number)
	{
		strncpy(g_number, number, GSM_NUM_LEN - 1u);
		g_number[GSM_NUM_LEN - 1u] = '\0';
	}
	g_text[0] = '\0';
	TI_voidInit(&COMP_stNum, g_number, GSM_NUM_LEN - 1u, TI_MODE_PHONE);
	TI_voidInit(&COMP_stTxt, g_text, GSM_SMS_LEN - 1u, TI_MODE_CAPS1);
	COMP_u8Focus = (g_number[0] != '\0') ? 1u : 0u;
	if (g_screen != SCR_SMS_COMPOSE)
	{
		COMP_eReturn = g_screen;
	}
	UI_voidGoTo(SCR_SMS_COMPOSE);
}

void Compose_voidEnter(void)
{
	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("New SMS"), TRUE, PSTR("Send"));
	GFX_voidFillRect(0, CONTENT_Y, TFT_W, TFT_H - CONTENT_Y, C_BG);
	Compose_voidDrawTo();
	Compose_voidDrawText();
	KBD_voidDraw(Compose_pstActive());
}

void Compose_voidTouch(s16 x, s16 y)
{
	u8 t = UI_u8TitleHit(x, y), k;
	if (t == 1u)
	{
		UI_voidGoTo(COMP_eReturn);
		return;
	}
	if (t == 2u)
	{
		if ((g_number[0] == '\0') || (g_text[0] == '\0'))
		{
			UI_voidToast_P(PSTR("Number and text needed"));
			return;
		}
		UI_voidToast_P(PSTR("Sending..."));
		if (GSM_u8SendSms(g_number, g_text) == E_OK)
		{
			UI_voidGoTo(COMP_eReturn);
			UI_voidToast_P(PSTR("Message sent"));
		}
		else
		{
			UI_voidToast_P(PSTR("Send failed"));
		}
		return;
	}
	if ((y >= COMP_TO_Y) && (y < (COMP_TO_Y + COMP_TO_H)) && COMP_u8Focus)
	{
		COMP_u8Focus = 0;
		Compose_voidDrawTo();
		Compose_voidDrawText();
		KBD_voidDraw(&COMP_stNum);
		return;
	}
	if ((y >= COMP_TXT_Y) && (y < (COMP_TXT_Y + COMP_TXT_H)) && !COMP_u8Focus)
	{
		COMP_u8Focus = 1;
		Compose_voidDrawTo();
		Compose_voidDrawText();
		KBD_voidDraw(&COMP_stTxt);
		return;
	}
	k = KBD_u8Hit(x, y);
	if (k != 0xFFu)
	{
		TextInput_t *ti = Compose_pstActive();
		u8 oldMode = ti->mode;
		if (TI_u8Key(ti, k))
		{
			if (COMP_u8Focus)
			{
				Compose_voidDrawText();
			}
			else
			{
				Compose_voidDrawTo();
			}
			if (ti->mode != oldMode)
			{
				KBD_voidDraw(ti);
			}
		}
	}
}

void Compose_voidTick(void)
{
	if (TI_u8Tick(&COMP_stTxt) && COMP_u8Focus)
	{
		Compose_voidDrawText();
	}
}
