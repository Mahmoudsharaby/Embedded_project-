#include "../../utilities/STD_TYPES.h"
#include "../../utilities/Marocs.h"
#include "../../utilities/MCU.h"
#include "../../MCAL/TIMER/TIMER_interface.h"
#include "../../MCAL/TIMER/TIMER_config.h"
#include "../../MCAL/WDT/WDT_interface.h"

#include "SYSTICK_interface.h"
#include "SYSTICK_config.h"

static volatile u32 SYSTICK_u32Ticks = 0;

/* called by the Timer0 compare ISR every 1 ms */
static void SYSTICK_voidTick(void)
{
	SYSTICK_u32Ticks++;
}

/* SYSTICK Init */
void SYSTICK_voidInit(void)
{
	TIMER_u8SetCallBack(TIMER0_CHANNEL, SYSTICK_voidTick);
	TIMER_u8SetPreload(TIMER0_CHANNEL, 0);
	TIMER_u8SetCompareMatch(TIMER0_CHANNEL, SYSTICK_COMPARE_VALUE);
	TIMER_u8Init(TIMER0_CHANNEL, TIMER_MODE_CTC, TIMER01_PRESCALER_64);
}

/* SYSTICK Milliseconds */
u32 SYSTICK_u32Millis(void)
{
	u32 local_u32Copy = 0;
	u8 local_u8Sreg = SREG;

	/* the 32-bit counter is read in 4 steps: stop the ISR changing it halfway */
	cli();
	local_u32Copy = SYSTICK_u32Ticks;
	SREG = local_u8Sreg;

	return local_u32Copy;
}

/* SYSTICK Delay */
void SYSTICK_voidDelayMs(u16 Copy_u16Ms)
{
	u32 local_u32Start = SYSTICK_u32Millis();

	while ((SYSTICK_u32Millis() - local_u32Start) < Copy_u16Ms)
	{
		/* long waits (modem replies) must not trip the watchdog */
		WDT_voidRefresh();
	}
}

/* SYSTICK Elapsed */
u8 SYSTICK_u8Elapsed(u32 Copy_u32Start, u32 Copy_u32Period)
{
	u8 local_u8Result = FALSE;

	if ((SYSTICK_u32Millis() - Copy_u32Start) >= Copy_u32Period)
	{
		local_u8Result = TRUE;
	}

	return local_u8Result;
}
