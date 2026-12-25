#include "../../utilities/STD_TYPES.h"
#include "../../utilities/Marocs.h"
#include "../../utilities/MCU.h"
#include "../ADC/ADC_int.h"

#include "SLEEP_interface.h"
#include "SLEEP_private.h"

/* SLEEP Enter Function */
u8 SLEEP_u8Enter(SLEEP_Mode_t Copy_enMode)
{
	u8 local_status = E_NOT_OK;
	u8 local_u8AdcWasOn = GET_BIT(ADCSRA, 7);

	if ((Copy_enMode == SLEEP_IDLE) || (Copy_enMode == SLEEP_POWER_DOWN))
	{
		if (Copy_enMode == SLEEP_POWER_DOWN)
		{
			/* ADC and analog comparator draw current while asleep */
			ADC_voidDisable();
			SET_BIT(ACSR, ACSR_ACD);
		}

		/* SM2..SM0 = mode, then SE = 1, sleep, SE = 0 */
		MCUCR = (MCUCR & ~SLEEP_MODE_MASK) | ((u8)Copy_enMode << MCUCR_SM0);
		SET_BIT(MCUCR, MCUCR_SE);
		__asm__ __volatile__("sleep" ::: "memory");
		CLR_BIT(MCUCR, MCUCR_SE);

		if (Copy_enMode == SLEEP_POWER_DOWN)
		{
			CLR_BIT(ACSR, ACSR_ACD);
			/* ADC back on if it was on before (touch screen) */
			if (local_u8AdcWasOn == 1)
			{
				ADC_voidEnable();
			}
		}

		local_status = E_OK;
	}

	return local_status;
}
