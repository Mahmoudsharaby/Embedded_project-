/******************************************************************************
 * File        : scr_contacts.c
 * Layer       : APP
 * Description : Contacts list, contact details and new-contact editor.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "theme.h"
#include "storage.h"
#include "ui.h"
#include "textinput.h"

/*============================== LIST ======================================*/
static u8 CL_u8Page = 0;

static void Contacts_voidDrawList(void)
{
	Contact_t c;
	u8 n = PB_u8Count();
	GFX_voidFillRect(0, CONTENT_Y, TFT_W, FOOTER_Y - CONTENT_Y, C_BG);
	if (n == 0u)
	{
		GFX_voidDrawStringCentered_P(0, TFT_W, 140, PSTR("No contacts"), C_SUBTEXT, C_BG, 2);
		GFX_voidDrawStringCentered_P(0, TFT_W, 166, PSTR("Tap + to add one"), C_SUBTEXT, C_BG, 1);
	}
	for (u8 i = 0; i < LIST_ROWS; i++)
	{
		s16 y = (s16)(LIST_Y + i * LIST_ROW_H);
		char ini[2];
		if (!PB_u8Get((u8)(CL_u8Page * LIST_ROWS + i), &c))
		{
			break;
		}
		ini[0] = c.name[0];
		ini[1] = '\0';
		if ((ini[0] >= 'a') && (ini[0] <= 'z'))
		{
			ini[0] = (char)(ini[0] - 32);
		}
		GFX_voidFillCircle(24, (s16)(y + 23), 17, C_PANEL);
		GFX_voidDrawString(18, (s16)(y + 15), ini, C_ACCENT, C_PANEL, 2);
		GFX_voidDrawString(52, (s16)(y + 7), c.name, C_TEXT, C_BG, 2);
		GFX_voidDrawString(52, (s16)(y + 29), c.number, C_SUBTEXT, C_BG, 1);
		GFX_voidDrawHLine(52, (s16)(y + LIST_ROW_H - 1), 180, C_DIVIDER);
	}
	UI_voidDrawFooter(CL_u8Page, (u8)((n + LIST_ROWS - 1u) / LIST_ROWS));
}

void Contacts_voidEnter(void)
{
	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("Contacts"), TRUE, PSTR("+"));
	Contacts_voidDrawList();
}

void Contacts_voidTouch(s16 x, s16 y)
{
	u8 t = UI_u8TitleHit(x, y);
	u8 n = PB_u8Count();
	if (t == 1u)
	{
		UI_voidGoTo(SCR_HOME);
		return;
	}
	if (t == 2u)
	{
		if (n >= PB_MAX)
		{
			UI_voidToast_P(PSTR("Phonebook full"));
		}
		else
		{
			UI_voidGoTo(SCR_CONTACT_EDIT);
		}
		return;
	}
	t = UI_u8FooterHit(x, y);
	if ((t == 1u) && (CL_u8Page > 0u))
	{
		CL_u8Page--;
		Contacts_voidDrawList();
		return;
	}
	if ((t == 2u) && ((u8)((CL_u8Page + 1u) * LIST_ROWS) < n))
	{
		CL_u8Page++;
		Contacts_voidDrawList();
		return;
	}
	if ((y >= LIST_Y) && (y < FOOTER_Y))
	{
		u8 sel = (u8)(CL_u8Page * LIST_ROWS + (y - LIST_Y) / LIST_ROW_H);
		if (sel < n)
		{
			g_contactSel = sel;
			UI_voidGoTo(SCR_CONTACT_VIEW);
		}
	}
}

void Contacts_voidTick(void)
{
}

/*============================== VIEW ======================================*/
static const Rect_t CV_stCall PROGMEM = {14, 214, 100, 48};
static const Rect_t CV_stSms PROGMEM = {126, 214, 100, 48};
static const Rect_t CV_stDel PROGMEM = {14, 270, 212, 40};
static Contact_t CV_stContact;
static u8 CV_u8Confirm = 0;

static void ContactView_voidDrawDelete(void)
{
	Rect_t r;
	memcpy_P(&r, &CV_stDel, sizeof r);
	UI_voidDrawButton_P(&r, CV_u8Confirm ? PSTR("Tap again to delete") : PSTR("Delete"),
	                    CV_u8Confirm ? C_ACCENT : C_RED, CV_u8Confirm ? C_BLACK : C_WHITE, CV_u8Confirm ? 1 : 2);
}

void ContactView_voidEnter(void)
{
	Rect_t r;
	char ini[2];
	CV_u8Confirm = 0;
	if (!PB_u8Get(g_contactSel, &CV_stContact))
	{
		UI_voidGoTo(SCR_CONTACTS);
		return;
	}
	UI_voidDrawStatusBar();
	UI_voidDrawTitle_P(PSTR("Contact"), TRUE, NULL_PTR);
	UI_voidClearContent();
	ini[0] = CV_stContact.name[0];
	ini[1] = '\0';
	if ((ini[0] >= 'a') && (ini[0] <= 'z'))
	{
		ini[0] = (char)(ini[0] - 32);
	}
	GFX_voidFillCircle(120, 100, 36, C_PANEL);
	GFX_voidDrawString(108, 84, ini, C_ACCENT, C_PANEL, 4);
	GFX_voidDrawStringCentered(0, TFT_W, 148, CV_stContact.name, C_TEXT, C_BG, 2);
	GFX_voidDrawStringCentered(0, TFT_W, 176, CV_stContact.number, C_SUBTEXT, C_BG, 2);
	memcpy_P(&r, &CV_stCall, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("Call"), C_GREEN, C_WHITE, 2);
	memcpy_P(&r, &CV_stSms, sizeof r);
	UI_voidDrawButton_P(&r, PSTR("SMS"), C_BLUE, C_WHITE, 2);
	ContactView_voidDrawDelete();
}

void ContactView_voidTouch(s16 x, s16 y)
{
	Rect_t r;
	if (UI_u8TitleHit(x, y) == 1u)
	{
		UI_voidGoTo(SCR_CONTACTS);
		return;
	}
	memcpy_P(&r, &CV_stCall, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		UI_voidStartCall(CV_stContact.number);
		return;
	}
	memcpy_P(&r, &CV_stSms, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		Compose_voidStart(CV_stContact.number);
		return;
	}
	memcpy_P(&r, &CV_stDel, sizeof r);
	if (UI_u8Hit(&r, x, y))
	{
		if (!CV_u8Confirm)
		{
			CV_u8Confirm = 1;
			ContactView_voidDrawDelete();
			return;
		}
		PB_voidDelete(g_contactSel);
		UI_voidGoTo(SCR_CONTACTS);
		UI_voidToast_P(PSTR("Contact deleted"));
	}
}

void ContactView_voidTick(void)
{
}

/*============================== EDIT ======================================*/
#define CE_FIELD_Y 60
#define CE_FIELD_H 30

static char CE_acName[PB_NAME_LEN];
static char CE_acNum[PB_NUM_LEN];
static TextInput_t CE_stTi;
static u8 CE_u8Step = 0; /* 0 = name, 1 = number */

static void ContactEdit_voidDrawField(void)
{
	KBD_voidDrawText(CE_FIELD_Y + 22, CE_FIELD_H, &CE_stTi, 1, C_PANEL);
	GFX_voidFillRect(0, CE_FIELD_Y + 22 + CE_FIELD_H, TFT_W, 10, C_BG);
	if (CE_u8Step == 0u)
	{
		GFX_voidDrawString_P(6, CE_FIELD_Y + 56, TI_pcModeName(&CE_stTi), C_ACCENT, C_BG, 1);
	}
}

static void ContactEdit_voidDrawStep(void)
{
	UI_voidDrawTitle_P(CE_u8Step ? PSTR("Number") : PSTR("Name"), TRUE, CE_u8Step ? PSTR("Save") : PSTR("Next"));
	GFX_voidFillRect(0, CONTENT_Y, TFT_W, TFT_H - CONTENT_Y, C_BG);
	GFX_voidDrawString_P(6, CE_FIELD_Y + 6, CE_u8Step ? PSTR("Phone number:") : PSTR("Contact name:"), C_SUBTEXT, C_BG,
	                     1);
	ContactEdit_voidDrawField();
	KBD_voidDraw(&CE_stTi);
}

void ContactEdit_voidEnter(void)
{
	CE_acName[0] = '\0';
	CE_acNum[0] = '\0';
	CE_u8Step = 0;
	TI_voidInit(&CE_stTi, CE_acName, PB_NAME_LEN - 1u, TI_MODE_CAPS1);
	UI_voidDrawStatusBar();
	ContactEdit_voidDrawStep();
}

void ContactEdit_voidTouch(s16 x, s16 y)
{
	u8 t = UI_u8TitleHit(x, y), k;
	if (t == 1u)
	{
		if (CE_u8Step)
		{
			CE_u8Step = 0;
			TI_voidInit(&CE_stTi, CE_acName, PB_NAME_LEN - 1u, TI_MODE_CAPS1);
			ContactEdit_voidDrawStep();
		}
		else
		{
			UI_voidGoTo(SCR_CONTACTS);
		}
		return;
	}
	if (t == 2u)
	{
		if (CE_u8Step == 0u)
		{
			if (CE_acName[0] == '\0')
			{
				UI_voidToast_P(PSTR("Enter a name"));
				return;
			}
			CE_u8Step = 1;
			TI_voidInit(&CE_stTi, CE_acNum, PB_NUM_LEN - 1u, TI_MODE_PHONE);
			ContactEdit_voidDrawStep();
		}
		else
		{
			if (CE_acNum[0] == '\0')
			{
				UI_voidToast_P(PSTR("Enter a number"));
				return;
			}
			if (PB_u8Add(CE_acName, CE_acNum))
			{
				UI_voidGoTo(SCR_CONTACTS);
				UI_voidToast_P(PSTR("Contact saved"));
			}
			else
			{
				UI_voidToast_P(PSTR("Phonebook full"));
			}
		}
		return;
	}
	k = KBD_u8Hit(x, y);
	if (k != 0xFFu)
	{
		u8 oldMode = CE_stTi.mode;
		if (TI_u8Key(&CE_stTi, k))
		{
			ContactEdit_voidDrawField();
			if (CE_stTi.mode != oldMode)
			{
				KBD_voidDraw(&CE_stTi);
			}
		}
	}
}

void ContactEdit_voidTick(void)
{
	if (TI_u8Tick(&CE_stTi))
	{
		ContactEdit_voidDrawField();
	}
}
