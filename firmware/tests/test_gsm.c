/******************************************************************************
 * Driver test 3 - SIM800L                  build: make test_gsm
 * Runs the modem bring-up step by step and prints the result of each step on
 * the TFT, then shows signal / operator every 5 s and any incoming call or SMS.
 * Needs the TFT test to pass first.
 *****************************************************************************/
#include "../utilities/PGM.h"
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../MCAL/DIO/DIO.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../utilities/MCU.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../HAL/GSM/GSM_interface.h"

static s16 g_y = 30;

static void Line_P(const char *s, u8 ok)
{
	GFX_voidDrawString_P(6, g_y, s, 0xFFFF, 0x0000, 1);
	GFX_voidDrawString_P(190, g_y, ok ? PSTR("OK") : PSTR("FAIL"), ok ? 0x07E0 : 0xF800, 0x0000, 1);
	g_y += 14;
}

int main(void)
{
	GSM_Event_t e;
	char op[16];
	u32 t = 0;
	DIO_voidDisableJTAG();
	SYSTICK_voidInit();
	sei();
	TFT_voidInit();
	GFX_voidFillScreen(0x0000);
	GFX_voidDrawString_P(6, 6, PSTR("SIM800L test"), 0x07FF, 0x0000, 2);

	GSM_voidInit();
	GSM_voidHardReset();
	{
		/* 1. AT sync: up to ~25 s, show how many tries it took */
		u8 tries = 0, ok = FALSE;
		char b[24];
		while ((tries < 50u) && !ok)
		{
			ok = (GSM_u8Sync() == E_OK) ? TRUE : FALSE; /* each call = up to 15 x AT */
			tries++;
			if (!ok)
			{
				SYSTICK_voidDelayMs(200);
			}
			if (tries >= 3u)
			{
				break;
			}
		}
		Line_P(PSTR("AT sync"), ok);
		/* show the functionality state found at power-up (1 = full, 0/4 = radio+SIM off) */
		(void)GSM_u8RawCmdP(PSTR("AT+CFUN?"), b, sizeof b, 2000);
		GFX_voidDrawString_P(6, g_y, PSTR("Found:"), 0xFFFF, 0x0000, 1);
		GFX_voidDrawString(48, g_y, b[0] ? b : "(no reply)", (strstr(b, "+CFUN: 1") != NULL_PTR) ? 0x07E0 : 0xFFE0,
		                   0x0000, 1);
		g_y += 14;
		/* 2. turn radio + SIM on by hand and show what the module answers */
		(void)GSM_u8RawCmdP(PSTR("AT+CFUN=1"), b, sizeof b, 10000);
		GFX_voidDrawString_P(6, g_y, PSTR("CFUN=1:"), 0xFFFF, 0x0000, 1);
		GFX_voidDrawString(54, g_y, b[0] ? b : "OK", b[0] ? 0xFFE0 : 0x07E0, 0x0000, 1);
		g_y += 14;
		SYSTICK_voidDelayMs(5000);
		(void)GSM_u8RawCmdP(PSTR("AT+CFUN?"), b, sizeof b, 2000);
		GFX_voidDrawString_P(6, g_y, PSTR("5s later:"), 0xFFFF, 0x0000, 1);
		GFX_voidDrawString(66, g_y, b[0] ? b : "(no reply)", (strstr(b, "+CFUN: 1") != NULL_PTR) ? 0x07E0 : 0xF800,
		                   0x0000, 1);
		g_y += 14;
		/* 3. configure */
		Line_P(PSTR("Configure"), GSM_u8Configure() == E_OK);
		/* 3. SIM: print the module's own answer */
		(void)GSM_u8RawCmdP(PSTR("AT+CPIN?"), b, sizeof b, 5000);
		GFX_voidDrawString_P(6, g_y, PSTR("SIM:"), 0xFFFF, 0x0000, 1);
		GFX_voidDrawString(36, g_y, b[0] ? b : "(no reply)", (strstr(b, "READY") != NULL_PTR) ? 0x07E0 : 0xF800, 0x0000,
		                   1);
		g_y += 14;
		/* 4. CCID = SIM card serial, proves the card itself is read */
		(void)GSM_u8RawCmdP(PSTR("AT+CCID"), b, sizeof b, 2000);
		GFX_voidDrawString_P(6, g_y, PSTR("CCID:"), 0xFFFF, 0x0000, 1);
		GFX_voidDrawString(42, g_y, b[0] ? b : "(no reply)", 0xFFFF, 0x0000, 1);
		g_y += 14;
		/* 5. IMEI of the module (check it in the NTRA "Telephony" app) */
		(void)GSM_u8RawCmdP(PSTR("AT+GSN"), b, sizeof b, 2000);
		GFX_voidDrawString_P(6, g_y, PSTR("IMEI:"), 0xFFFF, 0x0000, 1);
		GFX_voidDrawString(42, g_y, b[0] ? b : "(no reply)", 0x07FF, 0x0000, 1);
		g_y += 14;
	}
	for (u8 i = 0; i < 30u; i++)
	{
		u8 r = GSM_u8GetRegistration();
		if ((r == GSM_REG_HOME) || (r == GSM_REG_ROAMING))
		{
			break;
		}
		SYSTICK_voidDelayMs(1000);
	}
	Line_P(PSTR("Network registered"),
	       (GSM_u8GetRegistration() == GSM_REG_HOME) || (GSM_u8GetRegistration() == GSM_REG_ROAMING));
	GFX_voidDrawString_P(6, 162, PSTR("Call this SIM or send it an SMS"), 0xFFE0, 0x0000, 1);

	for (;;)
	{
		GSM_voidTask();
		if (GSM_u8GetEvent(&e))
		{
			GFX_voidFillRect(0, 250, 240, 40, 0x0000);
			if (e.type == GSM_EVT_INCOMING_CALL)
			{
				GFX_voidDrawString_P(6, 250, PSTR("RING from"), 0x07E0, 0x0000, 2);
				GFX_voidDrawString(6, 270, GSM_pcGetCallerNumber(), 0xFFFF, 0x0000, 2);
			}
			if (e.type == GSM_EVT_NEW_SMS)
			{
				GFX_voidDrawString_P(6, 250, PSTR("New SMS, slot"), 0x07E0, 0x0000, 2);
			}
			if (e.type == GSM_EVT_CALL_ENDED)
			{
				GFX_voidDrawString_P(6, 250, PSTR("Call ended"), 0xF800, 0x0000, 2);
			}
		}
		if (SYSTICK_u8Elapsed(t, 5000))
		{
			u8 rssi, reg;
			u16 mv;
			char b[8];
			t = SYSTICK_u32Millis();
			rssi = GSM_u8GetSignal();
			reg = GSM_u8GetRegistration();
			mv = GSM_u16GetSupplyMv();
			GFX_voidFillRect(0, 180, 240, 60, 0x0000);
			/* RSSI */
			GFX_voidDrawString_P(6, 180, PSTR("RSSI:"), 0xFFFF, 0x0000, 2);
			b[0] = (char)('0' + (rssi / 10u) % 10u);
			b[1] = (char)('0' + rssi % 10u);
			b[2] = 0;
			GFX_voidDrawString(72, 180, b, (rssi >= 10u && rssi != 99u) ? 0x07E0 : 0xF800, 0x0000, 2);
			/* supply voltage seen by the SIM800L chip */
			b[0] = (char)('0' + (mv / 1000u) % 10u);
			b[1] = '.';
			b[2] = (char)('0' + (mv / 100u) % 10u);
			b[3] = (char)('0' + (mv / 10u) % 10u);
			b[4] = 'V';
			b[5] = 0;
			GFX_voidDrawString(130, 180, b, (mv >= 3600u) ? 0x07E0 : 0xF800, 0x0000, 2);
			/* registration state */
			GFX_voidDrawString_P(6, 200, PSTR("NET:"), 0xFFFF, 0x0000, 2);
			switch (reg)
			{
			case GSM_REG_HOME:
				GFX_voidDrawString_P(60, 200, PSTR("HOME"), 0x07E0, 0x0000, 2);
				break;
			case GSM_REG_ROAMING:
				GFX_voidDrawString_P(60, 200, PSTR("ROAMING"), 0x07E0, 0x0000, 2);
				break;
			case GSM_REG_SEARCHING:
				GFX_voidDrawString_P(60, 200, PSTR("SEARCHING"), 0xFFE0, 0x0000, 2);
				break;
			case GSM_REG_DENIED:
				GFX_voidDrawString_P(60, 200, PSTR("DENIED"), 0xF800, 0x0000, 2);
				break;
			case GSM_REG_NONE:
				GFX_voidDrawString_P(60, 200, PSTR("NOT SEARCH"), 0xF800, 0x0000, 2);
				break;
			default:
				GFX_voidDrawString_P(60, 200, PSTR("NO REPLY"), 0xF800, 0x0000, 2);
				break;
			}
			if (GSM_u8GetOperator(op, sizeof op) == E_OK)
			{
				GFX_voidDrawString(6, 220, op, 0x07FF, 0x0000, 2);
			}
		}
	}
}
