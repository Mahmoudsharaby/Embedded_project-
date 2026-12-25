#ifndef HAL_SYSTICK_SYSTICK_INTERFACE_H_
#define HAL_SYSTICK_SYSTICK_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

/* 1 ms system tick built on the TIMER driver (Timer0, CTC) */
void SYSTICK_voidInit(void);
u32  SYSTICK_u32Millis(void);                                    /* ms since start-up */
void SYSTICK_voidDelayMs(u16 Copy_u16Ms);                        /* blocking delay */
u8   SYSTICK_u8Elapsed(u32 Copy_u32Start, u32 Copy_u32Period);   /* TRUE if the period passed */

#endif /* HAL_SYSTICK_SYSTICK_INTERFACE_H_ */
