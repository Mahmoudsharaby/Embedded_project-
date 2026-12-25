#include "../../utilities/PGM.h"
#include "../../utilities/STD_TYPES.h"
#include "../../utilities/Marocs.h"
#include "../../utilities/MCU.h"

#include "UART_interface.h"
#include "UART_private.h"
#include "UART_config.h"

/* Static Global Variables for Async */
static const u8 *UART_pu8SendString = NULL_PTR;
static void (*UART_pfSendNotification)(void) = NULL_PTR;
static void (*UART_pfReceiveNotification)(u8) = NULL_PTR;
static u8 UART_u8SendIndex = 0;

/* Static Global Variables for the buffered receive */
#define UART_RX_MASK    (UART_RX_BUFFER_SIZE - 1)
static volatile u8 UART_au8RxBuffer[UART_RX_BUFFER_SIZE];
static volatile u8 UART_u8RxHead = 0;
static volatile u8 UART_u8RxTail = 0;
static volatile u8 UART_u8RxOverflow = 0;

/* UART Init Function */
void UART_voidInit(void)
{
	/* Normal speed: a bootloader can leave U2X set, which doubles the baud */
	UCSRA = 0;

	/* Set baud rate */
	UBRRH = (u8)(UART_UBRR_VALUE >> 8);
	UBRRL = (u8)(UART_UBRR_VALUE);

	/* Enable Receiver and Transmitter */
	SET_BIT(UCSRB, UCSRB_RXEN);
	SET_BIT(UCSRB, UCSRB_TXEN);

	/* Set frame format: 8 data bits, 1 stop bit, no parity */
	/* URSEL must be 1 to write to UCSRC (shared address with UBRRH) */
	UCSRC = (1 << UCSRC_URSEL) | (1 << UCSRC_UCSZ1) | (1 << UCSRC_UCSZ0);
}

/* UART Send Byte Synchronous */
u8 UART_u8SendByteSynch(u8 Copy_u8Data)
{
	u8 local_status = E_NOT_OK;

	/* Wait for empty transmit buffer */
	while (GET_BIT(UCSRA, UCSRA_UDRE) == 0);

	/* Put data into buffer, sends the data */
	UDR = Copy_u8Data;

	/* Wait for transmit complete */
	while (GET_BIT(UCSRA, UCSRA_TXC) == 0);

	/* Clear TXC flag by writing 1 */
	SET_BIT(UCSRA, UCSRA_TXC);

	local_status = E_OK;

	return local_status;
}

/* UART Receive Byte Synchronous */
u8 UART_u8ReceiveByteSynch(u8 *Copy_pu8Data)
{
	u8 local_status = E_NOT_OK;

	if (Copy_pu8Data != NULL_PTR)
	{
		/* Wait for data to be received */
		while (GET_BIT(UCSRA, UCSRA_RXC) == 0);

		/* Get received data from buffer */
		*Copy_pu8Data = UDR;

		local_status = E_OK;
	}

	return local_status;
}

/* UART Send String Synchronous */
u8 UART_u8SendStringSynch(const u8 *Copy_pu8String)
{
	u8 local_status = E_NOT_OK;
	u8 local_u8Index = 0;

	if (Copy_pu8String != NULL_PTR)
	{
		while (Copy_pu8String[local_u8Index] != UART_NULL_CHAR)
		{
			UART_u8SendByteSynch(Copy_pu8String[local_u8Index]);
			local_u8Index++;
		}

		local_status = E_OK;
	}

	return local_status;
}

/* UART Receive String Synchronous */
u8 UART_u8ReceiveStringSynch(u8 *Copy_pu8String, u8 Copy_u8Delimiter)
{
	u8 local_status = E_NOT_OK;
	u8 local_u8Index = 0;
	u8 local_u8ReceivedByte = 0;

	if (Copy_pu8String != NULL_PTR)
	{
		UART_u8ReceiveByteSynch(&local_u8ReceivedByte);

		/* stop at the limit so a long line cannot overflow the caller's buffer */
		while ((local_u8ReceivedByte != Copy_u8Delimiter) && (local_u8Index < UART_STRING_MAX_LEN))
		{
			Copy_pu8String[local_u8Index] = local_u8ReceivedByte;
			local_u8Index++;
			UART_u8ReceiveByteSynch(&local_u8ReceivedByte);
		}

		/* Null terminate the string */
		Copy_pu8String[local_u8Index] = UART_NULL_CHAR;

		local_status = E_OK;
	}

	return local_status;
}

/* UART Send String Asynchronous */
u8 UART_u8SendStringAsynch(const u8 *Copy_pu8String, void (*Copy_pfNotification)(void))
{
	u8 local_status = E_NOT_OK;

	/* an empty string would send '\0' and then read past its end */
	if (Copy_pu8String != NULL_PTR && Copy_pfNotification != NULL_PTR && Copy_pu8String[0] != UART_NULL_CHAR)
	{
		/* Store string pointer and callback */
		UART_pu8SendString = Copy_pu8String;
		UART_pfSendNotification = Copy_pfNotification;
		UART_u8SendIndex = 0;

		/* Send first byte */
		UDR = UART_pu8SendString[UART_u8SendIndex];

		/* Enable TX Complete interrupt */
		SET_BIT(UCSRB, UCSRB_TXCIE);

		local_status = E_OK;
	}

	return local_status;
}

/* UART Receive Byte Asynchronous */
u8 UART_u8ReceiveByteAsynch(void (*Copy_pfNotification)(u8))
{
	u8 local_status = E_NOT_OK;

	if (Copy_pfNotification != NULL_PTR)
	{
		/* Store callback */
		UART_pfReceiveNotification = Copy_pfNotification;

		/* Enable RX Complete interrupt */
		SET_BIT(UCSRB, UCSRB_RXCIE);

		local_status = E_OK;
	}

	return local_status;
}

/* UART Send Flash String Synchronous */
u8 UART_u8SendStringFlashSynch(const char *Copy_pcFlashString)
{
	u8 local_status = E_NOT_OK;
	u8 local_u8Char = 0;

	if (Copy_pcFlashString != NULL_PTR)
	{
		local_u8Char = pgm_read_byte(Copy_pcFlashString);
		while (local_u8Char != UART_NULL_CHAR)
		{
			UART_u8SendByteSynch(local_u8Char);
			Copy_pcFlashString++;
			local_u8Char = pgm_read_byte(Copy_pcFlashString);
		}

		local_status = E_OK;
	}

	return local_status;
}

/* UART Enable Buffered Receive */
u8 UART_u8EnableRxBuffer(void)
{
	/* the ring buffer is used when no receive notification is set */
	UART_pfReceiveNotification = NULL_PTR;
	UART_voidFlushRx();
	UART_u8RxOverflow = 0;

	/* Enable RX Complete interrupt */
	SET_BIT(UCSRB, UCSRB_RXCIE);

	return E_OK;
}

/* UART Read One Byte From The Ring Buffer */
u8 UART_u8ReadBufferedByte(u8 *Copy_pu8Data)
{
	u8 local_status = E_NOT_OK;

	if ((Copy_pu8Data != NULL_PTR) && (UART_u8RxHead != UART_u8RxTail))
	{
		*Copy_pu8Data = UART_au8RxBuffer[UART_u8RxTail];
		UART_u8RxTail = (u8)((UART_u8RxTail + 1) & UART_RX_MASK);
		local_status = E_OK;
	}

	return local_status;
}

/* UART Number Of Bytes Waiting */
u8 UART_u8RxAvailable(void)
{
	return (u8)((UART_u8RxHead - UART_u8RxTail) & UART_RX_MASK);
}

/* UART Drop Everything Waiting */
void UART_voidFlushRx(void)
{
	UART_u8RxTail = UART_u8RxHead;
}

/* UART Overflow Flag (read and clear) */
u8 UART_u8RxOverflowFlag(void)
{
	u8 local_u8Flag = UART_u8RxOverflow;

	UART_u8RxOverflow = 0;

	return local_u8Flag;
}

/* UART TX Complete ISR */
void __vector_15(void) __attribute__((signal, used, externally_visible));
void __vector_15(void)
{
	UART_u8SendIndex++;

	if ((UART_pu8SendString != NULL_PTR) && (UART_pu8SendString[UART_u8SendIndex] != UART_NULL_CHAR))
	{
		/* Send next byte */
		UDR = UART_pu8SendString[UART_u8SendIndex];
	}
	else
	{
		/* String complete, disable TX interrupt and call notification */
		CLR_BIT(UCSRB, UCSRB_TXCIE);

		if (UART_pfSendNotification != NULL_PTR)
		{
			UART_pfSendNotification();
		}
	}
}

/* UART RX Complete ISR */
void __vector_13(void) __attribute__((signal, used, externally_visible));
void __vector_13(void)
{
	u8 local_u8ReceivedData = UDR;
	u8 local_u8Next = 0;

	if (UART_pfReceiveNotification != NULL_PTR)
	{
		UART_pfReceiveNotification(local_u8ReceivedData);
	}
	else
	{
		/* buffered receive: store the byte, or drop it if the buffer is full */
		local_u8Next = (u8)((UART_u8RxHead + 1) & UART_RX_MASK);
		if (local_u8Next != UART_u8RxTail)
		{
			UART_au8RxBuffer[UART_u8RxHead] = local_u8ReceivedData;
			UART_u8RxHead = local_u8Next;
		}
		else
		{
			UART_u8RxOverflow = 1;
		}
	}
}
