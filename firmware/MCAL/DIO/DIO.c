#include "DIO.h"


/* Setting the port direction in/out put */
u8 DIO_u8SetPortDirection(u8 Copy_u8Port, u8 Copy_u8Direction)
{

	u8 local_status= E_NOT_OK;
/*======= choosing which port ===========  */
	switch(Copy_u8Port)
	{
	case PORTA_ID:
		DDRA=Copy_u8Direction;
		local_status=E_OK;
		break;
	case PORTB_ID:
		DDRB=Copy_u8Direction;
		local_status=E_OK;
		break;
	case PORTC_ID:
		DDRC=Copy_u8Direction;
		local_status=E_OK;
		break;
	case PORTD_ID:
		DDRD=Copy_u8Direction;
		local_status=E_OK;
		break;
	default :
		local_status=E_NOT_OK;
		break;

	}

	return local_status;
}


/* Setting the pin direction in/out put */
u8 DIO_u8SetPinDirection(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8Direction)
{
	u8 local_status=E_NOT_OK;
/* ==================  checking if the in given is out of range (does not exist)*/
	if(Copy_u8Pin>PIN_CHECK)
	{
		local_status=E_NOT_OK;
	}
	else
	{
		/* Output set direction */
		if(Copy_u8Direction== OUTPUT)
		{


			/* choosing the port to set  the direction of the pin only */
			switch(Copy_u8Port)
			{
			case PORTA_ID :
				SET_BIT(DDRA,Copy_u8Pin);
				local_status=E_OK;
				break;
			case PORTB_ID :
				SET_BIT(DDRB,Copy_u8Pin);
				local_status=E_OK;
				break;
			case PORTC_ID :
				SET_BIT(DDRC,Copy_u8Pin);
				local_status=E_OK;
				break;
			case PORTD_ID :
				SET_BIT(DDRD,Copy_u8Pin);
				local_status=E_OK;
				break;
			default :
				local_status=E_NOT_OK;
				break;
			}
		}
		/* input set direction */
		else if(Copy_u8Direction==INPUT)
		{

			/* choosing the port to set  the direction of the pin only */
			switch(Copy_u8Port)
			{
			case PORTA_ID : CLR_BIT(DDRA,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTB_ID : CLR_BIT(DDRB,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTC_ID : CLR_BIT(DDRC,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTD_ID :CLR_BIT(DDRD,Copy_u8Pin);
			local_status=E_OK;
			break;
			default : local_status=E_NOT_OK;
			break;
			}
		}
	}

	return local_status;

}

/* ================ setting the port value function =========*/
u8 DIO_u8SetPortValue(u8 Copy_u8Port, u8 Copy_u8Value)
{
	u8 local_status=E_NOT_OK;

	switch (Copy_u8Port)
	{
	case PORTA_ID: PORTA=Copy_u8Value;
	local_status=E_OK;
	break;
	case PORTB_ID: PORTB=Copy_u8Value;
	local_status=E_OK;
	break;
	case PORTC_ID: PORTC=Copy_u8Value;
	local_status=E_OK;
	break;
	case PORTD_ID: PORTD=Copy_u8Value;
	local_status=E_OK;
	break;
	default: local_status=E_NOT_OK;
	break;
	}

	return local_status;
}

/* ================ setting the pin value function =========*/

u8 DIO_u8SetPinValue(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8Value)
{
	u8 local_status=E_NOT_OK;

	if (Copy_u8Pin >PIN_CHECK)
	{
		local_status=E_NOT_OK;
	}
	else
	{
		if (Copy_u8Value==HIGH)
		{
			switch (Copy_u8Port)
			{
			case PORTA_ID: SET_BIT(PORTA,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTB_ID: SET_BIT(PORTB,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTC_ID: SET_BIT(PORTC,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTD_ID: SET_BIT(PORTD,Copy_u8Pin);
			local_status=E_OK;
			break;
			default: local_status=E_NOT_OK;
			break;
			}
		}

		else if (Copy_u8Value==LOW)
		{
			switch (Copy_u8Port)
			{
			case PORTA_ID: CLR_BIT(PORTA,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTB_ID: CLR_BIT(PORTB,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTC_ID: CLR_BIT(PORTC,Copy_u8Pin);
			local_status=E_OK;
			break;
			case PORTD_ID: CLR_BIT(PORTD,Copy_u8Pin);
			local_status=E_OK;
			break;
			default: local_status=E_NOT_OK;
			break;
			}
		}
	}

	return local_status;
}

/* ================ getting the port value function =========*/
u8 DIO_u8GetPortValue(u8 Copy_u8Port, u8 *Ptr_u8ToVal)
{
	u8 local_status=E_NOT_OK;

	if( Ptr_u8ToVal== NULL_PTR)
	{
		local_status=E_NOT_OK;
	}
	else
	{
		switch(Copy_u8Port)
		{
		case PORTA_ID : *Ptr_u8ToVal=PINA;
		local_status=E_OK;
		break;
		case PORTB_ID : *Ptr_u8ToVal=PINB;
		local_status=E_OK;
		break;
		case PORTC_ID : *Ptr_u8ToVal=PINC;
		local_status=E_OK;
		break;
		case PORTD_ID : *Ptr_u8ToVal=PIND;
		local_status=E_OK;
		break;
		default : local_status=E_NOT_OK;
		break;

		}
	}

	return local_status;
}


/* ================ getting the pin value function =========*/
u8 DIO_u8GetPinValue(u8 Copy_u8Port, u8 Copy_u8Pin, u8 *Ptr_u8ToVal)
{
	u8 local_status=E_NOT_OK;
	/* ================ checking the pin exist and the value is not null =========*/
	if(Copy_u8Pin >PIN_CHECK || Ptr_u8ToVal== NULL_PTR)
	{
		local_status=E_NOT_OK;
	}
	else
	{
		switch(Copy_u8Port)
		{
		case PORTA_ID:*Ptr_u8ToVal= GET_BIT(PINA,Copy_u8Pin);
		local_status=E_OK;
		break;
		case PORTB_ID:*Ptr_u8ToVal= GET_BIT(PINB,Copy_u8Pin);
		local_status=E_OK;
		break;
		case PORTC_ID:*Ptr_u8ToVal= GET_BIT(PINC,Copy_u8Pin);
		local_status=E_OK;
		break;
		case PORTD_ID:*Ptr_u8ToVal= GET_BIT(PIND,Copy_u8Pin);
		local_status=E_OK;
		break;
		default: local_status=E_NOT_OK;
		break;

		}
	}

	return local_status;
}



/* ================ toggling the pin  function =========*/
u8 DIO_u8TogglePin(u8 Copy_u8Port, u8 Copy_u8Pin)
{
	u8 local_status=E_NOT_OK;
	/* ================ checking the pin exist =========*/
	if (Copy_u8Pin>PIN_CHECK)
	{
		local_status=E_NOT_OK;
	}
	else
	{
		switch(Copy_u8Port)
		{
		case PORTA_ID: TOG_BIT(PORTA,Copy_u8Pin);
		local_status=E_OK;
		break;
		case PORTB_ID: TOG_BIT(PORTB,Copy_u8Pin);
		local_status=E_OK;
		break;
		case PORTC_ID: TOG_BIT(PORTC,Copy_u8Pin);
		local_status=E_OK;
		break;
		case PORTD_ID: TOG_BIT(PORTD,Copy_u8Pin);
		local_status=E_OK;
		break;
		default: local_status=E_NOT_OK;
		break;
		}
	}

	return local_status;
}



/* ================ pull-up function =========*/
u8 DIO_u8SetPinPullUp(u8 Copy_u8Port, u8 Copy_u8Pin, u8 Copy_u8State)
{
	u8 local_status=E_NOT_OK;

	/* pull-up = pin is input and its PORT bit is high */
	local_status=DIO_u8SetPinDirection(Copy_u8Port, Copy_u8Pin, INPUT);
	if(local_status==E_OK)
	{
		local_status=DIO_u8SetPinValue(Copy_u8Port, Copy_u8Pin, Copy_u8State);
	}

	return local_status;
}

/* ================ JTAG disable function =========*/
void DIO_voidDisableJTAG(void)
{
	u8 local_u8Value=MCUCSR | (1<<MCUCSR_JTD);

	/* timed sequence: JTD must be written twice within 4 clock cycles */
	MCUCSR=local_u8Value;
	MCUCSR=local_u8Value;
}
