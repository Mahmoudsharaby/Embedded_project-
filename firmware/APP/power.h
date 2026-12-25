/******************************************************************************
 * File        : power.h
 * Layer       : APP
 * Description : Power manager.
 *   Awake      : CPU in IDLE sleep between main-loop passes (wakes every 1 ms
 *                tick or UART byte), display on.
 *   Screen off : after POWER_SCREEN_OFF_MS without touch / button, when no
 *                call is active: display sleeps, modem may sleep (DTR), and
 *                the CPU enters POWER-DOWN until
 *                  - the modem's RING line goes low (call or new SMS), or
 *                  - the wake button SW4 (PD3 / INT1) is pressed.
 *****************************************************************************/
#ifndef POWER_H_
#define POWER_H_

#include "../utilities/STD_TYPES.h"
#include "../MCAL/WDT/WDT_interface.h"

#define POWER_SCREEN_OFF_MS 30000u /* inactivity before the screen turns off */

/* Watchdog: resets the phone if the main loop hangs for more than ~2 s.
   Fed by the main loop, by SYSTICK delays and while waiting on the modem. */
#define POWER_WDT_TIMEOUT WDT_TIMEOUT_2100_MS

void POWER_voidActivity(void); /* touch, button or modem event: restart the timer */
void POWER_voidTask(void);     /* call every main-loop pass */
void POWER_voidIdle(void);     /* IDLE sleep until the next interrupt (end of loop) */

#endif /* POWER_H_ */
