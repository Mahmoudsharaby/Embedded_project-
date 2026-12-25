#include "EXTI_INT.h"
void EXTI_voidInit(EXTI_SourceType src, EXTI_senseControlType sense)
{
	switch(src)
	{
	case EXTI_INT0:

		CLR_BIT(MCUCR,0);
		CLR_BIT(MCUCR,1);
		if(sense & 0x01)
		{
			SET_BIT(MCUCR,0);
		}
		if(sense & 0x02)
		{
			SET_BIT(MCUCR,1);
		}
		break;

	case EXTI_INT1:
		CLR_BIT(MCUCR,2);
		CLR_BIT(MCUCR,3);
		if(sense & 0x01)
		{
			SET_BIT(MCUCR,2);
		}
		if(sense & 0x02)
		{
			SET_BIT(MCUCR,3);
		}
		break;
	case EXTI_INT2:
		/* INT2 has edges only: low level / any change act as falling edge */
		if (sense ==EXTI_RISING_EDGE)
		{
			SET_BIT(MCUCSR,6);
		}
		else
		{
			CLR_BIT(MCUCSR,6);
		}
		break;
	default:
		break;
	}
}

void EXTI_voidEnable(EXTI_SourceType src)
{
	/* clear an old flag first (write 1), or the ISR fires at once for an edge
	   that happened before the interrupt was enabled */
	switch(src)
	{
	case EXTI_INT0:
		SET_BIT(GIFR,6);
		SET_BIT(GICR,6);
		break;
	case EXTI_INT1:
		SET_BIT(GIFR,7);
		SET_BIT(GICR,7);
		break;
	case EXTI_INT2:
		SET_BIT(GIFR,5);
		SET_BIT(GICR,5);
		break;
	default:
		break;
	}
}

void EXTI_voidDisable(EXTI_SourceType src)
{
	switch(src)
	{
	case EXTI_INT0:
		CLR_BIT(GICR,6);
		break;
	case EXTI_INT1:
		CLR_BIT(GICR,7);
		break;
	case EXTI_INT2:
		CLR_BIT(GICR,5);
		break;
	default:
		break;
	}
}


static void (*EXTI_CallBack[3])(void)={NULL_PTR,NULL_PTR,NULL_PTR};


void EXTI_voidSetCallBack(EXTI_SourceType src, void (*copy_pVoidCallBack)(void))
{
	/* src is checked so a wrong value cannot write past the array */
	if((copy_pVoidCallBack != NULL_PTR) && (src <= EXTI_INT2))
	{
		EXTI_CallBack[src]=copy_pVoidCallBack;
	}
}

void __vector_1(void) __attribute__((signal, used, externally_visible));
void __vector_1(void)
{
	if (EXTI_CallBack[0] != NULL_PTR)
	{
		EXTI_CallBack[0]();
	}
}

void __vector_2(void) __attribute__((signal, used, externally_visible));
void __vector_2(void)
{
	if (EXTI_CallBack[1] != NULL_PTR)
	{
		EXTI_CallBack[1]();
	}
}


void __vector_3(void) __attribute__((signal, used, externally_visible));
void __vector_3(void)
{
	if (EXTI_CallBack[2] != NULL_PTR)
	{
		EXTI_CallBack[2]();
	}
}
