/******************************************************************************
 * File        : GFX_interface.h
 * Layer       : HAL
 * Description : Drawing primitives and scalable 5x7 text on top of the TFT
 *               driver. No frame buffer: everything is drawn straight to the
 *               display RAM (the ATmega32 has only 2 KB of SRAM).
 *****************************************************************************/
#ifndef GFX_INTERFACE_H_
#define GFX_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"
#include "TFT_interface.h"

#define GFX_CHAR_W(S) (6u * (S)) /* incl. 1 column spacing */
#define GFX_CHAR_H(S) (8u * (S))

void GFX_voidFillScreen(u16 c);
void GFX_voidFillRect(s16 x, s16 y, s16 w, s16 h, u16 c);
void GFX_voidDrawPixel(s16 x, s16 y, u16 c);
void GFX_voidDrawHLine(s16 x, s16 y, s16 w, u16 c);
void GFX_voidDrawVLine(s16 x, s16 y, s16 h, u16 c);
void GFX_voidDrawRect(s16 x, s16 y, s16 w, s16 h, u16 c);
void GFX_voidDrawLine(s16 x0, s16 y0, s16 x1, s16 y1, u16 c);
void GFX_voidFillCircle(s16 cx, s16 cy, s16 r, u16 c);
void GFX_voidFillRoundRect(s16 x, s16 y, s16 w, s16 h, s16 r, u16 c);

void GFX_voidDrawChar(s16 x, s16 y, char ch, u16 fg, u16 bg, u8 size);
void GFX_voidDrawCharJ(s16 x, s16 y, char ch, u8 join, u16 fg, u16 bg, u8 size);              /* Arabic joining */
void GFX_voidDrawLineBidi(s16 x, s16 w, s16 y, const char *s, u8 n, u16 fg, u16 bg, u8 size); /* Arabic RTL */
u8 GFX_u8IsArabic(char ch); /* phone code 0x80..0xA9 */
u8 GFX_u8ArJoinsNext(char ch);
void GFX_voidDrawString(s16 x, s16 y, const char *s, u16 fg, u16 bg, u8 size);
void GFX_voidDrawString_P(s16 x, s16 y, const char *s, u16 fg, u16 bg, u8 size); /* PSTR */
void GFX_voidDrawStringN(s16 x, s16 y, const char *s, u8 n, u16 fg, u16 bg, u8 size);
/* Text centred inside a box of width w starting at x */
void GFX_voidDrawStringCentered(s16 x, s16 w, s16 y, const char *s, u16 fg, u16 bg, u8 size);
void GFX_voidDrawStringCentered_P(s16 x, s16 w, s16 y, const char *s, u16 fg, u16 bg, u8 size);
u16 GFX_u16TextWidth(u8 len, u8 size);

#endif /* GFX_INTERFACE_H_ */
