#ifndef MCAL_WDT_WDT_PRIVATE_H_
#define MCAL_WDT_WDT_PRIVATE_H_

/* WDTCR Bit Positions */
#define WDTCR_WDP0      0
#define WDTCR_WDP1      1
#define WDTCR_WDP2      2
#define WDTCR_WDE       3
#define WDTCR_WDTOE     4

/* WDT Prescaler Mask */
#define WDT_PRESCALER_MASK    0x07

/* WDT Max Timeout Value */
#define WDT_MAX_TIMEOUT       7

#endif /* MCAL_WDT_WDT_PRIVATE_H_ */
