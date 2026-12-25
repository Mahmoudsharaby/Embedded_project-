#include "../../utilities/STD_TYPES.h"
#include "../../utilities/Marocs.h"
#include "../../utilities/MCU.h"

#include "WDT_interface.h"
#include "WDT_private.h"

/* WDT Enable Function */
u8 WDT_u8Enable(WDT_Timeout_t Copy_enTimeout)
{
	u8 local_status = E_NOT_OK;

	if (Copy_enTimeout <= WDT_MAX_TIMEOUT)
	{
		/* Clear old prescaler bits and set new ones */
		WDTCR &= ~(WDT_PRESCALER_MASK);
		WDTCR |= Copy_enTimeout;

		/* Enable Watchdog */
		SET_BIT(WDTCR, WDTCR_WDE);

		local_status = E_OK;
	}

	return local_status;
}

/* WDT Disable Function */
void WDT_voidDisable(void)
{
	/* Timed sequence: set WDTOE and WDE in the same operation */
	WDTCR |= (1 << WDTCR_WDTOE) | (1 << WDTCR_WDE);

	/* Within 4 clock cycles, clear WDE */
	WDTCR = 0x00;
}

/* WDT Refresh (Reset Timer) Function */
void WDT_voidRefresh(void)
{
	__asm__ __volatile__("wdr");
}
