/******************************************************************************
 * File        : textinput.c
 * Layer       : APP
 * Description : Multi-tap text entry implementation.
 *****************************************************************************/
#include <string.h>
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "textinput.h"

#define TI_TIMEOUT_MS 1000u

/* Characters for keys 1..9, *, 0, # (index 0..11) */
static const char TI_k1[] PROGMEM = ".,?!1'-";
static const char TI_k2[] PROGMEM = "abc2";
static const char TI_k3[] PROGMEM = "def3";
static const char TI_k4[] PROGMEM = "ghi4";
static const char TI_k5[] PROGMEM = "jkl5";
static const char TI_k6[] PROGMEM = "mno6";
static const char TI_k7[] PROGMEM = "pqrs7";
static const char TI_k8[] PROGMEM = "tuv8";
static const char TI_k9[] PROGMEM = "wxyz9";
static const char TI_k0[] PROGMEM = " 0";
static const char TI_kNone[] PROGMEM = "";

static const char *const TI_apcSets[12] PROGMEM = {TI_k1, TI_k2, TI_k3, TI_k4,    TI_k5, TI_k6,
                                                   TI_k7, TI_k8, TI_k9, TI_kNone, TI_k0, TI_kNone};

static const char TI_m0[] PROGMEM = "abc";
static const char TI_m1[] PROGMEM = "ABC";
static const char TI_m2[] PROGMEM = "123";
static const char TI_m3[] PROGMEM = "+123";
static const char TI_m4[] PROGMEM = "Abc";
static const char *const TI_apcModes[5] PROGMEM = {TI_m0, TI_m1, TI_m2, TI_m3, TI_m4};
/* '*' cycles: Abc -> abc -> ABC -> 123 -> Abc */
static const u8 TI_au8NextMode[5] PROGMEM = {TI_MODE_UPPER, TI_MODE_DIGITS, TI_MODE_CAPS1, TI_MODE_PHONE,
                                             TI_MODE_LOWER};

static const char TI_acDigits[] PROGMEM = "123456789*0#";

const char *TI_pcKeyLetters(u8 key)
{
	return (const char *)pgm_read_ptr(&TI_apcSets[key]);
}

const char *TI_pcModeName(const TextInput_t *t)
{
	return (const char *)pgm_read_ptr(&TI_apcModes[t->mode]);
}

void TI_voidInit(TextInput_t *t, char *buf, u8 max, u8 mode)
{
	t->buf = buf;
	t->max = max;
	t->len = (u8)strlen(buf);
	t->mode = mode;
	t->pendKey = -1;
	t->pendIdx = 0;
	t->lastTap = 0;
}

static u8 TI_u8WantCapital(const TextInput_t *t)
{
	u8 pos = t->len; /* position of the next char */
	if (t->mode == TI_MODE_UPPER)
	{
		return TRUE;
	}
	if (t->mode != TI_MODE_CAPS1)
	{
		return FALSE;
	}
	if (pos == 0u)
	{
		return TRUE;
	}
	return ((pos >= 2u) && (t->buf[pos - 1u] == ' ') &&
	        ((t->buf[pos - 2u] == '.') || (t->buf[pos - 2u] == '?') || (t->buf[pos - 2u] == '!')))
	           ? TRUE
	           : FALSE;
}

static void TI_voidPut(TextInput_t *t, char c)
{
	if (t->len < t->max)
	{
		t->buf[t->len++] = c;
		t->buf[t->len] = '\0';
	}
}

u8 TI_u8Key(TextInput_t *t, u8 key)
{
	u32 now = SYSTICK_u32Millis();

	if (key == 11u) /* '#' = delete */
	{
		t->pendKey = -1;
		if (t->len)
		{
			t->buf[--t->len] = '\0';
			return TRUE;
		}
		return FALSE;
	}

	if ((t->mode == TI_MODE_DIGITS) || (t->mode == TI_MODE_PHONE))
	{
		char c = (char)pgm_read_byte(&TI_acDigits[key]);
		if (key == 9u)
		{
			if (t->mode == TI_MODE_DIGITS)
			{
				t->mode = TI_MODE_CAPS1;
				t->pendKey = -1;
				return TRUE;
			}
			c = '+';
		}
		TI_voidPut(t, c);
		return TRUE;
	}

	if (key == 9u) /* '*' = change mode */
	{
		t->pendKey = -1;
		t->mode = pgm_read_byte(&TI_au8NextMode[t->mode]);
		return TRUE;
	}

	{
		const char *set = TI_pcKeyLetters(key);
		u8 n = (u8)strlen_P(set);
		char c;
		if ((t->pendKey == (s8)key) && ((now - t->lastTap) < TI_TIMEOUT_MS) && t->len)
		{
			t->pendIdx = (u8)((t->pendIdx + 1u) % n); /* cycle the last char */
			t->len--;
		}
		else
		{
			if (t->len >= t->max)
			{
				return FALSE;
			}
			t->pendKey = (s8)key;
			t->pendIdx = 0;
		}
		c = (char)pgm_read_byte(&set[t->pendIdx]);
		if ((c >= 'a') && (c <= 'z') && TI_u8WantCapital(t))
		{
			c = (char)(c - 32);
		}
		TI_voidPut(t, c);
		t->lastTap = now;
		return TRUE;
	}
}

u8 TI_u8Tick(TextInput_t *t)
{
	if ((t->pendKey >= 0) && ((SYSTICK_u32Millis() - t->lastTap) >= TI_TIMEOUT_MS))
	{
		t->pendKey = -1;
		return TRUE;
	}
	return FALSE;
}
