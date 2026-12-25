/******************************************************************************
 * File        : TOUCH_program.c
 * Layer       : HAL
 * Description : 4-wire resistive touch measured with the ADC.
 *               X: drive X+ high / X- low, read Y+ (Y- floating)
 *               Y: drive Y+ high / Y- low, read X- (X+ floating)
 *               Z: drive X+ low  / Y- high, read X- and Y+
 *****************************************************************************/
#include "../../utilities/STD_TYPES.h"
#include "../../MCAL/DIO/DIO.h"
#include "../../MCAL/ADC/ADC_int.h"
#include "../TFT/TFT_interface.h"
#include "TOUCH_interface.h"
#include "TOUCH_config.h"

#define TOUCH_SAMPLES 4u

static TOUCH_Calib_t TOUCH_stCal;
static u8 TOUCH_u8State = 0; /* 0 = released, 1 = pressed */
static u8 TOUCH_u8Count = 0;

static void TOUCH_voidPinOut(u8 p, u8 n, u8 v)
{
	DIO_voidFastPinDir(p, n, OUTPUT);
	if (v)
	{
		DIO_voidFastSetPin(p, n);
	}
	else
	{
		DIO_voidFastClrPin(p, n);
	}
}

static void TOUCH_voidPinIn(u8 p, u8 n)
{
	DIO_voidFastPinDir(p, n, INPUT);
	DIO_voidFastClrPin(p, n); /* no pull-up */
}

/* One blocking conversion (wraps the ADC driver's pointer-style API) */
static u16 TOUCH_u16AdcRead(ADC_ChannelType Copy_enCh)
{
	ADC_ValueReadType local_u16Value = 0;
	ADC_u8ReadChannelBlocking(Copy_enCh, &local_u16Value);
	return local_u16Value;
}

/* Read the same channel several times; returns 0xFFFF if too noisy */
static u16 TOUCH_u16Sample(ADC_ChannelType Copy_u8Ch)
{
	u16 mn = 1023, mx = 0, sum = 0, v;
	(void)TOUCH_u16AdcRead(Copy_u8Ch); /* settle */
	for (u8 i = 0; i < TOUCH_SAMPLES; i++)
	{
		v = TOUCH_u16AdcRead(Copy_u8Ch);
		sum += v;
		if (v < mn)
		{
			mn = v;
		}
		if (v > mx)
		{
			mx = v;
		}
	}
	if ((mx - mn) > TOUCH_MAX_SPREAD)
	{
		return 0xFFFFu;
	}
	return (u16)(sum / TOUCH_SAMPLES);
}

void TOUCH_voidGetDefaultCalibration(TOUCH_Calib_t *Copy_pstCal)
{
	Copy_pstCal->rawX0 = TOUCH_DEF_XMIN;
	Copy_pstCal->rawX1 = TOUCH_DEF_XMAX;
	Copy_pstCal->rawY0 = TOUCH_DEF_YMIN;
	Copy_pstCal->rawY1 = TOUCH_DEF_YMAX;
	Copy_pstCal->swapXY = 0;
}

void TOUCH_voidInit(void)
{
	TOUCH_voidGetDefaultCalibration(&TOUCH_stCal);
}

void TOUCH_voidSetCalibration(const TOUCH_Calib_t *Copy_pstCal)
{
	TOUCH_stCal = *Copy_pstCal;
}

u8 TOUCH_u8ReadRaw(u16 *Copy_pu16X, u16 *Copy_pu16Y)
{
	u16 x, y, z1, z2;
	s16 z;

	/* ---- pressure ---- */
	TOUCH_voidPinOut(TOUCH_XP_PORT, TOUCH_XP_PIN, LOW);
	TOUCH_voidPinOut(TOUCH_YM_PORT, TOUCH_YM_PIN, HIGH);
	TOUCH_voidPinIn(TOUCH_XM_PORT, TOUCH_XM_PIN);
	TOUCH_voidPinIn(TOUCH_YP_PORT, TOUCH_YP_PIN);
	z1 = TOUCH_u16AdcRead(TOUCH_XM_ADC);
	z2 = TOUCH_u16AdcRead(TOUCH_YP_ADC);
	z = (s16)(1023 - ((s16)z2 - (s16)z1));

	if (z < (s16)TOUCH_Z_MIN)
	{
		TFT_voidRestoreBus();
		return FALSE;
	}

	/* ---- X ---- */
	TOUCH_voidPinIn(TOUCH_YM_PORT, TOUCH_YM_PIN);
	TOUCH_voidPinIn(TOUCH_YP_PORT, TOUCH_YP_PIN);
	TOUCH_voidPinOut(TOUCH_XP_PORT, TOUCH_XP_PIN, HIGH);
	TOUCH_voidPinOut(TOUCH_XM_PORT, TOUCH_XM_PIN, LOW);
	x = TOUCH_u16Sample(TOUCH_YP_ADC);

	/* ---- Y ---- */
	TOUCH_voidPinIn(TOUCH_XP_PORT, TOUCH_XP_PIN);
	TOUCH_voidPinIn(TOUCH_XM_PORT, TOUCH_XM_PIN);
	TOUCH_voidPinOut(TOUCH_YP_PORT, TOUCH_YP_PIN, HIGH);
	TOUCH_voidPinOut(TOUCH_YM_PORT, TOUCH_YM_PIN, LOW);
	y = TOUCH_u16Sample(TOUCH_XM_ADC);

	TFT_voidRestoreBus(); /* give the pins back to the LCD */

	if ((x == 0xFFFFu) || (y == 0xFFFFu))
	{
		return FALSE;
	}
	*Copy_pu16X = x;
	*Copy_pu16Y = y;
	return TRUE;
}

static s16 TOUCH_s16Map(u16 raw, u16 r0, u16 r1, s16 outMax)
{
	s32 v = ((s32)raw - (s32)r0) * outMax / ((s32)r1 - (s32)r0);
	if (v < 0)
	{
		v = 0;
	}
	if (v > outMax)
	{
		v = outMax;
	}
	return (s16)v;
}

u8 TOUCH_u8Read(TOUCH_Point_t *Copy_pstPt)
{
	u16 rx, ry, t;
	if (!TOUCH_u8ReadRaw(&rx, &ry))
	{
		return FALSE;
	}
	if (TOUCH_stCal.swapXY)
	{
		t = rx;
		rx = ry;
		ry = t;
	}
	Copy_pstPt->x = TOUCH_s16Map(rx, TOUCH_stCal.rawX0, TOUCH_stCal.rawX1, (s16)(TFT_W - 1));
	Copy_pstPt->y = TOUCH_s16Map(ry, TOUCH_stCal.rawY0, TOUCH_stCal.rawY1, (s16)(TFT_H - 1));
	return TRUE;
}

u8 TOUCH_u8GetEvent(TOUCH_Point_t *Copy_pstPt)
{
	TOUCH_Point_t pt;
	u8 pressed = TOUCH_u8Read(&pt);

	if (TOUCH_u8State == 0u)
	{
		if (pressed)
		{
			if (++TOUCH_u8Count >= TOUCH_PRESS_COUNT)
			{
				TOUCH_u8State = 1;
				TOUCH_u8Count = 0;
				*Copy_pstPt = pt;
				return TOUCH_EVT_DOWN;
			}
		}
		else
		{
			TOUCH_u8Count = 0;
		}
	}
	else
	{
		if (!pressed)
		{
			if (++TOUCH_u8Count >= TOUCH_RELEASE_COUNT)
			{
				TOUCH_u8State = 0;
				TOUCH_u8Count = 0;
				return TOUCH_EVT_UP;
			}
		}
		else
		{
			TOUCH_u8Count = 0;
		}
	}
	return TOUCH_EVT_NONE;
}

u8 TOUCH_u8IsHeld(void)
{
	return TOUCH_u8State;
}
