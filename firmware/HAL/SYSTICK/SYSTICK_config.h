#ifndef HAL_SYSTICK_SYSTICK_CONFIG_H_
#define HAL_SYSTICK_SYSTICK_CONFIG_H_

/* Timer0 CTC: 16 MHz / 64 = 250 kHz, compare at 249 -> one tick every 1 ms */
#define SYSTICK_COMPARE_VALUE    249

#endif /* HAL_SYSTICK_SYSTICK_CONFIG_H_ */
