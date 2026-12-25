/******************************************************************************
 * Driver test 6 - MCU <-> SIM800L serial link      build: make test_uart
 * Checks the UART wiring between the ATmega32A and the modem, with no modem
 * driver in the way. After 5 s it sends "AT\r" at 19200, 9600, 38400, 57600
 * and 115200 baud (U2X on), listens 700 ms after each, and shows:
 *   - the idle level of PD0 (RXD) and PD1 (TXD): both should read HIGH
 *   - every byte received, as text and as hex
 *   - a verdict per rate:
 *       OK         the modem answered "OK"
 *       ECHO ONLY  only "AT" came back (TX reaches RX directly: loopback
 *                  wire fitted, or a short between the two lines)
 *       NOTHING    no byte at all (open line, modem off, wrong level)
 *       GARBAGE    bytes that are neither (wrong baud rate or noise)
 * Used to find the open via on the GSM_RXD line of the rev B board.
 *****************************************************************************/
#include "../utilities/PGM.h"
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../utilities/MCU.h"
#include "../MCAL/DIO/DIO.h"
#include "../MCAL/UART/UART_interface.h"
#include "../MCAL/UART/UART_private.h"
#include "../HAL/SYSTICK/SYSTICK_interface.h"
#include "../HAL/TFT/TFT_interface.h"
#include "../HAL/TFT/GFX_interface.h"

#define WHITE  0xFFFF
#define BLACK  0x0000
#define GREEN  0x07E0
#define RED    0xF800
#define YELLOW 0xFFE0
#define CYAN   0x07FF

#define RX_MAX 24u

static const u32 TEST_au32Baud[] = {19200UL, 9600UL, 38400UL, 57600UL, 115200UL};

/* UBRR for double-speed mode (U2X = 1): F_CPU / (8 * baud) - 1, rounded */
static void TEST_voidSetBaud(u32 Copy_u32Baud)
{
	u16 local_u16Ubrr = (u16)(((F_CPU + (4UL * Copy_u32Baud)) / (8UL * Copy_u32Baud)) - 1UL);

	UCSRA |= (1u << UCSRA_U2X);
	UBRRH = (u8)(local_u16Ubrr >> 8) & 0x0Fu; /* URSEL = 0: writes UBRRH */
	UBRRL = (u8)local_u16Ubrr;
	UART_voidFlushRx();
}

static void TEST_voidHex(char *Copy_pcOut, u8 Copy_u8Val)
{
	static const char local_acDigits[] = "0123456789ABCDEF";
	Copy_pcOut[0] = local_acDigits[Copy_u8Val >> 4];
	Copy_pcOut[1] = local_acDigits[Copy_u8Val & 0x0Fu];
	Copy_pcOut[2] = ' ';
	Copy_pcOut[3] = '\0';
}

int main(void)
{
	u8 local_au8Rx[RX_MAX + 1u];
	u8 local_u8Count;
	u8 local_u8Byte;
	u8 local_u8Pin;
	s16 local_s16Y = 34;
	char local_acText[8];

	DIO_voidDisableJTAG();
	SYSTICK_voidInit();
	UART_voidInit();
	(void)UART_u8EnableRxBuffer();
	sei();
	TFT_voidInit();
	GFX_voidFillScreen(BLACK);
	GFX_voidDrawString_P(6, 6, PSTR("UART link test"), CYAN, BLACK, 2);

	/* idle levels: a UART line idles HIGH */
	(void)DIO_u8GetPinValue(PORTD_ID, PIN0_ID, &local_u8Pin);
	GFX_voidDrawString_P(6, local_s16Y, PSTR("PD0 RXD idle:"), WHITE, BLACK, 1);
	GFX_voidDrawString_P(100, local_s16Y, local_u8Pin ? PSTR("HIGH") : PSTR("LOW"), local_u8Pin ? GREEN : RED, BLACK,
	                     1);
	local_s16Y += 12;
	(void)DIO_u8GetPinValue(PORTD_ID, PIN1_ID, &local_u8Pin);
	GFX_voidDrawString_P(6, local_s16Y, PSTR("PD1 TXD idle:"), WHITE, BLACK, 1);
	GFX_voidDrawString_P(100, local_s16Y, local_u8Pin ? PSTR("HIGH") : PSTR("LOW"), local_u8Pin ? GREEN : RED, BLACK,
	                     1);
	local_s16Y += 16;

	GFX_voidDrawString_P(6, local_s16Y, PSTR("Starting in 5 s..."), YELLOW, BLACK, 1);
	SYSTICK_voidDelayMs(5000);
	GFX_voidFillRect(0, local_s16Y, 240, 12, BLACK);

	for (u8 i = 0; i < (u8)(sizeof TEST_au32Baud / sizeof TEST_au32Baud[0]); i++)
	{
		u32 local_u32Start;
		u8 local_u8HasOk = FALSE;
		u8 local_u8HasAt = FALSE;

		TEST_voidSetBaud(TEST_au32Baud[i]);
		SYSTICK_voidDelayMs(20);
		(void)UART_u8SendStringFlashSynch(PSTR("AT\r"));

		local_u8Count = 0;
		local_u32Start = SYSTICK_u32Millis();
		while (!SYSTICK_u8Elapsed(local_u32Start, 700UL))
		{
			if ((UART_u8ReadBufferedByte(&local_u8Byte) == E_OK) && (local_u8Count < RX_MAX))
			{
				local_au8Rx[local_u8Count++] = local_u8Byte;
			}
		}
		local_au8Rx[local_u8Count] = 0u;
		if (strstr((const char *)local_au8Rx, "OK") != NULL_PTR)
		{
			local_u8HasOk = TRUE;
		}
		if (strstr((const char *)local_au8Rx, "AT") != NULL_PTR)
		{
			local_u8HasAt = TRUE;
		}

		/* rate and verdict */
		{
			char local_acBaud[8];
			u32 local_u32B = TEST_au32Baud[i];
			u8 n = 0;
			char t[8];
			do
			{
				t[n++] = (char)('0' + (local_u32B % 10UL));
				local_u32B /= 10UL;
			} while (local_u32B != 0UL);
			for (u8 k = 0; k < n; k++)
			{
				local_acBaud[k] = t[n - 1u - k];
			}
			local_acBaud[n] = '\0';
			GFX_voidDrawString(6, local_s16Y, local_acBaud, WHITE, BLACK, 1);
		}
		if (local_u8HasOk)
		{
			GFX_voidDrawString_P(60, local_s16Y, PSTR("OK - modem answers"), GREEN, BLACK, 1);
		}
		else if (local_u8HasAt)
		{
			GFX_voidDrawString_P(60, local_s16Y, PSTR("ECHO ONLY"), YELLOW, BLACK, 1);
		}
		else if (local_u8Count == 0u)
		{
			GFX_voidDrawString_P(60, local_s16Y, PSTR("NOTHING"), RED, BLACK, 1);
		}
		else
		{
			GFX_voidDrawString_P(60, local_s16Y, PSTR("GARBAGE"), RED, BLACK, 1);
		}
		local_s16Y += 12;

		/* received bytes as text (non-printable shown as '.') and as hex */
		if (local_u8Count != 0u)
		{
			char local_acPrint[RX_MAX + 1u];
			s16 local_s16X = 12;
			for (u8 k = 0; k < local_u8Count; k++)
			{
				u8 c = local_au8Rx[k];
				local_acPrint[k] = ((c >= 0x20u) && (c < 0x7Fu)) ? (char)c : '.';
			}
			local_acPrint[local_u8Count] = '\0';
			GFX_voidDrawString(12, local_s16Y, local_acPrint, CYAN, BLACK, 1);
			local_s16Y += 12;
			for (u8 k = 0; (k < local_u8Count) && (k < 12u); k++)
			{
				TEST_voidHex(local_acText, local_au8Rx[k]);
				GFX_voidDrawString(local_s16X, local_s16Y, local_acText, WHITE, BLACK, 1);
				local_s16X += 18;
			}
			local_s16Y += 14;
		}
		if (local_u8HasOk)
		{
			break; /* found the modem's rate */
		}
	}

	GFX_voidDrawString_P(6, 300, PSTR("Done. Reset to run again."), YELLOW, BLACK, 1);
	for (;;)
	{
	}
}
