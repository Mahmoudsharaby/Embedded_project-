/******************************************************************************
 * File        : GSM_program.c
 * Layer       : HAL
 * Description : SIM800L driver implementation.
 *****************************************************************************/
#include <string.h>
#include "../../utilities/PGM.h"
#include "../../utilities/STD_TYPES.h"
#include "../../MCAL/DIO/DIO.h"
#include "../../MCAL/UART/UART_interface.h"
#include "../SYSTICK/SYSTICK_interface.h"
#include "../../MCAL/EXTI/EXTI_INT.h"
#include "../../MCAL/WDT/WDT_interface.h"
#include "GSM_interface.h"
#include "GSM_config.h"

#define POLL_NONE   0u
#define POLL_LINE   1u
#define POLL_PROMPT 2u

typedef u8 (*GSM_Hook_t)(const char *line); /* returns TRUE if it used the line */

static char GSM_acLine[GSM_LINE_MAX];
static u8 GSM_u8Len = 0;
static GSM_Event_t GSM_astQueue[GSM_EVT_QUEUE_LEN];
static u8 GSM_u8QHead = 0, GSM_u8QTail = 0;
static char GSM_acCaller[GSM_NUM_LEN];
static u8 GSM_u8CallAnnounced = 0;
static volatile u8 GSM_u8Ri = 0;

/* scratch shared by the response hooks (only one command runs at a time) */
static u8 GSM_u8Tmp;
static char *GSM_pcOut;
static u8 GSM_u8OutLen;
static GSM_SmsHeader_t *GSM_pstHdr;
static GSM_SmsHeader_t GSM_stListHdr;
static u8 GSM_u8HdrPending;
static u8 GSM_u8BodyHex; /* 2 = undecided, 1 = UCS2 hex, 0 = plain */
static u8 GSM_u8ListStop;
static GSM_ListCb_t GSM_pfListCb;

/*============================== helpers ===================================*/
static u8 GSM_u8StartsWith(const char *s, const char *prefixP)
{
	return (strncmp_P(s, prefixP, strlen_P(prefixP)) == 0) ? TRUE : FALSE;
}

static u8 GSM_u8ParseU8(const char *s)
{
	u8 v = 0;
	while ((*s == ' ') || (*s == '"'))
	{
		s++;
	}
	while ((*s >= '0') && (*s <= '9'))
	{
		v = (u8)(v * 10u + (u8)(*s - '0'));
		s++;
	}
	return v;
}

/* Copy the n-th quoted field ("...") of a line into out (max-1 chars) */
static u8 GSM_u8QuotedField(const char *line, u8 n, char *out, u8 max)
{
	const char *p = line;
	while (*p)
	{
		if (*p++ == '"')
		{
			if (n == 0u)
			{
				u8 i = 0;
				while (*p && (*p != '"') && (i < (u8)(max - 1u)))
				{
					out[i++] = *p++;
				}
				out[i] = '\0';
				return TRUE;
			}
			while (*p && (*p != '"'))
			{
				p++;
			} /* skip field */
			if (*p)
			{
				p++;
			}
			n--;
		}
	}
	out[0] = '\0';
	return FALSE;
}

/*======================== UCS2 (Arabic etc.) =============================
 * While reading SMS the modem is switched to AT+CSCS="UCS2": every sender and
 * text then arrives as hex, 4 digits per character ("0627" = Arabic alef).
 * They are converted to the phone's 8-bit charset:
 *   0x20..0x7E ASCII, 0x80..0xA9 Arabic letters U+0621..U+064A (FONT_AR.h)
 *==========================================================================*/
static u8 GSM_u8Hex(char c)
{
	if ((c >= '0') && (c <= '9'))
	{
		return (u8)(c - '0');
	}
	if ((c >= 'A') && (c <= 'F'))
	{
		return (u8)(c - 'A' + 10);
	}
	if ((c >= 'a') && (c <= 'f'))
	{
		return (u8)(c - 'a' + 10);
	}
	return 0xFFu;
}

u8 GSM_u8MapUcs2(u16 cp)
{
	if ((cp >= 0x20u) && (cp < 0x7Fu))
	{
		return (u8)cp;
	}
	if (cp == 0x0Au)
	{
		return '\n';
	}
	if ((cp >= 0x0621u) && (cp <= 0x064Au))
	{
		return (u8)(0x80u + (cp - 0x0621u));
	}
	if ((cp >= 0x0660u) && (cp <= 0x0669u))
	{
		return (u8)('0' + (cp - 0x0660u));
	} /* Arabic-Indic digits */
	if ((cp >= 0x06F0u) && (cp <= 0x06F9u))
	{
		return (u8)('0' + (cp - 0x06F0u));
	}
	if ((cp >= 0x064Bu) && (cp <= 0x065Fu))
	{
		return 0u;
	} /* harakat (vowel marks): drop */
	if ((cp >= 0xDC00u) && (cp <= 0xDFFFu))
	{
		return 0u;
	} /* 2nd half of an emoji: drop */
	switch (cp)
	{
	case 0x060Cu:
		return ','; /* Arabic comma */
	case 0x061Bu:
		return ';';
	case 0x061Fu:
		return '?'; /* Arabic question mark */
	case 0x06A9u:
		return (u8)(0x80u + (0x0643u - 0x0621u)); /* keheh -> kaf */
	case 0x06CCu:
		return (u8)(0x80u + (0x064Au - 0x0621u)); /* Farsi yeh -> yeh */
	case 0x00A0u:
	case 0x0Du:
	case 0x09u:
		return ' ';
	case 0x2018u:
	case 0x2019u:
		return '\'';
	case 0x201Cu:
	case 0x201Du:
		return '"';
	case 0x2026u:
		return '.';
	default:
		return '?';
	}
}

/* TRUE if s[0..n) is a whole number of hex quads */
static u8 GSM_u8IsUcs2Hex(const char *s, u16 n)
{
	if ((n < 4u) || (n & 3u))
	{
		return FALSE;
	}
	while (n--)
	{
		if (GSM_u8Hex(*s++) == 0xFFu)
		{
			return FALSE;
		}
	}
	return TRUE;
}

/* Streaming decoder: a quad may be split across two modem lines */
static u16 GSM_u16DecAcc;
static u8 GSM_u8DecNib;

/* Append the decoded characters of 'hex' to out; max = size of out */
static void GSM_voidUcs2Append(const char *hex, char *out, u8 max)
{
	u8 have = (u8)strlen(out);
	while (*hex)
	{
		u8 v = GSM_u8Hex(*hex++);
		if (v == 0xFFu)
		{
			continue;
		}
		GSM_u16DecAcc = (u16)((GSM_u16DecAcc << 4) | v);
		if (++GSM_u8DecNib == 4u)
		{
			u8 c = GSM_u8MapUcs2(GSM_u16DecAcc);
			GSM_u8DecNib = 0;
			GSM_u16DecAcc = 0;
			if (c && (have < (u8)(max - 1u)))
			{
				out[have++] = (char)c;
			}
		}
	}
	out[have] = '\0';
}

/* Like GSM_u8QuotedField, but decodes the field if it is UCS2 hex */
static u8 GSM_u8QuotedFieldDec(const char *line, u8 n, char *out, u8 max)
{
	const char *p = line;
	while (*p)
	{
		if (*p++ == '"')
		{
			if (n == 0u)
			{
				const char *e = p;
				u8 i = 0;
				while (*e && (*e != '"'))
				{
					e++;
				}
				out[0] = '\0';
				if (GSM_u8IsUcs2Hex(p, (u16)(e - p)))
				{
					GSM_u8DecNib = 0;
					GSM_u16DecAcc = 0;
					while (p < e)
					{
						char q[5] = {p[0], p[1], p[2], p[3], '\0'};
						GSM_voidUcs2Append(q, out, max);
						p += 4;
					}
				}
				else
				{
					while ((p < e) && (i < (u8)(max - 1u)))
					{
						out[i++] = *p++;
					}
					out[i] = '\0';
				}
				return TRUE;
			}
			while (*p && (*p != '"'))
			{
				p++;
			}
			if (*p)
			{
				p++;
			}
			n--;
		}
	}
	out[0] = '\0';
	return FALSE;
}

static void GSM_voidPush(u8 type, u8 param)
{
	u8 next = (u8)((GSM_u8QHead + 1u) % GSM_EVT_QUEUE_LEN);
	if (next == GSM_u8QTail)
	{
		return;
	} /* queue full: drop */
	GSM_astQueue[GSM_u8QHead].type = type;
	GSM_astQueue[GSM_u8QHead].param = param;
	GSM_u8QHead = next;
}

static void GSM_voidSendNum(u16 v)
{
	char b[6];
	u8 i = 0;
	do
	{
		b[i++] = (char)('0' + (v % 10u));
		v /= 10u;
	} while (v);
	while (i)
	{
		UART_u8SendByteSynch((u8)b[--i]);
	}
}

static void GSM_voidRiCallback(void)
{
	GSM_u8Ri = 1;
}

/*======================== line reader =====================================*/
static void (*GSM_pfLog)(const char *) = NULL_PTR; /* optional raw-line logger (tests) */
void GSM_voidSetLineLogger(void (*Copy_pf)(const char *))
{
	GSM_pfLog = Copy_pf;
}

static u8 GSM_u8Poll(u8 Copy_u8WantPrompt)
{
	u8 c;
	WDT_voidRefresh(); /* waiting on the modem is not a hang (CMGS can take 60 s) */
	while (UART_u8ReadBufferedByte(&c) == E_OK)
	{
		if (c == '\r')
		{
			continue;
		}
		if (c == '\n')
		{
			if (GSM_u8Len == 0u)
			{
				continue;
			} /* skip empty lines */
			GSM_acLine[GSM_u8Len] = '\0';
			GSM_u8Len = 0;
			if (GSM_pfLog != NULL_PTR)
			{
				GSM_pfLog(GSM_acLine);
			}
			return POLL_LINE;
		}
		GSM_acLine[GSM_u8Len++] = (char)c;
		if (Copy_u8WantPrompt && (GSM_u8Len >= 1u) && (GSM_acLine[0] == '>'))
		{
			GSM_u8Len = 0;
			return POLL_PROMPT;
		}
		if (GSM_u8Len >= (GSM_LINE_MAX - 1u)) /* split very long lines */
		{
			GSM_acLine[GSM_u8Len] = '\0';
			GSM_u8Len = 0;
			return POLL_LINE;
		}
	}
	return POLL_NONE;
}

/*======================== unsolicited messages =============================*/
/* power messages the modem itself reports (UNDER-VOLTAGE WARNNING / POWER DOWN) */
static u8 GSM_u8PwrCnt;
static char GSM_acPwrMsg[28];
u8 GSM_u8GetPowerMsgCount(void)
{
	return GSM_u8PwrCnt;
}
const char *GSM_pcGetPowerMsg(void)
{
	return GSM_acPwrMsg;
}

static u8 GSM_u8HandleUrc(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("RING")))
	{
		if (!GSM_u8CallAnnounced)
		{
			GSM_u8CallAnnounced = 1;
			GSM_acCaller[0] = '\0';
			GSM_voidPush(GSM_EVT_INCOMING_CALL, 0);
		}
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("+CLIP:")))
	{
		if (GSM_acCaller[0] == '\0')
		{
			GSM_u8QuotedFieldDec(l, 0, GSM_acCaller, GSM_NUM_LEN);
			GSM_u8CallAnnounced = 1;
			GSM_voidPush(GSM_EVT_INCOMING_CALL, 1); /* number now known */
		}
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("NO CARRIER")))
	{
		GSM_u8CallAnnounced = 0;
		GSM_voidPush(GSM_EVT_CALL_ENDED, GSM_END_NORMAL);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("BUSY")))
	{
		GSM_u8CallAnnounced = 0;
		GSM_voidPush(GSM_EVT_CALL_ENDED, GSM_END_BUSY);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("NO ANSWER")))
	{
		GSM_u8CallAnnounced = 0;
		GSM_voidPush(GSM_EVT_CALL_ENDED, GSM_END_NO_ANSWER);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("MO RING")))
	{
		GSM_voidPush(GSM_EVT_REMOTE_RINGING, 0);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("MO CONNECTED")))
	{
		GSM_voidPush(GSM_EVT_CALL_CONNECTED, 0);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("+CMTI:")))
	{
		const char *p = strrchr(l, ',');
		if (p)
		{
			GSM_voidPush(GSM_EVT_NEW_SMS, GSM_u8ParseU8(p + 1));
		}
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("SMS Ready")))
	{
		GSM_voidPush(GSM_EVT_MODEM_READY, 0);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("UNDER-VOLTAGE")) || GSM_u8StartsWith(l, PSTR("OVER-VOLTAGE")))
	{
		if (GSM_u8PwrCnt < 255u)
		{
			GSM_u8PwrCnt++;
		}
		strncpy(GSM_acPwrMsg, l, sizeof GSM_acPwrMsg - 1u); /* e.g. "UNDER-VOLTAGE POWER DOWN" */
		GSM_acPwrMsg[sizeof GSM_acPwrMsg - 1u] = '\0';
		GSM_voidPush(GSM_EVT_POWER_WARNING, 0);
		return TRUE;
	}
	if (GSM_u8StartsWith(l, PSTR("Call Ready")) || GSM_u8StartsWith(l, PSTR("RDY")) ||
	    GSM_u8StartsWith(l, PSTR("*PSUTTZ")) || GSM_u8StartsWith(l, PSTR("DST:")) || GSM_u8StartsWith(l, PSTR("+CTZV")))
	{
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8CheckSim(void);

/*======================== command engine ==================================*/
static u8 GSM_u8Wait(u16 Copy_u16Timeout, GSM_Hook_t Copy_pfHook, u8 Copy_u8Prompt)
{
	u32 start = SYSTICK_u32Millis();
	while (!SYSTICK_u8Elapsed(start, Copy_u16Timeout))
	{
		u8 r = GSM_u8Poll(Copy_u8Prompt);
		if (r == POLL_PROMPT)
		{
			return E_OK;
		}
		if (r != POLL_LINE)
		{
			continue;
		}
		if (GSM_u8HandleUrc(GSM_acLine))
		{
			continue;
		}
		if (Copy_pfHook && Copy_pfHook(GSM_acLine))
		{
			continue;
		}
		if (strcmp_P(GSM_acLine, PSTR("OK")) == 0)
		{
			return E_OK;
		}
		if (GSM_u8StartsWith(GSM_acLine, PSTR("ERROR")) || GSM_u8StartsWith(GSM_acLine, PSTR("+CME ERROR")) ||
		    GSM_u8StartsWith(GSM_acLine, PSTR("+CMS ERROR")))
		{
			return E_NOT_OK;
		}
	}
	return E_TIMEOUT;
}

/* Send a flash string command (without CR) and wait for OK */
static u8 GSM_u8CmdP(const char *Copy_pcCmdP, u16 Copy_u16Timeout, GSM_Hook_t Copy_pfHook)
{
	UART_u8SendStringFlashSynch(Copy_pcCmdP);
	UART_u8SendByteSynch('\r');
	return GSM_u8Wait(Copy_u16Timeout, Copy_pfHook, FALSE);
}

/* "AT+XXX=<num>" */
static u8 GSM_u8CmdNum(const char *Copy_pcCmdP, u16 Copy_u16Val)
{
	UART_u8SendStringFlashSynch(Copy_pcCmdP);
	GSM_voidSendNum(Copy_u16Val);
	UART_u8SendByteSynch('\r');
	return GSM_u8Wait(GSM_TIMEOUT_SHORT, NULL_PTR, FALSE);
}

/* ---- raw command for diagnostics: copies the first reply line (not echo/OK) ---- */
static char *GSM_pcRaw;
static u8 GSM_u8RawLen;
static u8 GSM_u8HookRaw(const char *l)
{
	if ((GSM_pcRaw[0] == '\0') && (strcmp_P(l, PSTR("OK")) != 0) && !GSM_u8StartsWith(l, PSTR("AT")))
	{
		strncpy(GSM_pcRaw, l, (size_t)(GSM_u8RawLen - 1u));
		GSM_pcRaw[GSM_u8RawLen - 1u] = '\0';
	}
	return FALSE; /* let the engine still see OK / ERROR */
}

u8 GSM_u8RawCmdP(const char *Copy_pcCmdP, char *Copy_pcOut, u8 Copy_u8Len, u16 Copy_u16Timeout)
{
	Copy_pcOut[0] = '\0';
	GSM_pcRaw = Copy_pcOut;
	GSM_u8RawLen = Copy_u8Len;
	return GSM_u8CmdP(Copy_pcCmdP, Copy_u16Timeout, GSM_u8HookRaw);
}

/*======================== RING line (INT0) ================================*/
/* (re)connect INT0 with a sense mode and a handler: disable, set, enable */
static void GSM_voidRiAttach(EXTI_senseControlType Copy_enSense, void (*Copy_pfHandler)(void))
{
	EXTI_voidDisable(EXTI_INT0);
	EXTI_voidSetCallBack(EXTI_INT0, Copy_pfHandler);
	EXTI_voidInit(EXTI_INT0, Copy_enSense);
	EXTI_voidEnable(EXTI_INT0);
}

/*======================== start-up ========================================*/
void GSM_voidInit(void)
{
	DIO_u8SetPinDirection(GSM_RST_PORT, GSM_RST_PIN, OUTPUT);
	DIO_u8SetPinValue(GSM_RST_PORT, GSM_RST_PIN, (GSM_RST_ACTIVE == HIGH) ? LOW : HIGH);
	UART_voidInit();
	UART_u8EnableRxBuffer(); /* modem replies go to the ring buffer */
#if GSM_USE_RI_INT
	GSM_voidRiAttach(EXTI_FALLING_EDGE, GSM_voidRiCallback);
#endif
#if GSM_USE_DTR_SLEEP
	DIO_u8SetPinDirection(GSM_DTR_PORT, GSM_DTR_PIN, OUTPUT);
	DIO_u8SetPinValue(GSM_DTR_PORT, GSM_DTR_PIN, LOW); /* LOW = modem awake */
#endif
}

/*======================== sleep =============================================
 * Before the MCU powers down: the RING line must wake it. In power-down an
 * edge on INT0 is not seen, only a LOW level, so INT0 is switched to level
 * mode with a handler that switches itself off (RI stays low during a call).
 *==========================================================================*/
static void GSM_voidRiWake(void)
{
	EXTI_voidDisable(EXTI_INT0);
	GSM_u8Ri = 1;
}

void GSM_voidSleepPrepare(void)
{
#if GSM_USE_DTR_SLEEP
	DIO_u8SetPinValue(GSM_DTR_PORT, GSM_DTR_PIN, HIGH); /* modem may sleep */
#endif
#if GSM_USE_RI_INT
	GSM_voidRiAttach(EXTI_LOW_LEVEL, GSM_voidRiWake);
#endif
}

void GSM_voidSleepResume(void)
{
#if GSM_USE_RI_INT
	GSM_voidRiAttach(EXTI_FALLING_EDGE, GSM_voidRiCallback);
#endif
#if GSM_USE_DTR_SLEEP
	DIO_u8SetPinValue(GSM_DTR_PORT, GSM_DTR_PIN, LOW);
	SYSTICK_voidDelayMs(60); /* UART usable ~50 ms after DTR low */
	(void)GSM_u8Sync();
#endif
}

void GSM_voidHardReset(void)
{
	DIO_u8SetPinValue(GSM_RST_PORT, GSM_RST_PIN, GSM_RST_ACTIVE);
	SYSTICK_voidDelayMs(150);
	DIO_u8SetPinValue(GSM_RST_PORT, GSM_RST_PIN, (GSM_RST_ACTIVE == HIGH) ? LOW : HIGH);
	SYSTICK_voidDelayMs(GSM_BOOT_DELAY);
	UART_voidFlushRx();
	GSM_u8Len = 0;
}

u8 GSM_u8Sync(void)
{
	for (u8 i = 0; i < 15u; i++)
	{
		if (GSM_u8CmdP(PSTR("AT"), 500, NULL_PTR) == E_OK)
		{
			return E_OK;
		}
	}
	return E_NOT_OK;
}

/* SMS settings. The SMS part of the modem starts several seconds after the
   rest ("SMS Ready"); commands sent earlier fail and the modem stays in PDU
   mode, so AT+CMGS="number" is refused. Retry, and call again on SMS Ready. */
u8 GSM_u8ConfigureSms(void)
{
	u8 r = E_NOT_OK;
	for (u8 i = 0; (i < 5u) && (r != E_OK); i++)
	{
		if (i != 0u)
		{
			SYSTICK_voidDelayMs(2000);
		}
		r = GSM_u8CmdP(PSTR("AT+CMGF=1"), GSM_TIMEOUT_SHORT, NULL_PTR); /* text mode */
		(void)GSM_u8CmdP(PSTR("AT+CSCS=\"GSM\""), GSM_TIMEOUT_SHORT, NULL_PTR);
		r |= GSM_u8CmdP(PSTR("AT+CNMI=2,1,0,0,0"), GSM_TIMEOUT_SHORT, NULL_PTR); /* +CMTI on new SMS */
	}
	return r;
}

u8 GSM_u8Configure(void)
{
	u8 r = E_OK;
	r |= GSM_u8CmdP(PSTR("ATE0"), GSM_TIMEOUT_SHORT, NULL_PTR); /* echo off */
	/* Full functionality: some boards ship (or are left) in CFUN=0/4, which
       switches the radio AND the SIM interface off ("+CME ERROR: CFUN state",
       "SIM not inserted", CREG 0). AT+CFUN=1 is harmless if already on. */
	(void)GSM_u8CmdP(PSTR("AT+CSDT=0"), GSM_TIMEOUT_SHORT, NULL_PTR); /* no SIM-detect switch on the holder */
	r |= GSM_u8CmdP(PSTR("AT+CFUN=1"), 10000u, NULL_PTR);
	for (u8 i = 0; i < 10u; i++) /* SIM wakes up in ~1-5 s */
	{
		if (GSM_u8CheckSim() == E_OK)
		{
			break;
		}
		SYSTICK_voidDelayMs(1000);
	}
	(void)GSM_u8CmdP(PSTR("AT+CMEE=2"), GSM_TIMEOUT_SHORT, NULL_PTR); /* verbose errors */
	r |= GSM_u8CmdP(PSTR("AT+CLIP=1"), GSM_TIMEOUT_SHORT, NULL_PTR);  /* caller ID */
	r |= GSM_u8ConfigureSms();                                        /* text mode + new-SMS alerts */
	(void)GSM_u8CmdP(PSTR("AT+CHFA=0"), GSM_TIMEOUT_SHORT, NULL_PTR); /* audio on main channel (MICP/N, SPKP/N) */
	(void)GSM_u8CmdP(PSTR("AT+CFGRI=1"), GSM_TIMEOUT_SHORT, NULL_PTR); /* RI also pulses on a new SMS: wakes the MCU */
#if GSM_USE_DTR_SLEEP
	(void)GSM_u8CmdP(PSTR("AT+CSCLK=1"), GSM_TIMEOUT_SHORT, NULL_PTR);  /* sleep while DTR is high */
#endif
	(void)GSM_u8CmdP(PSTR("AT+MORING=1"), GSM_TIMEOUT_SHORT, NULL_PTR); /* MO RING / MO CONNECTED */
	(void)GSM_u8CmdP(PSTR("AT+CLTS=1"), GSM_TIMEOUT_SHORT, NULL_PTR);   /* network time */
	return (r == E_OK) ? E_OK : E_NOT_OK;
}

static u8 GSM_u8HookCpin(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CPIN:")))
	{
		GSM_u8Tmp = (strstr_P(l, PSTR("READY")) != NULL_PTR) ? TRUE : FALSE;
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8CheckSim(void)
{
	GSM_u8Tmp = FALSE;
	if (GSM_u8CmdP(PSTR("AT+CPIN?"), 5000, GSM_u8HookCpin) != E_OK)
	{
		return E_NOT_OK;
	}
	return GSM_u8Tmp ? E_OK : E_NOT_OK;
}

static u8 GSM_u8HookCreg(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CREG:")))
	{
		const char *p = strchr(l, ',');
		GSM_u8Tmp = p ? GSM_u8ParseU8(p + 1) : 0u;
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8GetRegistration(void)
{
	GSM_u8Tmp = 0xFF;
	if (GSM_u8CmdP(PSTR("AT+CREG?"), GSM_TIMEOUT_SHORT, GSM_u8HookCreg) != E_OK)
	{
		return 0xFF;
	}
	return GSM_u8Tmp;
}

/*======================== background ======================================*/
void GSM_voidTask(void)
{
	while (GSM_u8Poll(FALSE) == POLL_LINE)
	{
		(void)GSM_u8HandleUrc(GSM_acLine); /* stray OK/ERROR are ignored */
	}
}

u8 GSM_u8GetEvent(GSM_Event_t *Copy_pstEvt)
{
	if (GSM_u8QHead == GSM_u8QTail)
	{
		return FALSE;
	}
	*Copy_pstEvt = GSM_astQueue[GSM_u8QTail];
	GSM_u8QTail = (u8)((GSM_u8QTail + 1u) % GSM_EVT_QUEUE_LEN);
	return TRUE;
}

const char *GSM_pcGetCallerNumber(void)
{
	return GSM_acCaller;
}

u8 GSM_u8RingFlag(void)
{
	u8 f = GSM_u8Ri;
	GSM_u8Ri = 0;
	return f;
}

/*======================== calls ===========================================*/
u8 GSM_u8Dial(const char *Copy_pcNumber)
{
	GSM_u8CallAnnounced = 0;
	UART_u8SendStringFlashSynch(PSTR("ATD"));
	UART_u8SendStringSynch((const u8 *)Copy_pcNumber);
	UART_u8SendStringFlashSynch(PSTR(";\r"));
	return GSM_u8Wait(5000, NULL_PTR, FALSE);
}

u8 GSM_u8Answer(void)
{
	return GSM_u8CmdP(PSTR("ATA"), 5000, NULL_PTR);
}

u8 GSM_u8HangUp(void)
{
	GSM_u8CallAnnounced = 0;
	GSM_acCaller[0] = '\0';
	return GSM_u8CmdP(PSTR("ATH"), 5000, NULL_PTR);
}

u8 GSM_u8SendDtmf(char Copy_cKey)
{
	UART_u8SendStringFlashSynch(PSTR("AT+VTS=\""));
	UART_u8SendByteSynch((u8)Copy_cKey);
	UART_u8SendStringFlashSynch(PSTR("\"\r"));
	return GSM_u8Wait(GSM_TIMEOUT_SHORT, NULL_PTR, FALSE);
}

u8 GSM_u8SetSpeakerVolume(u8 v)
{
	return GSM_u8CmdNum(PSTR("AT+CLVL="), MIN(v, 100u));
}
u8 GSM_u8SetRingerVolume(u8 v)
{
	return GSM_u8CmdNum(PSTR("AT+CRSL="), MIN(v, 100u));
}
u8 GSM_u8SetMicGain(u8 g)
{
	return GSM_u8CmdNum(PSTR("AT+CMIC=0,"), MIN(g, 15u));
}
u8 GSM_u8SetMute(u8 on)
{
	return GSM_u8CmdNum(PSTR("AT+CMUT="), on ? 1u : 0u);
}

/*======================== SMS =============================================*/
u8 GSM_u8SendSms(const char *Copy_pcNumber, const char *Copy_pcText)
{
	u8 r;
	UART_u8SendStringFlashSynch(PSTR("AT+CMGS=\""));
	UART_u8SendStringSynch((const u8 *)Copy_pcNumber);
	UART_u8SendStringFlashSynch(PSTR("\"\r"));
	r = GSM_u8Wait(5000, NULL_PTR, TRUE); /* wait for "> " */
	if (r != E_OK)
	{
		UART_u8SendByteSynch(0x1B); /* ESC aborts */
		return E_NOT_OK;
	}
	while (*Copy_pcText)
	{
		u8 c = (u8)*Copy_pcText++;
		if ((c == 0x1Au) || (c == 0x1Bu))
		{
			c = ' ';
		}
		UART_u8SendByteSynch(c);
	}
	UART_u8SendByteSynch(0x1A); /* Ctrl+Z sends */
	return GSM_u8Wait(GSM_TIMEOUT_SMS, NULL_PTR, FALSE);
}

static u8 GSM_u8HookCmgr(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CMGR:")))
	{
		char st[12];
		GSM_u8QuotedField(l, 0, st, sizeof st);
		GSM_pstHdr->unread = (strstr_P(st, PSTR("UNREAD")) != NULL_PTR) ? TRUE : FALSE;
		GSM_u8QuotedFieldDec(l, 1, GSM_pstHdr->sender, GSM_NUM_LEN);
		GSM_u8QuotedField(l, 3, GSM_pstHdr->time, sizeof GSM_pstHdr->time);
		GSM_u8Tmp = 1;
		GSM_u8BodyHex = 2; /* decide on the first body piece */
		return TRUE;
	}
	if ((GSM_u8Tmp == 1u) && (strcmp_P(l, PSTR("OK")) != 0))
	{
		/* message body (long ones arrive in several pieces) */
		if (GSM_u8BodyHex == 2u)
		{
			u16 n = (u16)strlen(l);
			GSM_u8BodyHex = GSM_u8IsUcs2Hex(l, (u16)(n & ~3u)) ? 1u : 0u;
			GSM_u8DecNib = 0;
			GSM_u16DecAcc = 0;
		}
		if (GSM_u8BodyHex == 1u)
		{
			GSM_voidUcs2Append(l, GSM_pcOut, GSM_SMS_LEN);
		}
		else
		{
			u8 have = (u8)strlen(GSM_pcOut);
			while (*l && (have < (u8)(GSM_SMS_LEN - 1u)))
			{
				GSM_pcOut[have++] = *l++;
			}
			GSM_pcOut[have] = '\0';
		}
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8ReadSms(u8 Copy_u8Index, GSM_SmsHeader_t *Copy_pstHdr, char *Copy_pcText)
{
	u8 r;
	GSM_pstHdr = Copy_pstHdr;
	GSM_pcOut = Copy_pcText;
	GSM_pcOut[0] = '\0';
	GSM_u8Tmp = 0;
	Copy_pstHdr->index = Copy_u8Index;
	(void)GSM_u8CmdP(PSTR("AT+CSCS=\"UCS2\""), GSM_TIMEOUT_SHORT, NULL_PTR); /* everything as hex */
	UART_u8SendStringFlashSynch(PSTR("AT+CMGR="));
	GSM_voidSendNum(Copy_u8Index);
	UART_u8SendByteSynch('\r');
	r = GSM_u8Wait(5000, GSM_u8HookCmgr, FALSE);
	(void)GSM_u8CmdP(PSTR("AT+CSCS=\"GSM\""), GSM_TIMEOUT_SHORT, NULL_PTR); /* back, for sending */
	if (r != E_OK)
	{
		return E_NOT_OK;
	}
	return (GSM_u8Tmp == 1u) ? E_OK : E_NOT_OK; /* empty slot -> no header */
}

static u8 GSM_u8HookCmgl(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CMGL:")))
	{
		char st[12];
		GSM_stListHdr.index = GSM_u8ParseU8(l + 6);
		GSM_u8QuotedField(l, 0, st, sizeof st);
		GSM_stListHdr.unread = (strstr_P(st, PSTR("UNREAD")) != NULL_PTR) ? TRUE : FALSE;
		GSM_u8QuotedFieldDec(l, 1, GSM_stListHdr.sender, GSM_NUM_LEN);
		GSM_u8QuotedField(l, 3, GSM_stListHdr.time, sizeof GSM_stListHdr.time);
		GSM_u8HdrPending = 1;
		return TRUE;
	}
	if (GSM_u8HdrPending && (strcmp_P(l, PSTR("OK")) != 0))
	{
		/* the first piece of the body is enough for the inbox preview */
		static char prev[26];
		u16 n = (u16)strlen(l);
		const char *txt = l;
		GSM_u8HdrPending = 0;
		if (GSM_u8IsUcs2Hex(l, (u16)(n & ~3u)))
		{
			prev[0] = '\0';
			GSM_u8DecNib = 0;
			GSM_u16DecAcc = 0;
			GSM_voidUcs2Append(l, prev, sizeof prev);
			txt = prev;
		}
		if (!GSM_u8ListStop && GSM_pfListCb && !GSM_pfListCb(&GSM_stListHdr, txt))
		{
			GSM_u8ListStop = 1;
		}
		return TRUE;
	}
	if ((strcmp_P(l, PSTR("OK")) != 0) && !GSM_u8StartsWith(l, PSTR("ERROR")) &&
	    !GSM_u8StartsWith(l, PSTR("+CMS ERROR")) && !GSM_u8StartsWith(l, PSTR("+CME ERROR")))
	{
		return TRUE; /* extra body lines */
	}
	return FALSE;
}

u8 GSM_u8ListSms(GSM_ListCb_t Copy_pfCb)
{
	GSM_pfListCb = Copy_pfCb;
	GSM_u8HdrPending = 0;
	GSM_u8ListStop = 0;
	u8 r;
	(void)GSM_u8CmdP(PSTR("AT+CSCS=\"UCS2\""), GSM_TIMEOUT_SHORT, NULL_PTR);
	/* mode 1 = do not change REC UNREAD to REC READ while listing */
	r = GSM_u8CmdP(PSTR("AT+CMGL=\"ALL\",1"), GSM_TIMEOUT_LIST, GSM_u8HookCmgl);
	if (r != E_OK) /* some firmwares want the status word in UCS2 too */
	{
		r = GSM_u8CmdP(PSTR("AT+CMGL=\"0041004C004C\",1"), GSM_TIMEOUT_LIST, GSM_u8HookCmgl);
	}
	(void)GSM_u8CmdP(PSTR("AT+CSCS=\"GSM\""), GSM_TIMEOUT_SHORT, NULL_PTR);
	return r;
}

u8 GSM_u8DeleteSms(u8 Copy_u8Index)
{
	UART_u8SendStringFlashSynch(PSTR("AT+CMGD="));
	GSM_voidSendNum(Copy_u8Index);
	UART_u8SendByteSynch('\r');
	return GSM_u8Wait(5000, NULL_PTR, FALSE);
}

/*======================== info ============================================*/
static u8 GSM_u8HookCsq(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CSQ:")))
	{
		GSM_u8Tmp = GSM_u8ParseU8(l + 5);
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8GetSignal(void)
{
	GSM_u8Tmp = 99;
	(void)GSM_u8CmdP(PSTR("AT+CSQ"), GSM_TIMEOUT_SHORT, GSM_u8HookCsq);
	return GSM_u8Tmp;
}

static u16 GSM_u16Mv;
static u8 GSM_u8HookCbc(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CBC:")))
	{
		const char *c = strrchr(l, ',');
		u16 v = 0;
		if (c != NULL_PTR)
		{
			c++;
			while ((*c >= '0') && (*c <= '9'))
			{
				v = (u16)(v * 10u + (u16)(*c - '0'));
				c++;
			}
		}
		GSM_u16Mv = v;
		return TRUE;
	}
	return FALSE;
}

u16 GSM_u16GetSupplyMv(void)
{
	GSM_u16Mv = 0;
	(void)GSM_u8CmdP(PSTR("AT+CBC"), GSM_TIMEOUT_SHORT, GSM_u8HookCbc);
	return GSM_u16Mv;
}

u8 GSM_u8SignalBars(u8 rssi)
{
	if ((rssi == 99u) || (rssi < 2u))
	{
		return 0;
	}
	if (rssi < 10u)
	{
		return 1;
	}
	if (rssi < 15u)
	{
		return 2;
	}
	if (rssi < 20u)
	{
		return 3;
	}
	return 4;
}

static u8 GSM_u8HookCops(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+COPS:")))
	{
		GSM_u8QuotedField(l, 0, GSM_pcOut, GSM_u8OutLen);
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8GetOperator(char *Copy_pcBuf, u8 Copy_u8Len)
{
	GSM_pcOut = Copy_pcBuf;
	GSM_u8OutLen = Copy_u8Len;
	Copy_pcBuf[0] = '\0';
	if (GSM_u8CmdP(PSTR("AT+COPS?"), 3000, GSM_u8HookCops) != E_OK)
	{
		return E_NOT_OK;
	}
	return (Copy_pcBuf[0] != '\0') ? E_OK : E_NOT_OK;
}

static u8 GSM_u8HookCclk(const char *l)
{
	if (GSM_u8StartsWith(l, PSTR("+CCLK:")))
	{
		GSM_u8QuotedField(l, 0, GSM_pcOut, 18);
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8GetTime(u8 *h, u8 *m, u8 *d, u8 *mo)
{
	char t[18]; /* "yy/MM/dd,hh:mm:ss" */
	GSM_pcOut = t;
	t[0] = '\0';
	if (GSM_u8CmdP(PSTR("AT+CCLK?"), GSM_TIMEOUT_SHORT, GSM_u8HookCclk) != E_OK)
	{
		return E_NOT_OK;
	}
	if (strlen(t) < 14u)
	{
		return E_NOT_OK;
	}
	if (GSM_u8ParseU8(t) < 20u)
	{
		return E_NOT_OK;
	} /* clock not set by network */
	*mo = GSM_u8ParseU8(t + 3);
	*d = GSM_u8ParseU8(t + 6);
	*h = GSM_u8ParseU8(t + 9);
	*m = GSM_u8ParseU8(t + 12);
	return E_OK;
}

static u8 GSM_u8HookGsn(const char *l)
{
	if ((l[0] >= '0') && (l[0] <= '9'))
	{
		strncpy(GSM_pcOut, l, 15);
		GSM_pcOut[15] = '\0';
		return TRUE;
	}
	return FALSE;
}

u8 GSM_u8GetImei(char *Copy_pcBuf)
{
	GSM_pcOut = Copy_pcBuf;
	Copy_pcBuf[0] = '\0';
	return GSM_u8CmdP(PSTR("AT+GSN"), GSM_TIMEOUT_SHORT, GSM_u8HookGsn);
}
