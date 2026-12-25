#ifndef MCAL_UART_UART_CONFIG_H_
#define MCAL_UART_UART_CONFIG_H_

/* System Clock Frequency */
#define UART_F_CPU          16000000UL

/* Baud Rate (SIM800L auto-bauds; 19200 gives 0.2 % error at 16 MHz) */
#define UART_BAUD_RATE      19200UL

/* UBRR Calculation */
#define UART_UBRR_VALUE     ((UART_F_CPU / (16UL * UART_BAUD_RATE)) - 1)

/* RX ring buffer size for the buffered receive, power of two (<= 256) */
#define UART_RX_BUFFER_SIZE 128

/* longest string UART_u8ReceiveStringSynch writes (buffer must be +1 for '\0') */
#define UART_STRING_MAX_LEN 64

#endif /* MCAL_UART_UART_CONFIG_H_ */
