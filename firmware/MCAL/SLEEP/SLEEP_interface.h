#ifndef MCAL_SLEEP_SLEEP_INTERFACE_H_
#define MCAL_SLEEP_SLEEP_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

/* Sleep Mode Enum (value = SM2..SM0)
 * IDLE       : CPU stops, timers / UART / ADC keep running. Any interrupt
 *              (1 ms tick, UART byte, INTx) wakes it. Used every main loop.
 * POWER_DOWN : everything stops (about 1 uA + BOD). Only INT0/INT1 low level,
 *              INT2 edge, reset or the watchdog wake it. Timers are frozen. */
typedef enum
{
	SLEEP_IDLE = 0,
	SLEEP_POWER_DOWN = 2
} SLEEP_Mode_t;

/* Enter the mode and return after the interrupt that woke the CPU.
   Global interrupts must be enabled, or the CPU never wakes. */
u8 SLEEP_u8Enter(SLEEP_Mode_t Copy_enMode);

#endif /* MCAL_SLEEP_SLEEP_INTERFACE_H_ */
