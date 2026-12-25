#ifndef MCAL_TIMER_TIMER_INTERFACE_H_
#define MCAL_TIMER_TIMER_INTERFACE_H_

#include "../../MCAL/DIO/DIO.h"

/* Timer Channel Enum */
typedef enum
{
	TIMER0_CHANNEL = 0,
	TIMER1_CHANNEL,
	TIMER2_CHANNEL
} TIMER_Channel_t;

/* Timer Mode Enum */
typedef enum
{
	TIMER_MODE_NORMAL = 0,
	TIMER_MODE_CTC,
	TIMER_MODE_FAST_PWM,
	TIMER_MODE_PHASE_CORRECT_PWM,
	TIMER1_MODE_FAST_PWM_ICR1_TOP
} TIMER_Mode_t;

/* ICU Edge Select Enum */
typedef enum
{
	TIMER_ICU_FALLING_EDGE = 0,
	TIMER_ICU_RISING_EDGE
} TIMER_ICUEdge_t;

/* Timer MCAL APIs */
u8 TIMER_u8Init(TIMER_Channel_t Copy_enChannel, TIMER_Mode_t Copy_enMode, u8 Copy_u8Prescaler);
u8 TIMER_u8Start(TIMER_Channel_t Copy_enChannel, u8 Copy_u8Prescaler);
u8 TIMER_u8Stop(TIMER_Channel_t Copy_enChannel);
u8 TIMER_u8SetPreload(TIMER_Channel_t Copy_enChannel, u16 Copy_u16PreloadVal);
u8 TIMER_u8SetCompareMatch(TIMER_Channel_t Copy_enChannel, u16 Copy_u16CompareVal);
u8 TIMER_u8GetCounterValue(TIMER_Channel_t Copy_enChannel, u16 *Copy_pu16CounterVal);
u8 TIMER_u8SetCallBack(TIMER_Channel_t Copy_enChannel, void (*Copy_pvCallBackFunc)(void));

/* PWM APIs */
u8 TIMER_u8SetPWMDutyCycle(TIMER_Channel_t Copy_enChannel, u8 Copy_u8DutyPercent);
u8 TIMER1_u8SetTopICR1(u16 Copy_u16TopVal);

/* ICU APIs */
u8 TIMER1_u8ICUSetTriggerEdge(TIMER_ICUEdge_t Copy_enEdge);
u8 TIMER1_u8ICUGetCaptureValue(u16 *Copy_pu16CaptureVal);
u8 TIMER1_u8ICUSetCallBack(void (*Copy_pvCallBackFunc)(void));

#endif /* MCAL_TIMER_TIMER_INTERFACE_H_ */
