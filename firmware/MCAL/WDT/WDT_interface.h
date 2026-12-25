#ifndef MCAL_WDT_WDT_INTERFACE_H_
#define MCAL_WDT_WDT_INTERFACE_H_

#include "../../MCAL/DIO/DIO.h"

/* Watchdog Timeout Prescaler Enum */
typedef enum
{
	WDT_TIMEOUT_16_3_MS = 0,
	WDT_TIMEOUT_32_5_MS,
	WDT_TIMEOUT_65_MS,
	WDT_TIMEOUT_130_MS,
	WDT_TIMEOUT_260_MS,
	WDT_TIMEOUT_520_MS,
	WDT_TIMEOUT_1000_MS,
	WDT_TIMEOUT_2100_MS
} WDT_Timeout_t;

/* WDT MCAL APIs */
u8   WDT_u8Enable(WDT_Timeout_t Copy_enTimeout);
void WDT_voidDisable(void);
void WDT_voidRefresh(void);

#endif /* MCAL_WDT_WDT_INTERFACE_H_ */
