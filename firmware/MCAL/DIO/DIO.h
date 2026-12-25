#ifndef DIO_H_
#define DIO_H_

#include "../../utilities/STD_TYPES.h"
#include "../../utilities/Marocs.h"
#include "../../utilities/MCU.h"


/* DIO_interface.h Prototypes */

u8 DIO_u8SetPortDirection(u8 Copy_u8Port, u8 Copy_u8Direction);
u8 DIO_u8SetPinDirection(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8Direction);

u8 DIO_u8SetPortValue(u8 Copy_u8Port, u8 Copy_u8Value);
u8 DIO_u8SetPinValue(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8Value);

u8 DIO_u8GetPortValue(u8 Copy_u8Port, u8 *Ptr_u8ToVal);
u8 DIO_u8GetPinValue(u8 Copy_u8Port, u8 Copy_u8Pin, u8 *Ptr_u8ToVal);

u8 DIO_u8TogglePin(u8 Copy_u8Port, u8 Copy_u8Pin);

/* input with the internal pull-up resistor on (HIGH) or off (LOW) */
u8 DIO_u8SetPinPullUp(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8State);

/* frees PC2..PC5 from JTAG (PORTC is the TFT data bus) */
void DIO_voidDisableJTAG(void);
#define PIN_CHECK  7
/* ---------- Port ID Definitions ---------- */
#define PORTA_ID    0
#define PORTB_ID    1
#define PORTC_ID    2
#define PORTD_ID    3

/* ---------- Pin ID Definitions ---------- */
#define PIN0_ID     0
#define PIN1_ID     1
#define PIN2_ID     2
#define PIN3_ID     3
#define PIN4_ID     4
#define PIN5_ID     5
#define PIN6_ID     6
#define PIN7_ID     7

/* ---------- Whole port directions ---------- */
#define PORT_OUTPUT 0xFF
#define PORT_INPUT  0x00

/* MCUCSR bit 7: JTAG disable */
#define MCUCSR_JTD  7

/* ======================================================================
 * Fast inline access, no argument checking.
 * For time-critical loops only (TFT bus): with constant port and pin the
 * switch disappears and each call compiles to one instruction.
 * ====================================================================== */
static inline __attribute__((always_inline)) volatile u8 *DIO_pu8PortRegister(u8 Copy_u8Port)
{
	volatile u8 *local_pu8Reg;

	switch(Copy_u8Port)
	{
	case PORTA_ID: local_pu8Reg=&PORTA; break;
	case PORTB_ID: local_pu8Reg=&PORTB; break;
	case PORTC_ID: local_pu8Reg=&PORTC; break;
	default:       local_pu8Reg=&PORTD; break;
	}

	return local_pu8Reg;
}

static inline __attribute__((always_inline)) volatile u8 *DIO_pu8DdrRegister(u8 Copy_u8Port)
{
	volatile u8 *local_pu8Reg;

	switch(Copy_u8Port)
	{
	case PORTA_ID: local_pu8Reg=&DDRA; break;
	case PORTB_ID: local_pu8Reg=&DDRB; break;
	case PORTC_ID: local_pu8Reg=&DDRC; break;
	default:       local_pu8Reg=&DDRD; break;
	}

	return local_pu8Reg;
}

static inline __attribute__((always_inline)) volatile u8 *DIO_pu8PinRegister(u8 Copy_u8Port)
{
	volatile u8 *local_pu8Reg;

	switch(Copy_u8Port)
	{
	case PORTA_ID: local_pu8Reg=&PINA; break;
	case PORTB_ID: local_pu8Reg=&PINB; break;
	case PORTC_ID: local_pu8Reg=&PINC; break;
	default:       local_pu8Reg=&PIND; break;
	}

	return local_pu8Reg;
}

static inline __attribute__((always_inline)) void DIO_voidFastSetPin(u8 Copy_u8Port, u8 Copy_u8Pin)
{
	SET_BIT(*DIO_pu8PortRegister(Copy_u8Port), Copy_u8Pin);
}

static inline __attribute__((always_inline)) void DIO_voidFastClrPin(u8 Copy_u8Port, u8 Copy_u8Pin)
{
	CLR_BIT(*DIO_pu8PortRegister(Copy_u8Port), Copy_u8Pin);
}

static inline __attribute__((always_inline)) u8 DIO_u8FastGetPin(u8 Copy_u8Port, u8 Copy_u8Pin)
{
	return GET_BIT(*DIO_pu8PinRegister(Copy_u8Port), Copy_u8Pin);
}

static inline __attribute__((always_inline)) void DIO_voidFastWritePort(u8 Copy_u8Port, u8 Copy_u8Value)
{
	*DIO_pu8PortRegister(Copy_u8Port)=Copy_u8Value;
}

static inline __attribute__((always_inline)) u8 DIO_u8FastReadPort(u8 Copy_u8Port)
{
	return *DIO_pu8PinRegister(Copy_u8Port);
}

static inline __attribute__((always_inline)) void DIO_voidFastPortDir(u8 Copy_u8Port, u8 Copy_u8Direction)
{
	*DIO_pu8DdrRegister(Copy_u8Port)=Copy_u8Direction;
}

static inline __attribute__((always_inline)) void DIO_voidFastPinDir(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8Direction)
{
	if(Copy_u8Direction==OUTPUT)
	{
		SET_BIT(*DIO_pu8DdrRegister(Copy_u8Port), Copy_u8Pin);
	}
	else
	{
		CLR_BIT(*DIO_pu8DdrRegister(Copy_u8Port), Copy_u8Pin);
	}
}

#endif /* DIO_H_ */
