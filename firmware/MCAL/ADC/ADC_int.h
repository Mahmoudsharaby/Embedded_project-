#ifndef MCAL_ADC_ADC_INT_H_
#define MCAL_ADC_ADC_INT_H_

#include "../DIO/DIO.h"

typedef enum
{
	ADC_CH0=0,
	ADC_CH1,
	ADC_CH2,
	ADC_CH3,
	ADC_CH4,
	ADC_CH5,
	ADC_CH6,
	ADC_CH7
} ADC_ChannelType;

typedef u16 ADC_ValueReadType;


#define BIT_7 7
#define BIT_6 6
#define BIT_5 5
#define BIT_4 4
#define BIT_3 3
#define BIT_2 2
#define BIT_1 1
#define BIT_0 0
/* AVCC = 5 V on this board */
#define ADC_VREF_MV    5000
#define ADC_MAX_VALUE  1023

u8 ADC_u8Init(void);
u8 ADC_u8ReadChannelBlocking(ADC_ChannelType channel,ADC_ValueReadType *value);
u8 ADC_u8StartConversionAsync(ADC_ChannelType channel, ADC_ValueReadType *value);
void ADC_voidSetCallBack(void (*Copy_pVoidCallBack)(void));
u8 ADC_u8ReadMilliVolt(ADC_ChannelType channel, u16 *value);
void ADC_voidEnable(void);
void ADC_voidDisable(void);

#endif /* MCAL_ADC_ADC_INT_H_ */
