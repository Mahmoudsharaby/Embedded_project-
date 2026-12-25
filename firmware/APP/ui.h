/******************************************************************************
 * File        : ui.h
 * Layer       : APP
 * Description : Screen manager, shared UI state, widgets and screen handlers.
 *****************************************************************************/
#ifndef UI_H_
#define UI_H_

#include "../utilities/STD_TYPES.h"
#include "../HAL/GSM/GSM_interface.h"
#include "storage.h"
#include "textinput.h"

/*------------------------------ screens ----------------------------------*/
typedef enum
{
	SCR_HOME = 0,
	SCR_DIALER,
	SCR_CALL,
	SCR_INCOMING,
	SCR_INBOX,
	SCR_SMS_READ,
	SCR_SMS_COMPOSE,
	SCR_CONTACTS,
	SCR_CONTACT_VIEW,
	SCR_CONTACT_EDIT,
	SCR_SETTINGS,
	SCR_ABOUT,
	SCR_CALIBRATE,
	SCR_COUNT
} Screen_t;

/*------------------------------ call state -------------------------------*/
typedef enum
{
	CALL_IDLE = 0,
	CALL_DIALING,
	CALL_RINGING, /* remote phone ringing */
	CALL_ACTIVE,
	CALL_INCOMING
} CallState_t;

/*------------------------------ shared state -----------------------------*/
typedef struct
{
	u8 rssi;
	u8 bars;
	u16 battMv;
	u8 hour, min, day, month;
	u8 timeValid;
	u8 modemOk;
	u8 unread;
	char op[14];
	u16 lcdId;
} Status_t;

extern Status_t g_status;
extern Screen_t g_screen;
extern Screen_t g_returnScreen; /* where to go after a call / SMS */
extern CallState_t g_call;
extern u32 g_callStart;
extern char g_number[GSM_NUM_LEN]; /* dial / SMS target */
extern char g_text[GSM_SMS_LEN];   /* SMS body (read / compose) */
extern GSM_SmsHeader_t g_sms;      /* SMS being read */
extern u8 g_contactSel;            /* selected contact ordinal */

/*------------------------------ manager ----------------------------------*/
void UI_voidInit(void);
void UI_voidGoTo(Screen_t s);
void UI_voidOnTouch(s16 x, s16 y);
void UI_voidOnTouchUp(void);
void UI_voidOnButton(u8 btn);
void UI_voidOnGsmEvent(const GSM_Event_t *e);
void UI_voidTick(void);                /* every 1 s */
void UI_voidPoll20ms(void);            /* calibration screen uses raw touch */
void UI_voidRefreshStatus(u8 full);    /* query modem + battery, redraw bar */
void UI_voidToast_P(const char *msgP); /* short message in the status bar */

/* Actions shared by screens */
void UI_voidStartCall(const char *number);
void UI_voidEndCall(void);
void UI_voidDisplayName(const char *number, char *out); /* contact name or number */

/*------------------------------ widgets ----------------------------------*/
typedef struct
{
	s16 x, y, w, h;
} Rect_t;

u8 UI_u8Hit(const Rect_t *r, s16 x, s16 y);
void UI_voidDrawStatusBar(void);
void UI_voidDrawTitle_P(const char *titleP, u8 back, const char *actionP);
void UI_voidDrawTitle(const char *title, u8 back, const char *actionP);
void UI_voidClearContent(void);
void UI_voidDrawButton_P(const Rect_t *r, const char *labelP, u16 bg, u16 fg, u8 size);
void UI_voidDrawKey(s16 x, s16 y, s16 w, s16 h, const char *mainP, const char *subP, u16 bg, u8 mainSize);
u8 UI_u8TitleHit(s16 x, s16 y); /* 1 = back, 2 = action, 0 = none */
void UI_voidDrawFooter(u8 page, u8 pages);
u8 UI_u8FooterHit(s16 x, s16 y); /* 1 = prev, 2 = next */
void UI_voidDrawWrapped(s16 x, s16 y, s16 w, s16 maxY, const char *text, u16 fg, u16 bg, u8 size);
void UI_voidDrawU8(s16 x, s16 y, u8 v, u16 fg, u16 bg, u8 size);
void UI_voidFormatTime(char *out, u8 h, u8 m); /* "hh:mm" */

/* Keypad grid (3 x 4): returns key 0..11 = 1..9, *, 0, #  or 0xFF */
u8 UI_u8GridHit(s16 top, s16 keyH, s16 gap, s16 x, s16 y);
void UI_voidGridRect(s16 top, s16 keyH, s16 gap, u8 key, Rect_t *r);
extern const char UI_acKeyChars[12]; /* "123456789*0#" */
const char *UI_pcKeyMain(u8 key);    /* flash string "1".."#" */

/* On-screen multi-tap keyboard (shared by SMS composer and contact editor) */
#define KBD_TOP   152
#define KBD_KEY_H 39
#define KBD_GAP   3
void KBD_voidDraw(const TextInput_t *t);
void KBD_voidDrawKey(const TextInput_t *t, u8 k, u16 bg);
u8 KBD_u8Hit(s16 x, s16 y);
/* Edit box showing the tail of the text, pending multi-tap char highlighted */
void KBD_voidDrawText(s16 y, s16 h, const TextInput_t *t, u8 lines, u16 bg);

/* Icons */
void UI_voidIconPhone(s16 cx, s16 cy, u16 c, u16 bg);
void UI_voidIconMail(s16 cx, s16 cy, u16 c, u16 bg);
void UI_voidIconPerson(s16 cx, s16 cy, u16 c, u16 bg);
void UI_voidIconGear(s16 cx, s16 cy, u16 c, u16 bg);

/*------------------------------ screen handlers --------------------------*/
#define DECLARE_SCREEN(N)                                                                                              \
	void N##_voidEnter(void);                                                                                          \
	void N##_voidTouch(s16 x, s16 y);                                                                                  \
	void N##_voidTick(void)
DECLARE_SCREEN(Home);
DECLARE_SCREEN(Dialer);
DECLARE_SCREEN(Call);
DECLARE_SCREEN(Incoming);
DECLARE_SCREEN(Inbox);
DECLARE_SCREEN(SmsRead);
DECLARE_SCREEN(Compose);
DECLARE_SCREEN(Contacts);
DECLARE_SCREEN(ContactView);
DECLARE_SCREEN(ContactEdit);
DECLARE_SCREEN(Settings);
DECLARE_SCREEN(About);
DECLARE_SCREEN(Calibrate);

void Call_voidUpdate(void);     /* redraw call status line */
void Call_voidReset(void);      /* new call: pad hidden, unmuted */
void Incoming_voidUpdate(void); /* caller number became known */
void Inbox_voidReload(void);
void Home_voidUpdateBadge(void);
void Calibrate_voidPoll(void);
void Compose_voidStart(const char *number); /* open composer with optional number */

#endif /* UI_H_ */
