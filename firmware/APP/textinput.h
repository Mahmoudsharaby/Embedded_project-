/******************************************************************************
 * File        : textinput.h
 * Layer       : APP
 * Description : Multi-tap (T9-style) text entry on a 12-key pad.
 *               Same key tapped again within 1 s cycles letters (2 -> a b c 2).
 *               '*' changes mode (Abc / abc / ABC / 123), '#' deletes, '0' = space.
 *****************************************************************************/
#ifndef TEXTINPUT_H_
#define TEXTINPUT_H_

#include "../utilities/STD_TYPES.h"

#define TI_MODE_LOWER  0u
#define TI_MODE_UPPER  1u
#define TI_MODE_DIGITS 2u
#define TI_MODE_PHONE  3u /* digits, '*' -> '+', for phone numbers */
#define TI_MODE_CAPS1  4u /* "Abc": capital at start / after ". ", else lower */

typedef struct
{
	char *buf;
	u8 max; /* max characters (buffer must hold max + 1) */
	u8 len;
	u8 mode;
	s8 pendKey; /* key being cycled, -1 = none */
	u8 pendIdx;
	u32 lastTap;
} TextInput_t;

void TI_voidInit(TextInput_t *t, char *buf, u8 max, u8 mode);
u8 TI_u8Key(TextInput_t *t, u8 key);             /* key 0..11; TRUE if text/mode changed */
u8 TI_u8Tick(TextInput_t *t);                    /* commit after timeout; TRUE if changed */
const char *TI_pcModeName(const TextInput_t *t); /* flash string */
const char *TI_pcKeyLetters(u8 key);             /* flash string for key label */

#endif /* TEXTINPUT_H_ */
