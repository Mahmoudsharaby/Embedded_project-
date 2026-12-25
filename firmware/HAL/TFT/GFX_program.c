/******************************************************************************
 * File        : GFX_program.c
 * Layer       : HAL
 * Description : Graphics primitives and text rendering.
 *****************************************************************************/
#include <string.h>
#include "../../utilities/PGM.h"
#include "../../utilities/STD_TYPES.h"
#include "TFT_interface.h"
#include "GFX_interface.h"
#include "FONT5x7.h"
#include "FONT_AR.h"

static u8 GFX_u8Isqrt(u16 v)
{
	u8 r = 0;
	while ((u16)(r + 1u) * (u16)(r + 1u) <= v)
	{
		r++;
	}
	return r;
}

void GFX_voidFillRect(s16 x, s16 y, s16 w, s16 h, u16 c)
{
	/* clip to the screen */
	if (x < 0)
	{
		w += x;
		x = 0;
	}
	if (y < 0)
	{
		h += y;
		y = 0;
	}
	if ((x + w) > (s16)TFT_W)
	{
		w = (s16)TFT_W - x;
	}
	if ((y + h) > (s16)TFT_H)
	{
		h = (s16)TFT_H - y;
	}
	if ((w <= 0) || (h <= 0))
	{
		return;
	}
	TFT_voidSetWindow((u16)x, (u16)y, (u16)(x + w - 1), (u16)(y + h - 1));
	TFT_voidPushColor(c, (u32)w * (u32)h);
	TFT_voidEndWrite();
}

void GFX_voidFillScreen(u16 c)
{
	GFX_voidFillRect(0, 0, TFT_W, TFT_H, c);
}
void GFX_voidDrawPixel(s16 x, s16 y, u16 c)
{
	GFX_voidFillRect(x, y, 1, 1, c);
}
void GFX_voidDrawHLine(s16 x, s16 y, s16 w, u16 c)
{
	GFX_voidFillRect(x, y, w, 1, c);
}
void GFX_voidDrawVLine(s16 x, s16 y, s16 h, u16 c)
{
	GFX_voidFillRect(x, y, 1, h, c);
}

void GFX_voidDrawRect(s16 x, s16 y, s16 w, s16 h, u16 c)
{
	GFX_voidDrawHLine(x, y, w, c);
	GFX_voidDrawHLine(x, y + h - 1, w, c);
	GFX_voidDrawVLine(x, y, h, c);
	GFX_voidDrawVLine(x + w - 1, y, h, c);
}

void GFX_voidDrawLine(s16 x0, s16 y0, s16 x1, s16 y1, u16 c)
{
	s16 dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
	s16 dy = (y1 > y0) ? (y0 - y1) : (y1 - y0);
	s16 sx = (x0 < x1) ? 1 : -1;
	s16 sy = (y0 < y1) ? 1 : -1;
	s16 err = dx + dy, e2;
	for (;;)
	{
		GFX_voidDrawPixel(x0, y0, c);
		if ((x0 == x1) && (y0 == y1))
		{
			break;
		}
		e2 = (s16)(2 * err);
		if (e2 >= dy)
		{
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx)
		{
			err += dx;
			y0 += sy;
		}
	}
}

void GFX_voidFillCircle(s16 cx, s16 cy, s16 r, u16 c)
{
	for (s16 dy = -r; dy <= r; dy++)
	{
		s16 dx = GFX_u8Isqrt((u16)(r * r - dy * dy));
		GFX_voidDrawHLine(cx - dx, cy + dy, (s16)(2 * dx + 1), c);
	}
}

void GFX_voidFillRoundRect(s16 x, s16 y, s16 w, s16 h, s16 r, u16 c)
{
	if (r > (h / 2))
	{
		r = h / 2;
	}
	if (r > (w / 2))
	{
		r = w / 2;
	}
	for (s16 i = 0; i < r; i++)
	{
		s16 d = (s16)(r - i);
		s16 inset = (s16)(r - GFX_u8Isqrt((u16)(r * r - d * d)));
		GFX_voidDrawHLine(x + inset, y + i, w - 2 * inset, c);
		GFX_voidDrawHLine(x + inset, y + h - 1 - i, w - 2 * inset, c);
	}
	GFX_voidFillRect(x, y + r, w, h - 2 * r, c);
}

u8 GFX_u8IsArabic(char ch)
{
	return (((u8)ch >= FONT_AR_FIRST) && ((u8)ch <= FONT_AR_LAST)) ? TRUE : FALSE;
}

/* TRUE if this Arabic letter connects to the letter written after it */
u8 GFX_u8ArJoinsNext(char ch)
{
	u8 i;
	if (!GFX_u8IsArabic(ch))
	{
		return FALSE;
	}
	i = (u8)((u8)ch - FONT_AR_FIRST);
	return (pgm_read_byte(&GFX_au8ArDual[i >> 3]) >> (i & 7u)) & 1u;
}

/* join = draw a baseline stroke in the spacing column on the RIGHT of the
   glyph, i.e. towards the previous letter of right-to-left Arabic text */
void GFX_voidDrawCharJ(s16 x, s16 y, char ch, u8 join, u16 fg, u16 bg, u8 size)
{
	u8 col[6];
	u8 uc = (u8)ch;
	if (GFX_u8IsArabic(ch))
	{
		for (u8 i = 0; i < 5; i++)
		{
			col[i] = pgm_read_byte(&GFX_au8FontAr[uc - FONT_AR_FIRST][i]);
		}
	}
	else
	{
		if ((uc < FONT_FIRST_CHAR) || (uc > FONT_LAST_CHAR))
		{
			uc = '?';
		}
		for (u8 i = 0; i < 5; i++)
		{
			col[i] = pgm_read_byte(&GFX_au8Font5x7[uc - FONT_FIRST_CHAR][i]);
		}
	}
	col[5] = join ? FONT_AR_BASE_BIT : 0u;
	if (join && GFX_u8IsArabic(ch))
	{
		col[4] |= FONT_AR_BASE_BIT;
	} /* close the gap to the stroke */

	if ((x < 0) || (y < 0) || ((x + 6 * size) > (s16)TFT_W) || ((y + 8 * size) > (s16)TFT_H))
	{
		return;
	}

	/* One window for the whole character cell, streamed row by row */
	TFT_voidSetWindow((u16)x, (u16)y, (u16)(x + 6 * size - 1), (u16)(y + 8 * size - 1));
	for (u8 row = 0; row < 8; row++)
	{
		for (u8 sy = 0; sy < size; sy++)
		{
			for (u8 c = 0; c < 6; c++)
			{
				u16 color = ((col[c] >> row) & 1u) ? fg : bg;
				for (u8 sx = 0; sx < size; sx++)
				{
					TFT_voidPushPixel(color);
				}
			}
		}
	}
	TFT_voidEndWrite();
}

void GFX_voidDrawChar(s16 x, s16 y, char ch, u16 fg, u16 bg, u8 size)
{
	GFX_voidDrawCharJ(x, y, ch, FALSE, fg, bg, size);
}

/* One line that may contain Arabic: drawn right-to-left inside [x, x+w),
   runs of Latin letters / digits keep their left-to-right order.
   Plain ASCII lines are drawn left-to-right as usual. */
void GFX_voidDrawLineBidi(s16 x, s16 w, s16 y, const char *s, u8 n, u16 fg, u16 bg, u8 size)
{
	u8 len = 0, ar = FALSE;
	s16 cw = (s16)(6 * size), r;
	while ((len < n) && s[len])
	{
		if (GFX_u8IsArabic(s[len]))
		{
			ar = TRUE;
		}
		len++;
	}
	if (!ar)
	{
		GFX_voidDrawStringN(x, y, s, len, fg, bg, size);
		return;
	}

	if ((s16)len * cw > w)
	{
		len = (u8)(w / cw);
	}
	r = (s16)(x + w); /* right edge, moving left */
	for (u8 i = 0; i < len;)
	{
		char c = s[i];
		if (GFX_u8IsArabic(c) || (c == ' ') || ((u8)c < '0'))
		{
			/* Arabic letter, space or punctuation: next cell to the left */
			u8 join = (GFX_u8IsArabic(c) && ((u8)c != FONT_AR_HAMZA) && (i > 0u) && GFX_u8ArJoinsNext(s[i - 1u]));
			r -= cw;
			GFX_voidDrawCharJ(r, y, c, join, fg, bg, size);
			i++;
		}
		else
		{
			/* Latin / digit run: reserve its width, draw it left-to-right */
			u8 j = i;
			while ((j < len) && !GFX_u8IsArabic(s[j]) && (s[j] != ' '))
			{
				j++;
			}
			r -= (s16)(j - i) * cw;
			GFX_voidDrawStringN(r, y, s + i, (u8)(j - i), fg, bg, size);
			i = j;
		}
	}
	if (r > x)
	{
		GFX_voidFillRect(x, y, (s16)(r - x), (s16)(8 * size), bg);
	} /* clear the unused left part */
}

void GFX_voidDrawStringN(s16 x, s16 y, const char *s, u8 n, u16 fg, u16 bg, u8 size)
{
	while (n-- && *s)
	{
		GFX_voidDrawChar(x, y, *s++, fg, bg, size);
		x += (s16)(6 * size);
	}
}

void GFX_voidDrawString(s16 x, s16 y, const char *s, u16 fg, u16 bg, u8 size)
{
	GFX_voidDrawStringN(x, y, s, 255u, fg, bg, size);
}

void GFX_voidDrawString_P(s16 x, s16 y, const char *s, u16 fg, u16 bg, u8 size)
{
	char c;
	while ((c = (char)pgm_read_byte(s++)) != 0)
	{
		GFX_voidDrawChar(x, y, c, fg, bg, size);
		x += (s16)(6 * size);
	}
}

u16 GFX_u16TextWidth(u8 len, u8 size)
{
	return (len == 0u) ? 0u : (u16)(len * 6u * size - size);
}

void GFX_voidDrawStringCentered(s16 x, s16 w, s16 y, const char *s, u16 fg, u16 bg, u8 size)
{
	u8 len = (u8)strlen(s);
	u8 maxc = (u8)(w / (6 * size));
	if (len > maxc)
	{
		len = maxc;
	}
	GFX_voidDrawStringN(x + (w - (s16)GFX_u16TextWidth(len, size)) / 2, y, s, len, fg, bg, size);
}

void GFX_voidDrawStringCentered_P(s16 x, s16 w, s16 y, const char *s, u16 fg, u16 bg, u8 size)
{
	u8 len = (u8)strlen_P(s);
	GFX_voidDrawString_P(x + (w - (s16)GFX_u16TextWidth(len, size)) / 2, y, s, fg, bg, size);
}
