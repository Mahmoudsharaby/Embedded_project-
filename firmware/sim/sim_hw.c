/* Simulation back-end: framebuffer TFT + stubs for MCAL/HAL used by APP */
#include <stdio.h>
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TOUCH/TOUCH_interface.h"
#include "../HAL/BUTTON/BUTTON_interface.h"
#include "../HAL/GSM/GSM_interface.h"
#include "../MCAL/ADC/ADC_int.h"
#include "../MCAL/EEPROM/EEPROM_interface.h"

u16 g_fb[TFT_H][TFT_W];
static u16 wx0, wy0, wx1, wy1, cx, cy;
void TFT_voidInit(void) {}
u16  TFT_u16ReadID(void) { return 0x9341; }
void TFT_voidRestoreBus(void) {}
void TFT_voidSetWindow(u16 x0, u16 y0, u16 x1, u16 y1) { wx0=x0; wy0=y0; wx1=x1; wy1=y1; cx=x0; cy=y0; }
void TFT_voidPushPixel(u16 c) {
    if (cy <= wy1 && cx < TFT_W && cy < TFT_H) g_fb[cy][cx] = c;
    if (++cx > wx1) { cx = wx0; cy++; }
}
void TFT_voidPushColor(u16 c, u32 n) { while (n--) TFT_voidPushPixel(c); }
void TFT_voidEndWrite(void) {}

/* timer */
u32 g_simMs = 100000;
void SYSTICK_voidInit(void) {}
u32  SYSTICK_u32Millis(void) { return g_simMs; }
void SYSTICK_voidDelayMs(u16 ms) { g_simMs += ms; }
u8   SYSTICK_u8Elapsed(u32 s, u32 p) { return (g_simMs - s) >= p; }

/* ADC */
u8 ADC_u8Init(void) { return E_OK; }
u8 ADC_u8ReadChannelBlocking(ADC_ChannelType c, ADC_ValueReadType *v) { (void)c; *v = 800; return E_OK; }
u8 ADC_u8ReadMilliVolt(ADC_ChannelType c, u16 *v) { (void)c; *v = 3950; return E_OK; }

/* EEPROM */
static u8 ee[1024];
u8 EEPROM_u8ReadByte(u16 a, u8 *d) { *d = ee[a & 1023]; return E_OK; }
u8 EEPROM_u8WriteByte(u16 a, u8 d) { ee[a & 1023] = d; return E_OK; }
u8 EEPROM_u8ReadBlock(u16 a, void *d, u16 n) { memcpy(d, &ee[a], n); return E_OK; }
u8 EEPROM_u8WriteBlock(u16 a, const void *s, u16 n) { memcpy(&ee[a], s, n); return E_OK; }

/* touch / buttons */
void TOUCH_voidInit(void) {}
void TOUCH_voidSetCalibration(const TOUCH_Calib_t *c) { (void)c; }
void TOUCH_voidGetDefaultCalibration(TOUCH_Calib_t *c) { memset(c, 0, sizeof *c); }
u8   TOUCH_u8ReadRaw(u16 *x, u16 *y) { (void)x; (void)y; return 0; }
u8   TOUCH_u8Read(TOUCH_Point_t *p) { (void)p; return 0; }
u8   TOUCH_u8GetEvent(TOUCH_Point_t *p) { (void)p; return 0; }
u8   TOUCH_u8IsHeld(void) { return 0; }
void BUTTON_voidInit(void) {}
u8   BUTTON_u8GetPressed(void) { return BUTTON_NONE; }

/* GSM with canned data */
static const char *smsS[] = { "+201092565000", "Etisalat", "VF-CASH", "+201005556667", "+201224443332", "+201007778889" };
static const char *smsT[] = {
  "\xA3\xA1\x8E \x86\x92\x89\xA6\xA3\xA2\x89 \x86\xA3\x90\xA1\xA4 01110222170 \xA4\xA5 \x90\x94\xA9\x8E\xA2",
  "\xA4\x90\x8C\x87\x86 \xA2\xA9\xA0 \x8C\x86\xA3\xA2? \x86\x89\x94\xA3 \x87\xA9",
  "Are we still meeting at the lab at 3? Bring the SIM800L board please.",
  "Your proposal looks good, send me the final PDF.",
  "You received 50.00 EGP. Balance 120.50 EGP.",
  "Did the touch screen work with the kit?",
  "Call me when you are free",
  "Test message from the AVR phone" };
static const u8 smsU[] = { 1, 1, 0, 0, 0, 0 };
void GSM_voidInit(void) {}
void GSM_voidHardReset(void) {}
u8 GSM_u8Sync(void) { return E_OK; }
u8 GSM_u8Configure(void) { return E_OK; }
u8 GSM_u8CheckSim(void) { return E_OK; }
u8 GSM_u8GetRegistration(void) { return GSM_REG_HOME; }
void GSM_voidTask(void) {}
u8 GSM_u8GetEvent(GSM_Event_t *e) { (void)e; return 0; }
const char *GSM_pcGetCallerNumber(void) { return "+201001234567"; }
u8 GSM_u8RingFlag(void) { return 0; }
u8 GSM_u8Dial(const char *n) { (void)n; return E_OK; }
u8 GSM_u8Answer(void) { return E_OK; }
u8 GSM_u8HangUp(void) { return E_OK; }
u8 GSM_u8SendDtmf(char k) { (void)k; return E_OK; }
u8 GSM_u8SetSpeakerVolume(u8 v) { (void)v; return E_OK; }
u8 GSM_u8SetRingerVolume(u8 v) { (void)v; return E_OK; }
u8 GSM_u8SetMicGain(u8 v) { (void)v; return E_OK; }
u8 GSM_u8SetMute(u8 v) { (void)v; return E_OK; }
u8 GSM_u8SendSms(const char *n, const char *t) { (void)n; (void)t; return E_OK; }
u8 GSM_u8ReadSms(u8 i, GSM_SmsHeader_t *h, char *t) {
  h->index = i; h->unread = 0; strcpy(h->sender, smsS[i-1]); strcpy(h->time, "26/11/26,15:42:10"); strcpy(t, smsT[i-1]); return E_OK; }
u8 GSM_u8ListSms(GSM_ListCb_t cb) {
  for (int i = 0; i < 6; i++) { GSM_SmsHeader_t h; h.index = i+1; h.unread = smsU[i]; strcpy(h.sender, smsS[i]); strcpy(h.time, "26/11/26,15:42:10");
    if (!cb(&h, smsT[i])) break; } return E_OK; }
u8 GSM_u8DeleteSms(u8 i) { (void)i; return E_OK; }
u8 GSM_u8GetSignal(void) { return 18; }
u8 GSM_u8SignalBars(u8 r) { return r >= 20 ? 4 : r >= 15 ? 3 : r >= 10 ? 2 : 1; }
u8 GSM_u8GetOperator(char *b, u8 l) { (void)l; strcpy(b, "vodafone EG"); return E_OK; }
u8 GSM_u8GetTime(u8 *h, u8 *m, u8 *d, u8 *mo) { *h=15; *m=50; *d=26; *mo=11; return E_OK; }
u8 GSM_u8GetImei(char *b) { strcpy(b, "861234050123456"); return E_OK; }

void SIM_voidSave(const char *name) {
  char p[256]; snprintf(p, sizeof p, "out/%s.ppm", name);
  FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", TFT_W, TFT_H);
  for (int y = 0; y < TFT_H; y++) for (int x = 0; x < TFT_W; x++) {
    u16 c = g_fb[y][x]; unsigned char rgb[3] = { (unsigned char)(((c >> 11) & 31) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31) };
    fwrite(rgb, 1, 3, f); }
  fclose(f);
}
