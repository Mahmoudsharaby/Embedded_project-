/******************************************************************************
 * File        : TFT_program.c
 * Layer       : HAL
 * Description : ILI9341 8-bit parallel driver implementation.
 *****************************************************************************/
#include "../../utilities/PGM.h"
#include "../../utilities/STD_TYPES.h"
#include "../../MCAL/DIO/DIO.h"
#include "../SYSTICK/SYSTICK_interface.h"
#include "TFT_interface.h"
#include "TFT_config.h"
#include "TFT_private.h"

/* Init table: command, number of data bytes (bit7 = delay 120 ms after), data */
static const u8 TFT_au8InitCmds[] PROGMEM = {
    ILI_DISPOFF, 0,
    ILI_PWCTR1,  1,
    0x23,        ILI_PWCTR2,
    1,           0x10,
    ILI_VMCTR1,  2,
    0x3E,        0x28,
    ILI_VMCTR2,  1,
    0x86,        ILI_MADCTL,
    1,           TFT_MADCTL_VALUE,
    ILI_PIXFMT,  1,
    0x55, /* 16 bit/pixel */
    ILI_FRMCTR1, 2,
    0x00,        0x18,
    ILI_DFUNCTR, 3,
    0x08,        0x82,
    0x27,        ILI_3GAMMA_EN,
    1,           0x00,
    ILI_GAMSET,  1,
    0x01,        ILI_GMCTRP1,
    15,          0x0F,
    0x31,        0x2B,
    0x0C,        0x0E,
    0x08,        0x4E,
    0xF1,        0x37,
    0x07,        0x10,
    0x03,        0x0E,
    0x09,        0x00,
    ILI_GMCTRN1, 15,
    0x00,        0x0E,
    0x14,        0x03,
    0x11,        0x07,
    0x31,        0xC1,
    0x48,        0x08,
    0x0F,        0x0C,
    0x31,        0x36,
    0x0F,        ILI_SLPOUT,
    0x80,        ILI_DISPON,
    0x80,        0x00 /* end */
};

static void TFT_voidWriteCmd(u8 Copy_u8Cmd)
{
	RS_CMD();
	WRITE8(Copy_u8Cmd);
	RS_DATA();
}

void TFT_voidRestoreBus(void)
{
	DIO_voidFastPortDir(TFT_DATA_PORT, PORT_OUTPUT);
	CS_HIGH();
	RS_DATA();
	WR_HIGH();
	RD_HIGH();
	RST_HIGH();
	DIO_voidFastPinDir(TFT_CTRL_PORT, TFT_CS_PIN, OUTPUT);
	DIO_voidFastPinDir(TFT_CTRL_PORT, TFT_RS_PIN, OUTPUT);
	DIO_voidFastPinDir(TFT_CTRL_PORT, TFT_WR_PIN, OUTPUT);
	DIO_voidFastPinDir(TFT_CTRL_PORT, TFT_RD_PIN, OUTPUT);
	DIO_voidFastPinDir(TFT_CTRL_PORT, TFT_RST_PIN, OUTPUT);
}

void TFT_voidInit(void)
{
	const u8 *p = TFT_au8InitCmds;
	u8 cmd, n;

	TFT_voidRestoreBus();

	/* Hardware reset */
	RST_HIGH();
	SYSTICK_voidDelayMs(5);
	RST_LOW();
	SYSTICK_voidDelayMs(20);
	RST_HIGH();
	SYSTICK_voidDelayMs(150);

	CS_LOW();
	TFT_voidWriteCmd(ILI_SWRESET);
	CS_HIGH();
	SYSTICK_voidDelayMs(150);

	CS_LOW();
	while ((cmd = pgm_read_byte(p++)) != 0)
	{
		n = pgm_read_byte(p++);
		TFT_voidWriteCmd(cmd);
		for (u8 i = 0; i < (n & 0x7Fu); i++)
		{
			WRITE8(pgm_read_byte(p++));
		}
		if (n & 0x80u)
		{
			CS_HIGH();
			SYSTICK_voidDelayMs(120);
			CS_LOW();
		}
	}
	CS_HIGH();
}

u16 TFT_u16ReadID(void)
{
	u8 b[4];
	CS_LOW();
	TFT_voidWriteCmd(ILI_RDDID);
	DIO_voidFastPortDir(TFT_DATA_PORT, PORT_INPUT);
	DIO_voidFastWritePort(TFT_DATA_PORT, 0x00); /* no pull-ups */
	for (u8 i = 0; i < 4; i++)
	{
		RD_LOW();
		__asm__ __volatile__("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
		b[i] = DIO_u8FastReadPort(TFT_DATA_PORT);
		RD_HIGH();
	}
	CS_HIGH();
	DIO_voidFastPortDir(TFT_DATA_PORT, PORT_OUTPUT);
	return (u16)(((u16)b[2] << 8) | b[3]); /* dummy, 0x00, 0x93, 0x41 */
}

void TFT_voidSetWindow(u16 x0, u16 y0, u16 x1, u16 y1)
{
	CS_LOW();
	TFT_voidWriteCmd(ILI_CASET);
	WRITE8((u8)(x0 >> 8));
	WRITE8((u8)x0);
	WRITE8((u8)(x1 >> 8));
	WRITE8((u8)x1);
	TFT_voidWriteCmd(ILI_PASET);
	WRITE8((u8)(y0 >> 8));
	WRITE8((u8)y0);
	WRITE8((u8)(y1 >> 8));
	WRITE8((u8)y1);
	TFT_voidWriteCmd(ILI_RAMWR);
	/* CS stays low: caller pushes pixels then calls TFT_voidEndWrite() */
}

void TFT_voidPushPixel(u16 Copy_u16Color)
{
	WRITE8((u8)(Copy_u16Color >> 8));
	WRITE8((u8)Copy_u16Color);
}

void TFT_voidPushColor(u16 Copy_u16Color, u32 Copy_u32Count)
{
	u8 hi = (u8)(Copy_u16Color >> 8), lo = (u8)Copy_u16Color;
	if (hi == lo)
	{
		/* Same byte twice (black, white, ...): set bus once, only strobe WR */
		DIO_voidFastWritePort(TFT_DATA_PORT, hi);
		while (Copy_u32Count--)
		{
			WR_LOW();
			WR_HIGH();
			WR_LOW();
			WR_HIGH();
		}
	}
	else
	{
		while (Copy_u32Count--)
		{
			WRITE8(hi);
			WRITE8(lo);
		}
	}
}

void TFT_voidEndWrite(void)
{
	CS_HIGH();
}

/*------------------------------ power ------------------------------------
 * Sleep In keeps the picture memory but switches the panel driver off
 * (~ uA). The backlight LEDs are wired on the shield, so they stay on unless
 * the PCB switches the LCD supply (TFT_PWR_ENABLED, see TFT_config.h).
 *-------------------------------------------------------------------------*/
void TFT_voidSleep(void)
{
	TFT_voidRestoreBus(); /* the touch driver may have borrowed the pins */
	TFT_voidWriteCmd(ILI_DISPOFF);
	TFT_voidWriteCmd(ILI_SLPIN);
	SYSTICK_voidDelayMs(5);
#if TFT_PWR_ENABLED
	/* no pin may drive the unpowered LCD: data + control low, then cut 5 V */
	DIO_voidFastWritePort(TFT_DATA_PORT, 0x00);
	for (u8 i = TFT_CS_PIN; i <= TFT_RST_PIN; i++)
	{
		DIO_voidFastClrPin(TFT_CTRL_PORT, i);
	} /* PA1..PA5 low */
	DIO_u8SetPinValue(TFT_PWR_PORT, TFT_PWR_PIN, TFT_PWR_OFF);
#endif
}

void TFT_voidWake(void)
{
#if TFT_PWR_ENABLED
	DIO_u8SetPinValue(TFT_PWR_PORT, TFT_PWR_PIN, (TFT_PWR_OFF == HIGH) ? LOW : HIGH);
	SYSTICK_voidDelayMs(20);
	TFT_voidInit(); /* the LCD lost power: full init */
#else
	TFT_voidRestoreBus();
	TFT_voidWriteCmd(ILI_SLPOUT);
	SYSTICK_voidDelayMs(120); /* ILI9341 needs 120 ms after Sleep Out */
	TFT_voidWriteCmd(ILI_DISPON);
#endif
}
