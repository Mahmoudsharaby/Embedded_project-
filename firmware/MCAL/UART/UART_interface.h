#ifndef MCAL_UART_UART_INTERFACE_H_
#define MCAL_UART_UART_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

/* UART APIs */
void UART_voidInit(void);
u8   UART_u8SendByteSynch(u8 Copy_u8Data);
u8   UART_u8ReceiveByteSynch(u8 *Copy_pu8Data);
u8   UART_u8SendStringSynch(const u8 *Copy_pu8String);
u8   UART_u8ReceiveStringSynch(u8 *Copy_pu8String, u8 Copy_u8Delimiter);
u8   UART_u8SendStringAsynch(const u8 *Copy_pu8String, void (*Copy_pfNotification)(void));
u8   UART_u8ReceiveByteAsynch(void (*Copy_pfNotification)(u8));

/* string stored in flash with PSTR("...") (saves RAM) */
u8   UART_u8SendStringFlashSynch(const char *Copy_pcFlashString);

/* Buffered receive: the RX interrupt stores every byte in a ring buffer */
u8   UART_u8EnableRxBuffer(void);
u8   UART_u8ReadBufferedByte(u8 *Copy_pu8Data);   /* E_NOT_OK if empty */
u8   UART_u8RxAvailable(void);
void UART_voidFlushRx(void);
u8   UART_u8RxOverflowFlag(void);                 /* read and clear */

#endif /* MCAL_UART_UART_INTERFACE_H_ */
