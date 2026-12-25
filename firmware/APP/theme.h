/******************************************************************************
 * File        : theme.h
 * Layer       : APP
 * Description : Colours and layout constants for the 240 x 320 portrait UI.
 *****************************************************************************/
#ifndef THEME_H_
#define THEME_H_

#include "../HAL/TFT/TFT_interface.h"

/* Colours (RGB565) */
#define C_BG       RGB565(16, 22, 36)
#define C_STATUS   RGB565(8, 12, 22)
#define C_PANEL    RGB565(30, 42, 66)
#define C_KEY      RGB565(44, 58, 88)
#define C_KEY_DOWN RGB565(90, 110, 150)
#define C_TEXT     RGB565(255, 255, 255)
#define C_SUBTEXT  RGB565(150, 162, 186)
#define C_ACCENT   RGB565(201, 148, 58)
#define C_GREEN    RGB565(40, 168, 88)
#define C_RED      RGB565(214, 60, 60)
#define C_BLUE     RGB565(50, 118, 220)
#define C_ORANGE   RGB565(232, 136, 40)
#define C_GRAY     RGB565(96, 106, 128)
#define C_DIVIDER  RGB565(40, 52, 78)
#define C_BLACK    0x0000u
#define C_WHITE    0xFFFFu

/* Layout */
#define STATUS_H  20
#define TITLE_Y   20
#define TITLE_H   34
#define CONTENT_Y (TITLE_Y + TITLE_H)

#define LIST_ROW_H 48
#define LIST_ROWS  5
#define LIST_Y     (CONTENT_Y + 2)
#define FOOTER_Y   296

#endif /* THEME_H_ */
