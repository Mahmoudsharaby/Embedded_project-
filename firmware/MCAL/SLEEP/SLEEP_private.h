#ifndef MCAL_SLEEP_SLEEP_PRIVATE_H_
#define MCAL_SLEEP_SLEEP_PRIVATE_H_

/* MCUCR Bit Positions */
#define MCUCR_SM0      4
#define MCUCR_SM1      5
#define MCUCR_SM2      6
#define MCUCR_SE       7

/* ACSR bit 7: analog comparator disable */
#define ACSR_ACD       7

/* SM2..SM0 mask inside MCUCR */
#define SLEEP_MODE_MASK    0x70

#endif /* MCAL_SLEEP_SLEEP_PRIVATE_H_ */
