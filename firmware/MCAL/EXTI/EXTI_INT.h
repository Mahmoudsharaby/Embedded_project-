#ifndef MCAL_EXTI_EXTI_INT_H_
#define MCAL_EXTI_EXTI_INT_H_
#include "../../MCAL/DIO/DIO.h"
typedef enum
{
	EXTI_INT0=0,
	EXTI_INT1,
	EXTI_INT2
} EXTI_SourceType;


typedef enum
{
	EXTI_LOW_LEVEL =0,
	EXTI_ANY_CHANGE,
	EXTI_FALLING_EDGE,
	EXTI_RISING_EDGE
}EXTI_senseControlType;


void EXTI_voidInit(EXTI_SourceType src, EXTI_senseControlType sense);
void EXTI_voidEnable(EXTI_SourceType src);
void EXTI_voidDisable(EXTI_SourceType src);
void EXTI_voidSetCallBack(EXTI_SourceType src, void (*copy_pVoidCallBack)(void));
#endif /* MCAL_EXTI_EXTI_INT_H_ */
