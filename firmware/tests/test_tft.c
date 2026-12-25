/******************************************************************************
 * Driver test 1 - TFT (ILI9341 8-bit bus)   build: make test_tft
 * Expect: controller ID 9341, colour bars, text in 4 sizes.
 * If the screen stays white: check LCD_RST/CS/RS/WR/RD wiring and DIP switches.
 * If the ID reads 0000/FFFF: the data bus (PC0..PC7) is not connected or JTAG
 * is still enabled.
 *****************************************************************************/
#include "../utilities/PGM.h"
#include "../utilities/STD_TYPES.h"
#include "../MCAL/DIO/DIO.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../utilities/MCU.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/GFX_interface.h"

int main(void)
{
	static const u16 bars[8] PROGMEM = {0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F, 0xFFFF, 0x8410};
	char hex[5];
	u16 id;
	DIO_voidDisableJTAG();
	SYSTICK_voidInit();
	sei();
	TFT_voidInit();
	id = TFT_u16ReadID();
	GFX_voidFillScreen(0x0000);
	for (u8 i = 0; i < 8u; i++)
	{
		GFX_voidFillRect((s16)(i * 30), 0, 30, 80, pgm_read_word(&bars[i]));
	}
	GFX_voidDrawString_P(10, 100, PSTR("TFT driver test"), 0xFFFF, 0x0000, 2);
	for (u8 i = 0; i < 4u; i++)
	{
		hex[i] = (char)pgm_read_byte(&PSTR("0123456789ABCDEF")[(id >> (12u - 4u * i)) & 0xFu]);
	}
	hex[4] = '\0';
	GFX_voidDrawString_P(10, 130, PSTR("ID: 0x"), 0xFFFF, 0x0000, 2);
	GFX_voidDrawString(82, 130, hex, (id == 0x9341u) ? 0x07E0 : 0xF800, 0x0000, 2);
	GFX_voidDrawString_P(10, 170, PSTR("Size 1 text"), 0xFFE0, 0x0000, 1);
	GFX_voidDrawString_P(10, 185, PSTR("Size 2 text"), 0xFFE0, 0x0000, 2);
	GFX_voidDrawString_P(10, 210, PSTR("Size 3"), 0xFFE0, 0x0000, 3);
	GFX_voidDrawString_P(10, 245, PSTR("Size 4"), 0xFFE0, 0x0000, 4);
	GFX_voidFillRoundRect(150, 250, 80, 50, 10, 0x07E0);
	GFX_voidFillCircle(190, 200, 20, 0xF81F);
	for (;;)
	{
	}
}
