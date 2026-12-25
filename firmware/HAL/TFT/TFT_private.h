/******************************************************************************
 * File        : TFT_private.h
 * Layer       : HAL
 * Description : ILI9341 command set and bus macros (private to TFT driver).
 *****************************************************************************/
#ifndef TFT_PRIVATE_H_
#define TFT_PRIVATE_H_

#define ILI_SWRESET   0x01u
#define ILI_RDDID     0xD3u
#define ILI_SLPIN     0x10u
#define ILI_SLPOUT    0x11u
#define ILI_GAMSET    0x26u
#define ILI_DISPOFF   0x28u
#define ILI_DISPON    0x29u
#define ILI_CASET     0x2Au
#define ILI_PASET     0x2Bu
#define ILI_RAMWR     0x2Cu
#define ILI_MADCTL    0x36u
#define ILI_PIXFMT    0x3Au
#define ILI_FRMCTR1   0xB1u
#define ILI_DFUNCTR   0xB6u
#define ILI_PWCTR1    0xC0u
#define ILI_PWCTR2    0xC1u
#define ILI_VMCTR1    0xC5u
#define ILI_VMCTR2    0xC7u
#define ILI_GMCTRP1   0xE0u
#define ILI_GMCTRN1   0xE1u
#define ILI_3GAMMA_EN 0xF2u

/* Bus helpers (compile to single sbi/cbi/out instructions) */
#define CS_LOW()   DIO_voidFastClrPin(TFT_CTRL_PORT, TFT_CS_PIN)
#define CS_HIGH()  DIO_voidFastSetPin(TFT_CTRL_PORT, TFT_CS_PIN)
#define RS_CMD()   DIO_voidFastClrPin(TFT_CTRL_PORT, TFT_RS_PIN)
#define RS_DATA()  DIO_voidFastSetPin(TFT_CTRL_PORT, TFT_RS_PIN)
#define WR_LOW()   DIO_voidFastClrPin(TFT_CTRL_PORT, TFT_WR_PIN)
#define WR_HIGH()  DIO_voidFastSetPin(TFT_CTRL_PORT, TFT_WR_PIN)
#define RD_LOW()   DIO_voidFastClrPin(TFT_CTRL_PORT, TFT_RD_PIN)
#define RD_HIGH()  DIO_voidFastSetPin(TFT_CTRL_PORT, TFT_RD_PIN)
#define RST_LOW()  DIO_voidFastClrPin(TFT_CTRL_PORT, TFT_RST_PIN)
#define RST_HIGH() DIO_voidFastSetPin(TFT_CTRL_PORT, TFT_RST_PIN)

/* Write one byte: put it on the bus, pulse WR (data latched on rising edge) */
#define WRITE8(B)                                                                                                      \
	do                                                                                                                 \
	{                                                                                                                  \
		DIO_voidFastWritePort(TFT_DATA_PORT, (B));                                                                     \
		WR_LOW();                                                                                                      \
		WR_HIGH();                                                                                                     \
	} while (0)

#endif /* TFT_PRIVATE_H_ */
