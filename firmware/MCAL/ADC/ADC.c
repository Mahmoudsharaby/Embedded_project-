#include "ADC_int.h"

static void (*ADC_CallBack)(void)=NULL_PTR;
static ADC_ValueReadType *ADC_AsyncResult=NULL_PTR;

u8 ADC_u8Init(void)
{
	/* set AVCC */
	SET_BIT(ADMUX, BIT_6);
	CLR_BIT(ADMUX, BIT_7);
	/* Right adjust */
	CLR_BIT(ADMUX,BIT_5);
	/*======== prescaler 128*/
	SET_BIT(ADCSRA,BIT_2);
	SET_BIT(ADCSRA,BIT_1);
	SET_BIT(ADCSRA,BIT_0);
	/* ENable ADC */
	SET_BIT(ADCSRA,BIT_7);

	return E_OK;

}

/* ======= select the channel, keeping the reference and adjust bits ======= */
static void ADC_voidSelectChannel(ADC_ChannelType channel)
{
	CLR_BIT(ADMUX,BIT_4);
	CLR_BIT(ADMUX,BIT_3);
	CLR_BIT(ADMUX,BIT_2);
	CLR_BIT(ADMUX,BIT_1);
	CLR_BIT(ADMUX,BIT_0);
	ADMUX= ADMUX | channel; // oring with the channel
}

u8 ADC_u8ReadChannelBlocking(ADC_ChannelType channel,ADC_ValueReadType *value)
{
	u8 local_status=E_NOT_OK;

	/* a channel above 7 would overwrite the reference bits */
	if((channel <= ADC_CH7) && (value != NULL_PTR))
	{
		ADC_voidSelectChannel(channel);

		/* Start conversion */
		SET_BIT(ADCSRA,BIT_6);
		while(GET_BIT(ADCSRA,BIT_4)==0)
		{ /*busy wait*/}
		SET_BIT(ADCSRA,BIT_4);

		// Result of the ADC
		*value=ADC_DATA;
		local_status=E_OK;
	}

	return local_status;
}

u8 ADC_u8ReadMilliVolt(ADC_ChannelType channel,u16 *value)
{
	u8 local_status=E_NOT_OK;
	ADC_ValueReadType local_u16Digital=0;

	if(value != NULL_PTR)
	{
		local_status=ADC_u8ReadChannelBlocking(channel,&local_u16Digital);
		if(local_status==E_OK)
		{
			*value=(u16)(((u32)local_u16Digital * ADC_VREF_MV) / ADC_MAX_VALUE);
		}
	}

	return local_status;
}

u8 ADC_u8StartConversionAsync(ADC_ChannelType channel,ADC_ValueReadType *value)
{
	u8 local_status=E_NOT_OK;

	if((channel <= ADC_CH7) && (value != NULL_PTR))
	{
		ADC_AsyncResult=value;
		ADC_voidSelectChannel(channel);

		SET_BIT(ADCSRA,BIT_3); //ADIE
		/* Start conversion */
		SET_BIT(ADCSRA,BIT_6);

		local_status=E_OK;
	}

	return local_status;
}

void ADC_voidSetCallBack(void (*Copy_pVoidCallBack)(void))
{
	if(Copy_pVoidCallBack != NULL_PTR)
	{
		ADC_CallBack=Copy_pVoidCallBack;
	}
}

/* ======= ADC on/off (the ADC draws current in power-down sleep) ======= */
void ADC_voidEnable(void)
{
	SET_BIT(ADCSRA,BIT_7);
}

void ADC_voidDisable(void)
{
	CLR_BIT(ADCSRA,BIT_7);
}

void __vector_16(void) __attribute__((signal, used, externally_visible));

void __vector_16(void)
{
	/* store the result for the async caller, then stop the interrupt */
	if(ADC_AsyncResult != NULL_PTR)
	{
		*ADC_AsyncResult=ADC_DATA;
	}
	CLR_BIT(ADCSRA,BIT_3);

	if(ADC_CallBack !=NULL_PTR)
	{
		ADC_CallBack();
	}
}
