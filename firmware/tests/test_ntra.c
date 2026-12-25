/******************************************************************************
 * Driver test 4 - IMEI / network check            build: make test_ntra
 * Shows the SIM800L IMEI in large digits so it can be typed into the NTRA
 * "Telephony" app, then keeps watching the network:
 *   RSSI, chip voltage (now + lowest seen), registration state,
 *   and how many times the module restarted (power dips).
 * After a restart it re-configures the module (radio on again).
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

#define BLACK  0x0000u
#define WHITE  0xFFFFu
#define GREEN  0x07E0u
#define RED    0xF800u
#define YELLOW 0xFFE0u
#define CYAN   0x07FFu
#define GREY   0x8410u

static void vU8(char *b, u8 v) /* 2 digits */
{
	b[0] = (char)('0' + (v / 10u) % 10u);
	b[1] = (char)('0' + v % 10u);
	b[2] = '\0';
}

static void vMv(char *b, u16 mv) /* "3.85V" */
{
	b[0] = (char)('0' + (mv / 1000u) % 10u);
	b[1] = '.';
	b[2] = (char)('0' + (mv / 100u) % 10u);
	b[3] = (char)('0' + (mv / 10u) % 10u);
	b[4] = 'V';
	b[5] = '\0';
}

static void vU16(char *b, u16 v)
{
	char t[6];
	u8 i = 0, j = 0;
	do
	{
		t[i++] = (char)('0' + v % 10u);
		v /= 10u;
	} while (v);
	while (i)
	{
		b[j++] = t[--i];
	}
	b[j] = '\0';
}

/* Bring the module up (sync + radio on + settings) and print the IMEI */
static u8 u8BringUp(char *imei, u8 len)
{
	if (GSM_u8Sync() != E_OK)
	{
		return FALSE;
	}
	(void)GSM_u8Configure(); /* includes AT+CFUN=1 */
	(void)GSM_u8RawCmdP(PSTR("AT+GSN"), imei, len, 2000);
	return TRUE;
}

int main(void)
{
	char imei[24], b[24], op[16];
	u16 minMv = 9999u, restarts = 0;
	u8 down = FALSE, reg, rssi;
	u16 mv;
	u32 t;

	DIO_voidDisableJTAG();
	SYSTICK_voidInit();
	sei();
	TFT_voidInit();
	GFX_voidFillScreen(BLACK);
	GFX_voidDrawString_P(6, 6, PSTR("IMEI / NTRA check"), CYAN, BLACK, 2);
	GFX_voidDrawString_P(6, 32, PSTR("starting modem..."), GREY, BLACK, 1);

	GSM_voidInit();
	GSM_voidHardReset();
	imei[0] = '\0';
	for (u8 i = 0; (i < 3u) && (imei[0] == '\0'); i++)
	{
		(void)u8BringUp(imei, sizeof imei);
	}

	/* ---- IMEI, large ---- */
	GFX_voidFillRect(0, 32, 240, 12, BLACK);
	GFX_voidDrawString_P(6, 32, PSTR("Module IMEI:"), WHITE, BLACK, 1);
	GFX_voidDrawString(6, 48, imei[0] ? imei : "NO REPLY", imei[0] ? YELLOW : RED, BLACK, 2);
	GFX_voidDrawString_P(6, 72, PSTR("Type it in the NTRA 'Telephony' app"), GREY, BLACK, 1);
	GFX_voidDrawString_P(6, 84, PSTR("(or dial 155) to see if it is allowed."), GREY, BLACK, 1);

	/* ---- SIM serial ---- */
	(void)GSM_u8RawCmdP(PSTR("AT+CCID"), b, sizeof b, 2000);
	GFX_voidDrawString_P(6, 102, PSTR("SIM:"), WHITE, BLACK, 1);
	GFX_voidDrawString(36, 102, b[0] ? b : "(no reply)", b[0] ? WHITE : RED, BLACK, 1);

	/* ---- static labels of the live block ---- */
	GFX_voidDrawString_P(6, 126, PSTR("RSSI"), WHITE, BLACK, 2);
	GFX_voidDrawString_P(6, 150, PSTR("Volt"), WHITE, BLACK, 2);
	GFX_voidDrawString_P(6, 174, PSTR("Lowest"), WHITE, BLACK, 2);
	GFX_voidDrawString_P(6, 198, PSTR("Restarts"), WHITE, BLACK, 2);
	GFX_voidDrawString_P(6, 222, PSTR("NET"), WHITE, BLACK, 2);

	t = SYSTICK_u32Millis();
	for (;;)
	{
		GSM_voidTask(); /* keep reading URCs */
		if (!SYSTICK_u8Elapsed(t, 3000))
		{
			continue;
		}
		t = SYSTICK_u32Millis();

		mv = GSM_u16GetSupplyMv();
		if (mv == 0u) /* module silent */
		{
			down = TRUE;
			GFX_voidFillRect(110, 126, 130, 120, BLACK);
			GFX_voidDrawString_P(110, 222, PSTR("NO REPLY"), RED, BLACK, 2);
			GFX_voidFillRect(0, 252, 240, 60, BLACK);
			GFX_voidDrawString_P(6, 252, PSTR("Module off / restarting:"), RED, BLACK, 1);
			GFX_voidDrawString_P(6, 264, PSTR("power dipped below 3.4 V."), RED, BLACK, 1);
			continue;
		}
		if (down) /* it came back -> restarted */
		{
			down = FALSE;
			restarts++;
			(void)u8BringUp(b, sizeof b); /* radio on again after reboot */
			continue;
		}
		if (mv < minMv)
		{
			minMv = mv;
		}
		rssi = GSM_u8GetSignal();
		reg = GSM_u8GetRegistration();

		GFX_voidFillRect(110, 126, 130, 120, BLACK);
		vU8(b, rssi);
		GFX_voidDrawString(110, 126, b, ((rssi >= 10u) && (rssi != 99u)) ? GREEN : RED, BLACK, 2);
		vMv(b, mv);
		GFX_voidDrawString(110, 150, b, (mv >= 3800u) ? GREEN : ((mv >= 3500u) ? YELLOW : RED), BLACK, 2);
		vMv(b, minMv);
		GFX_voidDrawString(110, 174, b, (minMv >= 3700u) ? GREEN : ((minMv >= 3500u) ? YELLOW : RED), BLACK, 2);
		vU16(b, restarts);
		GFX_voidDrawString(110, 198, b, restarts ? RED : GREEN, BLACK, 2);

		GFX_voidFillRect(0, 252, 240, 68, BLACK);
		/* the modem's own verdict on its supply */
		GFX_voidDrawString_P(6, 296, PSTR("Modem power msgs:"), WHITE, BLACK, 1);
		vU16(b, GSM_u8GetPowerMsgCount());
		GFX_voidDrawString(114, 296, b, GSM_u8GetPowerMsgCount() ? RED : GREEN, BLACK, 1);
		if (GSM_u8GetPowerMsgCount())
		{
			GFX_voidDrawString(6, 308, GSM_pcGetPowerMsg(), RED, BLACK, 1);
		}
		switch (reg)
		{
		case GSM_REG_HOME:
		case GSM_REG_ROAMING:
			GFX_voidDrawString_P(110, 222, (reg == GSM_REG_HOME) ? PSTR("HOME") : PSTR("ROAMING"), GREEN, BLACK, 2);
			if (GSM_u8GetOperator(op, sizeof op) == E_OK)
			{
				GFX_voidDrawString(6, 252, op, CYAN, BLACK, 2);
			}
			GFX_voidDrawString_P(6, 276, PSTR("Registered: the IMEI is accepted."), GREEN, BLACK, 1);
			break;
		case GSM_REG_SEARCHING:
			GFX_voidDrawString_P(110, 222, PSTR("SEARCH"), YELLOW, BLACK, 2);
			GFX_voidDrawString_P(6, 252, PSTR("Looking for the network..."), YELLOW, BLACK, 1);
			break;
		case GSM_REG_DENIED:
			GFX_voidDrawString_P(110, 222, PSTR("DENIED"), RED, BLACK, 2);
			GFX_voidDrawString_P(6, 252, PSTR("Network refused the module."), RED, BLACK, 1);
			GFX_voidDrawString_P(6, 264, PSTR("If Restarts = 0 and voltage is green:"), RED, BLACK, 1);
			GFX_voidDrawString_P(6, 276, PSTR("check this IMEI in the Telephony app."), RED, BLACK, 1);
			break;
		default:
			GFX_voidDrawString_P(110, 222, PSTR("IDLE"), RED, BLACK, 2);
			GFX_voidDrawString_P(6, 252, PSTR("Radio not searching (CFUN off?)"), RED, BLACK, 1);
			break;
		}
	}
}
