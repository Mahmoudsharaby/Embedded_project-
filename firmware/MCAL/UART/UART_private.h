#ifndef MCAL_UART_UART_PRIVATE_H_
#define MCAL_UART_UART_PRIVATE_H_

/* UCSRA Bit Positions */
#define UCSRA_MPCM     0
#define UCSRA_U2X      1
#define UCSRA_PE       2
#define UCSRA_DOR      3
#define UCSRA_FE       4
#define UCSRA_UDRE     5
#define UCSRA_TXC      6
#define UCSRA_RXC      7

/* UCSRB Bit Positions */
#define UCSRB_TXB8     0
#define UCSRB_RXB8     1
#define UCSRB_UCSZ2    2
#define UCSRB_TXEN     3
#define UCSRB_RXEN     4
#define UCSRB_UDRIE    5
#define UCSRB_TXCIE    6
#define UCSRB_RXCIE    7

/* UCSRC Bit Positions */
#define UCSRC_UCPOL    0
#define UCSRC_UCSZ0    1
#define UCSRC_UCSZ1    2
#define UCSRC_USBS     3
#define UCSRC_UPM0     4
#define UCSRC_UPM1     5
#define UCSRC_UMSEL    6
#define UCSRC_URSEL    7

/* UART ISR Vector Numbers */
#define UART_RXC_VECTOR    13
#define UART_UDRE_VECTOR   14
#define UART_TXC_VECTOR    15

/* Null Character */
#define UART_NULL_CHAR     '\0'

#endif /* MCAL_UART_UART_PRIVATE_H_ */
