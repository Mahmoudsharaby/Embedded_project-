/******************************************************************************
 * Driver test 5 - call & SMS diagnostics          build: make test_call
 * Shows EVERY line the SIM800L sends (live log), the module's supply voltage
 * once a second, and how many UNDER-VOLTAGE messages it has reported.
 *   SW1 = answer (ATA)      SW2 = hang up (ATH)
 *   SW3 = dial TEST_NUMBER  SW4 = send a test SMS to TEST_NUMBER
 * Watch the log at the moment a call drops: the last lines tell why
 * (NO CARRIER, UNDER-VOLTAGE POWER DOWN, +CME ERROR ..., or nothing = reboot).
 *****************************************************************************/
#include "../utilities/PGM.h"
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../MCAL/DIO/DIO.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../utilities/MCU.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/BUTTON/BUTTON_interface.h"
#include "../HAL/GSM/GSM_interface.h"

/* >>> put your phone number here (the one that will receive the test call/SMS) */
#define TEST_NUMBER "01000000000"

#define BLACK  0x0000u
#define WHITE  0xFFFFu
#define GREEN  0x07E0u
#define RED    0xF800u
#define YELLOW 0xFFE0u
#define CYAN   0x07FFu
#define GREY   0x8410u

#define LOG_LINES 15u
#define LOG_W     39u /* chars per line at size 1 */
#define LOG_Y0    58

static char g_log[LOG_LINES][LOG_W + 1u];
static u8 g_head; /* next slot to write */
static u8 g_dirty;

static void vLog(const char *s)
{
	if ((strcmp_P(s, PSTR("OK")) == 0) || (strncmp_P(s, PSTR("+CBC:"), 5) == 0))
	{
		return;
	} /* our own polling */
	strncpy(g_log[g_head], s, LOG_W);
	g_log[g_head][LOG_W] = '\0';
	g_head = (u8)((g_head + 1u) % LOG_LINES);
	g_dirty = TRUE;
}

static void vLogP(const char *s) /* our own notes, in flash */
{
	char b[LOG_W + 1u];
	strncpy_P(b, s, LOG_W);
	b[LOG_W] = '\0';
	vLog(b);
}

static void vDrawLog(void)
{
	for (u8 i = 0; i < LOG_LINES; i++)
	{
		u8 k = (u8)((g_head + i) % LOG_LINES); /* oldest first */
		s16 y = (s16)(LOG_Y0 + (s16)i * 14);
		u16 c = WHITE;
		GFX_voidFillRect(0, y, 240, 12, BLACK);
		if ((strstr_P(g_log[k], PSTR("UNDER")) != NULL_PTR) || (strstr_P(g_log[k], PSTR("ERROR")) != NULL_PTR))
		{
			c = RED;
		}
		else if (g_log[k][0] == '>')
		{
			c = CYAN;
		}
		else if ((strstr_P(g_log[k], PSTR("NO CARRIER")) != NULL_PTR) || (strstr_P(g_log[k], PSTR("RING")) != NULL_PTR))
		{
			c = YELLOW;
		}
		GFX_voidDrawString(2, y, g_log[k], c, BLACK, 1);
	}
}

static void vMv(char *b, u16 mv)
{
	b[0] = (char)('0' + (mv / 1000u) % 10u);
	b[1] = '.';
	b[2] = (char)('0' + (mv / 100u) % 10u);
	b[3] = (char)('0' + (mv / 10u) % 10u);
	b[4] = 'V';
	b[5] = '\0';
}

int main(void)
{
	u32 t = 0;
	u16 mv, minMv = 9999u;
	char b[8];
	GSM_Event_t e;

	DIO_voidDisableJTAG();
	SYSTICK_voidInit();
	sei();
	TFT_voidInit();
	BUTTON_voidInit();
	GFX_voidFillScreen(BLACK);
	GFX_voidDrawString_P(4, 4, PSTR("Call / SMS diagnostics"), CYAN, BLACK, 1);
	GFX_voidDrawString_P(4, 300, PSTR("SW1 Answer SW2 HangUp SW3 Dial SW4 SMS"), GREY, BLACK, 1);

	GSM_voidSetLineLogger(vLog);
	GSM_voidInit();
	GSM_voidHardReset();
	vLogP(PSTR("> starting modem..."));
	if (GSM_u8Sync() == E_OK)
	{
		(void)GSM_u8Configure();
		vLogP(PSTR("> modem ready"));
	}
	else
	{
		vLogP(PSTR("> modem NOT answering"));
	}

	for (;;)
	{
		u8 btn;
		GSM_voidTask();
		while (GSM_u8GetEvent(&e))
		{
			if (e.type == GSM_EVT_MODEM_READY)
			{
				(void)GSM_u8ConfigureSms();
				vLogP(PSTR("> SMS settings re-applied"));
			}
		}

		btn = BUTTON_u8GetPressed();
		if (btn == BUTTON_SW1)
		{
			vLogP(PSTR("> ATA (answer)"));
			vLogP(GSM_u8Answer() == E_OK ? PSTR("> answer OK") : PSTR("> answer FAILED"));
		}
		if (btn == BUTTON_SW2)
		{
			vLogP(PSTR("> ATH (hang up)"));
			(void)GSM_u8HangUp();
		}
		if (btn == BUTTON_SW3)
		{
			vLogP(PSTR("> dialing " TEST_NUMBER));
			vLogP(GSM_u8Dial(TEST_NUMBER) == E_OK ? PSTR("> dial OK") : PSTR("> dial FAILED"));
		}
		if (btn == BUTTON_SW4)
		{
			vLogP(PSTR("> sending SMS..."));
			vLogP(GSM_u8SendSms(TEST_NUMBER, "Test from ATmega32 phone") == E_OK ? PSTR("> SMS SENT")
			                                                                     : PSTR("> SMS FAILED"));
		}

		if (SYSTICK_u8Elapsed(t, 1000))
		{
			t = SYSTICK_u32Millis();
			mv = GSM_u16GetSupplyMv();
			GFX_voidFillRect(0, 20, 240, 34, BLACK);
			GFX_voidDrawString_P(4, 20, PSTR("Volt"), WHITE, BLACK, 2);
			if (mv == 0u)
			{
				GFX_voidDrawString_P(64, 20, PSTR("NO REPLY"), RED, BLACK, 2);
				vLogP(PSTR("> modem silent (rebooting?)"));
			}
			else
			{
				if (mv < minMv)
				{
					minMv = mv;
				}
				vMv(b, mv);
				GFX_voidDrawString(64, 20, b, (mv >= 3700u) ? GREEN : RED, BLACK, 2);
				vMv(b, minMv);
				GFX_voidDrawString_P(140, 20, PSTR("min"), GREY, BLACK, 1);
				GFX_voidDrawString(164, 20, b, (minMv >= 3600u) ? GREEN : RED, BLACK, 1);
			}
			GFX_voidDrawString_P(140, 32, PSTR("pwr msgs"), GREY, BLACK, 1);
			b[0] = (char)('0' + GSM_u8GetPowerMsgCount() % 10u);
			b[1] = '\0';
			GFX_voidDrawString(196, 32, b, GSM_u8GetPowerMsgCount() ? RED : GREEN, BLACK, 1);
		}

		if (g_dirty)
		{
			g_dirty = FALSE;
			vDrawLog();
		}
	}
}
