/* Renders every screen of the real APP code into out/*.ppm */
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../HAL/TFT/GFX_interface.h"
#include "../APP/theme.h"
#include "../APP/storage.h"
#include "../APP/ui.h"
#include "../APP/textinput.h"

void SIM_voidSave(const char *name);
extern u32 g_simMs;
extern u32 g_toastUntil;

int main(void)
{
    ST_voidLoad();
    UI_voidInit();
    PB_u8Add("Ahmed", "+201001234567");
    PB_u8Add("Dr. Amr", "+201112223334");
    PB_u8Add("Mom", "+201005556667");
    PB_u8Add("Omar (lab)", "+201224443332");
    g_status.modemOk = 1; g_status.lcdId = 0x9341;
    UI_voidRefreshStatus(1);
    g_status.unread = 2;

    /* splash replica (from main.c) */
    GFX_voidFillScreen(C_BG); UI_voidIconPhone(116, 70, C_ACCENT, C_BG);
    GFX_voidDrawStringCentered(0, 240, 104, "AVR GSM Phone", C_TEXT, C_BG, 2);
    GFX_voidDrawStringCentered(0, 240, 126, "ATmega32A + SIM800L", C_SUBTEXT, C_BG, 1);
    const char *st[] = { "Display", "Modem (SIM800L)", "SIM card", "Network" };
    for (int i = 0; i < 4; i++) { GFX_voidDrawString(30, 150 + i*20, st[i], C_SUBTEXT, C_BG, 1);
        GFX_voidDrawString(176, 150 + i*20, i < 3 ? "OK" : "...", i < 3 ? C_GREEN : C_SUBTEXT, C_BG, 1); }
    SIM_voidSave("01_splash");

    UI_voidGoTo(SCR_HOME);              SIM_voidSave("02_home");
    strcpy(g_number, "01001234567"); UI_voidGoTo(SCR_DIALER); SIM_voidSave("03_dialer");
    g_call = CALL_RINGING; Call_voidReset(); UI_voidGoTo(SCR_CALL); SIM_voidSave("04_call_ringing");
    g_call = CALL_ACTIVE; g_callStart = g_simMs - 83000; UI_voidGoTo(SCR_CALL); SIM_voidSave("05_call_active");
    Call_voidTouch(204, 234);           SIM_voidSave("06_call_dtmf");
    Call_voidReset();
    strcpy(g_number, "+201001234567"); g_call = CALL_INCOMING; UI_voidGoTo(SCR_INCOMING); SIM_voidSave("07_incoming");
    g_call = CALL_IDLE;
    g_status.unread = 2; UI_voidGoTo(SCR_INBOX); SIM_voidSave("08_inbox");
    g_sms.index = 1; UI_voidGoTo(SCR_SMS_READ); SIM_voidSave("09_sms_read");
    Compose_voidStart("+201112223334");
    /* type "Hi Dr" with multi-tap: 4 4 (h) 4 4 4 (i) ... simulated */
    int keys[] = { 3,3, -1, 2,2, -1, 4,4,4, -1, 4,4,4, -1, 5,5,5 };
    for (unsigned i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (keys[i] < 0) { g_simMs += 1200; continue; }
        Compose_voidTouch(0, 0); /* no-op */
        { Rect_t r; UI_voidGridRect(KBD_TOP, KBD_KEY_H, KBD_GAP, (u8)keys[i], &r); Compose_voidTouch(r.x + 5, r.y + 5); }
        g_simMs += 200; }
    SIM_voidSave("10_compose");
    UI_voidGoTo(SCR_CONTACTS);          SIM_voidSave("11_contacts");
    g_contactSel = 1; UI_voidGoTo(SCR_CONTACT_VIEW); SIM_voidSave("12_contact_view");
    UI_voidGoTo(SCR_CONTACT_EDIT);
    { int k[] = { 6, -1, 0+1, -1, 4+1 }; (void)k; }
    { Rect_t r; int ks[] = { 6,6,6,6, -2, 1, -2, 5, -2, 3,3,3 }; for (unsigned i=0;i<12;i++){ if (ks[i]<0){g_simMs+=1200;continue;} UI_voidGridRect(KBD_TOP,KBD_KEY_H,KBD_GAP,(u8)ks[i],&r); ContactEdit_voidTouch(r.x+5,r.y+5); g_simMs+=150;} }
    SIM_voidSave("13_contact_edit");
    UI_voidGoTo(SCR_SETTINGS);          SIM_voidSave("14_settings");
    UI_voidGoTo(SCR_ABOUT);             SIM_voidSave("15_about");
    UI_voidGoTo(SCR_CALIBRATE);         SIM_voidSave("16_calibrate");
    g_toastUntil = g_simMs + 2000; strcpy(((char*)0) ? 0 : (char[1]){0}, "");
    return 0;
}
