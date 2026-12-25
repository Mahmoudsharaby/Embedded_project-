/******************************************************************************
 * File        : TFT_interface.h
 * Layer       : HAL
 * Description : Low-level ILI9341 driver: init, address window, pixel push.
 *               Drawing primitives and text live in GFX_interface.h.
 *****************************************************************************/
#ifndef TFT_INTERFACE_H_
#define TFT_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

#define TFT_W 240u
#define TFT_H 320u

/* RGB565 colour from 8-bit R, G, B */
#define RGB565(R, G, B) ((u16)((((u16)(R) & 0xF8u) << 8) | (((u16)(G) & 0xFCu) << 3) | ((u16)(B) >> 3)))

void TFT_voidInit(void);
u16 TFT_u16ReadID(void);                                /* 0x9341 for ILI9341 */
void TFT_voidSetWindow(u16 x0, u16 y0, u16 x1, u16 y1); /* then push pixels */
void TFT_voidPushColor(u16 Copy_u16Color, u32 Copy_u32Count);
void TFT_voidPushPixel(u16 Copy_u16Color); /* one pixel inside an open window */
void TFT_voidEndWrite(void);               /* release CS */

/* The touch panel shares CS/RS/D0/D1. Call before reading touch, then
 * TFT_voidRestoreBus() afterwards (the touch driver does this itself). */
void TFT_voidRestoreBus(void);

void TFT_voidSleep(void); /* display off + Sleep In (PCB: LCD power cut) */
void TFT_voidWake(void);  /* back on; the picture is kept (prototype) or redrawn (PCB) */

#endif /* TFT_INTERFACE_H_ */
