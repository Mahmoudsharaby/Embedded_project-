#include "TIMER_interface.h"
#include "TIMER_private.h"
#include "TIMER_config.h"

/* Callback arrays [OVF, CTC] per timer */
static void (*TIMER0_CallBack[2])(void) = {NULL_PTR, NULL_PTR};
static void (*TIMER1_CallBack[2])(void) = {NULL_PTR, NULL_PTR};
static void (*TIMER2_CallBack[2])(void) = {NULL_PTR, NULL_PTR};
static void (*TIMER1_ICU_CallBack)(void) = NULL_PTR;

/* TIMER_u8Init */
u8 TIMER_u8Init(TIMER_Channel_t Copy_enChannel, TIMER_Mode_t Copy_enMode, u8 Copy_u8Prescaler)
{
	u8 local_status = E_NOT_OK;

	switch(Copy_enChannel)
	{
	/* Timer0 (8-bit) */
	case TIMER0_CHANNEL:
		/* Clear mode bits first */
		CLR_BIT(TCCR0, TCCR0_WGM00);
		CLR_BIT(TCCR0, TCCR0_WGM01);

		switch(Copy_enMode)
		{
		case TIMER_MODE_NORMAL:
			/* WGM01:00 = 00 (Normal) */
			SET_BIT(TIMSK, TIMSK_TOIE0);
			local_status = E_OK;
			break;

		case TIMER_MODE_CTC:
			/* WGM01:00 = 10 (CTC) */
			SET_BIT(TCCR0, TCCR0_WGM01);
			SET_BIT(TIMSK, TIMSK_OCIE0);
			local_status = E_OK;
			break;

		case TIMER_MODE_FAST_PWM:
			/* WGM01:00 = 11 (Fast PWM) */
			SET_BIT(TCCR0, TCCR0_WGM00);
			SET_BIT(TCCR0, TCCR0_WGM01);
			/* Non-inverting mode COM01:00 = 10 */
			SET_BIT(TCCR0, TCCR0_COM01);
			CLR_BIT(TCCR0, TCCR0_COM00);
			/* Set OC0 pin (PB3) as output */
			DIO_u8SetPinDirection(OC0_PORT, OC0_PIN, OUTPUT);
			local_status = E_OK;
			break;

		case TIMER_MODE_PHASE_CORRECT_PWM:
			/* WGM01:00 = 01 (Phase Correct) */
			SET_BIT(TCCR0, TCCR0_WGM00);
			/* Non-inverting mode COM01:00 = 10 */
			SET_BIT(TCCR0, TCCR0_COM01);
			CLR_BIT(TCCR0, TCCR0_COM00);
			/* Set OC0 pin (PB3) as output */
			DIO_u8SetPinDirection(OC0_PORT, OC0_PIN, OUTPUT);
			local_status = E_OK;
			break;

		default:
			local_status = E_NOT_OK;
			break;
		}

		/* Set prescaler */
		TCCR0 = (TCCR0 & ~TIMER_PRESCALER_MASK) | (Copy_u8Prescaler & TIMER_PRESCALER_MASK);
		break;

	/* Timer1 (16-bit) */
	case TIMER1_CHANNEL:
		/* Clear mode bits first */
		CLR_BIT(TCCR1A, TCCR1A_WGM10);
		CLR_BIT(TCCR1A, TCCR1A_WGM11);
		CLR_BIT(TCCR1B, TCCR1B_WGM12);
		CLR_BIT(TCCR1B, TCCR1B_WGM13);

		switch(Copy_enMode)
		{
		case TIMER_MODE_NORMAL:
			/* WGM13:10 = 0000 (Normal) */
			SET_BIT(TIMSK, TIMSK_TOIE1);
			local_status = E_OK;
			break;

		case TIMER_MODE_CTC:
			/* WGM13:10 = 0100 (CTC OCR1A top) */
			SET_BIT(TCCR1B, TCCR1B_WGM12);
			SET_BIT(TIMSK, TIMSK_OCIE1A);
			local_status = E_OK;
			break;

		case TIMER_MODE_FAST_PWM:
			/* WGM13:10 = 1110 (Fast PWM ICR1 top) */
			SET_BIT(TCCR1A, TCCR1A_WGM11);
			SET_BIT(TCCR1B, TCCR1B_WGM12);
			SET_BIT(TCCR1B, TCCR1B_WGM13);
			/* Non-inverting on OC1A */
			SET_BIT(TCCR1A, TCCR1A_COM1A1);
			CLR_BIT(TCCR1A, TCCR1A_COM1A0);
			/* Set OC1A pin (PD5) as output */
			DIO_u8SetPinDirection(OC1A_PORT, OC1A_PIN, OUTPUT);
			local_status = E_OK;
			break;

		case TIMER_MODE_PHASE_CORRECT_PWM:
			/* WGM13:10 = 1010 (Phase Correct ICR1 top) */
			SET_BIT(TCCR1A, TCCR1A_WGM11);
			SET_BIT(TCCR1B, TCCR1B_WGM13);
			/* Non-inverting on OC1A */
			SET_BIT(TCCR1A, TCCR1A_COM1A1);
			CLR_BIT(TCCR1A, TCCR1A_COM1A0);
			/* Set OC1A pin (PD5) as output */
			DIO_u8SetPinDirection(OC1A_PORT, OC1A_PIN, OUTPUT);
			local_status = E_OK;
			break;

		case TIMER1_MODE_FAST_PWM_ICR1_TOP:
			/* WGM13:10 = 1110 (Mode 14: Fast PWM ICR1 top) */
			SET_BIT(TCCR1A, TCCR1A_WGM11);
			SET_BIT(TCCR1B, TCCR1B_WGM12);
			SET_BIT(TCCR1B, TCCR1B_WGM13);
			/* Non-inverting on OC1A */
			SET_BIT(TCCR1A, TCCR1A_COM1A1);
			CLR_BIT(TCCR1A, TCCR1A_COM1A0);
			/* Set OC1A pin (PD5) as output */
			DIO_u8SetPinDirection(OC1A_PORT, OC1A_PIN, OUTPUT);
			local_status = E_OK;
			break;

		default:
			local_status = E_NOT_OK;
			break;
		}

		/* Set prescaler */
		TCCR1B = (TCCR1B & ~TIMER_PRESCALER_MASK) | (Copy_u8Prescaler & TIMER_PRESCALER_MASK);
		break;

	/* Timer2 (8-bit) */
	case TIMER2_CHANNEL:
		/* Clear mode bits first */
		CLR_BIT(TCCR2, TCCR2_WGM20);
		CLR_BIT(TCCR2, TCCR2_WGM21);

		switch(Copy_enMode)
		{
		case TIMER_MODE_NORMAL:
			/* WGM21:20 = 00 (Normal) */
			SET_BIT(TIMSK, TIMSK_TOIE2);
			local_status = E_OK;
			break;

		case TIMER_MODE_CTC:
			/* WGM21:20 = 10 (CTC) */
			SET_BIT(TCCR2, TCCR2_WGM21);
			SET_BIT(TIMSK, TIMSK_OCIE2);
			local_status = E_OK;
			break;

		case TIMER_MODE_FAST_PWM:
			/* WGM21:20 = 11 (Fast PWM) */
			SET_BIT(TCCR2, TCCR2_WGM20);
			SET_BIT(TCCR2, TCCR2_WGM21);
			/* Non-inverting mode */
			SET_BIT(TCCR2, TCCR2_COM21);
			CLR_BIT(TCCR2, TCCR2_COM20);
			/* Set OC2 pin (PD7) as output */
			DIO_u8SetPinDirection(OC2_PORT, OC2_PIN, OUTPUT);
			local_status = E_OK;
			break;

		case TIMER_MODE_PHASE_CORRECT_PWM:
			/* WGM21:20 = 01 (Phase Correct) */
			SET_BIT(TCCR2, TCCR2_WGM20);
			/* Non-inverting mode */
			SET_BIT(TCCR2, TCCR2_COM21);
			CLR_BIT(TCCR2, TCCR2_COM20);
			/* Set OC2 pin (PD7) as output */
			DIO_u8SetPinDirection(OC2_PORT, OC2_PIN, OUTPUT);
			local_status = E_OK;
			break;

		default:
			local_status = E_NOT_OK;
			break;
		}

		/* Set prescaler */
		TCCR2 = (TCCR2 & ~TIMER_PRESCALER_MASK) | (Copy_u8Prescaler & TIMER_PRESCALER_MASK);
		break;

	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8Start */
u8 TIMER_u8Start(TIMER_Channel_t Copy_enChannel, u8 Copy_u8Prescaler)
{
	u8 local_status = E_NOT_OK;

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		TCCR0 = (TCCR0 & ~TIMER_PRESCALER_MASK) | (Copy_u8Prescaler & TIMER_PRESCALER_MASK);
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		TCCR1B = (TCCR1B & ~TIMER_PRESCALER_MASK) | (Copy_u8Prescaler & TIMER_PRESCALER_MASK);
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		TCCR2 = (TCCR2 & ~TIMER_PRESCALER_MASK) | (Copy_u8Prescaler & TIMER_PRESCALER_MASK);
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8Stop */
u8 TIMER_u8Stop(TIMER_Channel_t Copy_enChannel)
{
	u8 local_status = E_NOT_OK;

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		/* Clear prescaler bits = no clock */
		TCCR0 &= ~TIMER_PRESCALER_MASK;
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		TCCR1B &= ~TIMER_PRESCALER_MASK;
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		TCCR2 &= ~TIMER_PRESCALER_MASK;
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8SetPreload */
u8 TIMER_u8SetPreload(TIMER_Channel_t Copy_enChannel, u16 Copy_u16PreloadVal)
{
	u8 local_status = E_NOT_OK;

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		TCNT0 = (u8)Copy_u16PreloadVal;
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		TCNT1 = Copy_u16PreloadVal;
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		TCNT2 = (u8)Copy_u16PreloadVal;
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8SetCompareMatch */
u8 TIMER_u8SetCompareMatch(TIMER_Channel_t Copy_enChannel, u16 Copy_u16CompareVal)
{
	u8 local_status = E_NOT_OK;

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		OCR0 = (u8)Copy_u16CompareVal;
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		OCR1A = Copy_u16CompareVal;
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		OCR2 = (u8)Copy_u16CompareVal;
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8GetCounterValue */
u8 TIMER_u8GetCounterValue(TIMER_Channel_t Copy_enChannel, u16 *Copy_pu16CounterVal)
{
	u8 local_status = E_NOT_OK;

	if(Copy_pu16CounterVal == NULL_PTR)
	{
		return E_NOT_OK;
	}

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		*Copy_pu16CounterVal = TCNT0;
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		*Copy_pu16CounterVal = TCNT1;
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		*Copy_pu16CounterVal = TCNT2;
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8SetCallBack */
u8 TIMER_u8SetCallBack(TIMER_Channel_t Copy_enChannel, void (*Copy_pvCallBackFunc)(void))
{
	u8 local_status = E_NOT_OK;

	if(Copy_pvCallBackFunc == NULL_PTR)
	{
		return E_NOT_OK;
	}

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		TIMER0_CallBack[TIMER_CTC_INDEX] = Copy_pvCallBackFunc;
		TIMER0_CallBack[TIMER_OVF_INDEX] = Copy_pvCallBackFunc;
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		TIMER1_CallBack[TIMER_CTC_INDEX] = Copy_pvCallBackFunc;
		TIMER1_CallBack[TIMER_OVF_INDEX] = Copy_pvCallBackFunc;
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		TIMER2_CallBack[TIMER_CTC_INDEX] = Copy_pvCallBackFunc;
		TIMER2_CallBack[TIMER_OVF_INDEX] = Copy_pvCallBackFunc;
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER_u8SetPWMDutyCycle */
u8 TIMER_u8SetPWMDutyCycle(TIMER_Channel_t Copy_enChannel, u8 Copy_u8DutyPercent)
{
	u8 local_status = E_NOT_OK;

	if(Copy_u8DutyPercent > TIMER_DUTY_MAX)
	{
		return E_NOT_OK;
	}

	switch(Copy_enChannel)
	{
	case TIMER0_CHANNEL:
		OCR0 = (u8)(((u16)Copy_u8DutyPercent * TIMER_MAX_8BIT) / TIMER_DUTY_MAX);
		local_status = E_OK;
		break;
	case TIMER1_CHANNEL:
		OCR1A = (u16)(((u32)Copy_u8DutyPercent * ICR1) / TIMER_DUTY_MAX);
		local_status = E_OK;
		break;
	case TIMER2_CHANNEL:
		OCR2 = (u8)(((u16)Copy_u8DutyPercent * TIMER_MAX_8BIT) / TIMER_DUTY_MAX);
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	return local_status;
}

/* TIMER1_u8SetTopICR1 */
u8 TIMER1_u8SetTopICR1(u16 Copy_u16TopVal)
{
	ICR1 = Copy_u16TopVal;
	return E_OK;
}

/* TIMER1_u8ICUSetTriggerEdge */
u8 TIMER1_u8ICUSetTriggerEdge(TIMER_ICUEdge_t Copy_enEdge)
{
	u8 local_status = E_NOT_OK;

	switch(Copy_enEdge)
	{
	case TIMER_ICU_FALLING_EDGE:
		CLR_BIT(TCCR1B, TCCR1B_ICES1);
		local_status = E_OK;
		break;
	case TIMER_ICU_RISING_EDGE:
		SET_BIT(TCCR1B, TCCR1B_ICES1);
		local_status = E_OK;
		break;
	default:
		local_status = E_NOT_OK;
		break;
	}

	/* Enable ICU interrupt */
	SET_BIT(TIMSK, TIMSK_TICIE1);

	return local_status;
}

/* TIMER1_u8ICUGetCaptureValue */
u8 TIMER1_u8ICUGetCaptureValue(u16 *Copy_pu16CaptureVal)
{
	u8 local_status = E_NOT_OK;

	if(Copy_pu16CaptureVal == NULL_PTR)
	{
		return E_NOT_OK;
	}

	*Copy_pu16CaptureVal = ICR1;
	local_status = E_OK;

	return local_status;
}


/* ISR: Timer0 OVF __vector_11 */
void __vector_11(void) __attribute__((signal, used, externally_visible));
void __vector_11(void)
{
	if(TIMER0_CallBack[TIMER_OVF_INDEX] != NULL_PTR)
	{
		TIMER0_CallBack[TIMER_OVF_INDEX]();
	}
}

/* ISR: Timer0 CTC __vector_10 */
void __vector_10(void) __attribute__((signal, used, externally_visible));
void __vector_10(void)
{
	if(TIMER0_CallBack[TIMER_CTC_INDEX] != NULL_PTR)
	{
		TIMER0_CallBack[TIMER_CTC_INDEX]();
	}
}

/* ISR: Timer1 OVF __vector_9 */
void __vector_9(void) __attribute__((signal, used, externally_visible));
void __vector_9(void)
{
	if(TIMER1_CallBack[TIMER_OVF_INDEX] != NULL_PTR)
	{
		TIMER1_CallBack[TIMER_OVF_INDEX]();
	}
}

/* ISR: Timer1 COMPA __vector_7 */
void __vector_7(void) __attribute__((signal, used, externally_visible));
void __vector_7(void)
{
	if(TIMER1_CallBack[TIMER_CTC_INDEX] != NULL_PTR)
	{
		TIMER1_CallBack[TIMER_CTC_INDEX]();
	}
}

/* TIMER1_u8ICUSetCallBack */
u8 TIMER1_u8ICUSetCallBack(void (*Copy_pvCallBackFunc)(void))
{
	if(Copy_pvCallBackFunc == NULL_PTR)
	{
		return E_NOT_OK;
	}

	TIMER1_ICU_CallBack = Copy_pvCallBackFunc;
	return E_OK;
}

/* ISR: Timer1 ICU __vector_6 */
void __vector_6(void) __attribute__((signal, used, externally_visible));
void __vector_6(void)
{
	if(TIMER1_ICU_CallBack != NULL_PTR)
	{
		TIMER1_ICU_CallBack();
	}
}

/* ISR: Timer2 OVF __vector_5 */
void __vector_5(void) __attribute__((signal, used, externally_visible));
void __vector_5(void)
{
	if(TIMER2_CallBack[TIMER_OVF_INDEX] != NULL_PTR)
	{
		TIMER2_CallBack[TIMER_OVF_INDEX]();
	}
}

/* ISR: Timer2 CTC __vector_4 */
void __vector_4(void) __attribute__((signal, used, externally_visible));
void __vector_4(void)
{
	if(TIMER2_CallBack[TIMER_CTC_INDEX] != NULL_PTR)
	{
		TIMER2_CallBack[TIMER_CTC_INDEX]();
	}
}
