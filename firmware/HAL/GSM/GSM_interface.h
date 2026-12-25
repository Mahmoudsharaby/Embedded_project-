/******************************************************************************
 * File        : GSM_interface.h
 * Layer       : HAL
 * Description : SIM800L driver.
 *   - GSM_voidTask() must run often (main loop). It parses modem lines and turns
 *     unsolicited messages (RING, +CMTI, NO CARRIER, ...) into events.
 *   - Command functions block until OK/ERROR/timeout; while waiting they keep
 *     parsing, so no event is lost.
 *****************************************************************************/
#ifndef GSM_INTERFACE_H_
#define GSM_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

#define GSM_NUM_LEN 20u  /* phone number buffer incl. '\0' */
#define GSM_SMS_LEN 161u /* 160 chars + '\0' */

/* Events */
#define GSM_EVT_NONE           0u
#define GSM_EVT_INCOMING_CALL  1u /* data: caller number (GSM_pcGetCallerNumber) */
#define GSM_EVT_REMOTE_RINGING 2u /* outgoing call is ringing */
#define GSM_EVT_CALL_CONNECTED 3u /* outgoing call answered */
#define GSM_EVT_CALL_ENDED     4u /* param: GSM_END_* */
#define GSM_EVT_NEW_SMS        5u /* param: SIM storage index */
#define GSM_EVT_MODEM_READY    6u
#define GSM_EVT_POWER_WARNING  7u /* under/over-voltage reported by modem */

#define GSM_END_NORMAL    0u /* NO CARRIER */
#define GSM_END_BUSY      1u
#define GSM_END_NO_ANSWER 2u

typedef struct
{
	u8 type;
	u8 param;
} GSM_Event_t;

/* Network registration status (AT+CREG) */
#define GSM_REG_NONE      0u
#define GSM_REG_HOME      1u
#define GSM_REG_SEARCHING 2u
#define GSM_REG_DENIED    3u
#define GSM_REG_ROAMING   5u

typedef struct
{
	u8 index;
	u8 unread;
	char sender[GSM_NUM_LEN];
	char time[18]; /* "yy/MM/dd,hh:mm:ss" */
} GSM_SmsHeader_t;

/* Called by GSM_u8ListSms for each message: return FALSE to stop */
typedef u8 (*GSM_ListCb_t)(const GSM_SmsHeader_t *hdr, const char *text);

/* ---- start-up ---- */
void GSM_voidInit(void);        /* pins + UART */
void GSM_voidHardReset(void);   /* pulse RST, wait boot */
u8 GSM_u8Sync(void);            /* auto-baud: AT until OK */
u8 GSM_u8Configure(void);       /* echo off, text mode, CLIP, CNMI ... */
u8 GSM_u8CheckSim(void);        /* E_OK if SIM ready */
u8 GSM_u8GetRegistration(void); /* GSM_REG_* or 0xFF on error */

/* ---- background ---- */
void GSM_voidTask(void);
u8 GSM_u8GetEvent(GSM_Event_t *Copy_pstEvt);
const char *GSM_pcGetCallerNumber(void);
u8 GSM_u8RingFlag(void); /* read-and-clear, RI pin */

/* ---- calls ---- */
u8 GSM_u8Dial(const char *Copy_pcNumber);
u8 GSM_u8Answer(void);
u8 GSM_u8HangUp(void);
u8 GSM_u8SendDtmf(char Copy_cKey);
u8 GSM_u8SetSpeakerVolume(u8 Copy_u8Vol); /* 0..100 */
u8 GSM_u8SetRingerVolume(u8 Copy_u8Vol);  /* 0..100 */
u8 GSM_u8SetMicGain(u8 Copy_u8Gain);      /* 0..15 */
u8 GSM_u8SetMute(u8 Copy_u8On);

/* ---- SMS ---- */
u8 GSM_u8SendSms(const char *Copy_pcNumber, const char *Copy_pcText);
u8 GSM_u8ReadSms(u8 Copy_u8Index, GSM_SmsHeader_t *Copy_pstHdr, char *Copy_pcText);
u8 GSM_u8ListSms(GSM_ListCb_t Copy_pfCb);
u8 GSM_u8DeleteSms(u8 Copy_u8Index);

/* ---- info ---- */
u8 GSM_u8GetSignal(void);            /* RSSI 0..31, 99 = unknown */
u8 GSM_u8SignalBars(u8 Copy_u8Rssi); /* 0..4 */
u16 GSM_u16GetSupplyMv(void);
u8 GSM_u8GetPowerMsgCount(void);                           /* how many UNDER/OVER-VOLTAGE messages the modem sent */
const char *GSM_pcGetPowerMsg(void);                       /* text of the last one */
u8 GSM_u8MapUcs2(u16 Copy_u16Cp);                          /* unicode -> phone charset (Arabic 0x80..0xA9) */
void GSM_voidSleepPrepare(void);                           /* before MCU power-down: RING wakes it, modem may sleep */
void GSM_voidSleepResume(void);                            /* after wake-up */
u8 GSM_u8ConfigureSms(void);                               /* text mode + CNMI, retried; call on SMS Ready */
void GSM_voidSetLineLogger(void (*Copy_pf)(const char *)); /* every modem line (diagnostics) */
u8 GSM_u8RawCmdP(const char *Copy_pcCmdP, char *Copy_pcOut, u8 Copy_u8Len, u16 Copy_u16Timeout);
    /* diagnostics */ /* AT+CBC: module supply in mV, 0 on error */
u8 GSM_u8GetOperator(char *Copy_pcBuf, u8 Copy_u8Len);
u8 GSM_u8GetTime(u8 *Copy_pu8Hour, u8 *Copy_pu8Min, u8 *Copy_pu8Day, u8 *Copy_pu8Month);
u8 GSM_u8GetImei(char *Copy_pcBuf); /* 16 bytes */

#endif /* GSM_INTERFACE_H_ */
