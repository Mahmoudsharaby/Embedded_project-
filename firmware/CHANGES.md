# Changes: phone firmware moved onto the assignment-1 drivers

## Structure
- `LIB/` + `MCU/` replaced by the assignment's `utilities/` (STD_TYPES.h, Marocs.h, MCU.h).
- MCAL replaced by the assignment drivers: DIO, EXTI, ADC, UART, TIMER, WDT.
- New modules written in the same style: `MCAL/EEPROM` (internal EEPROM), `MCAL/SLEEP`,
  `HAL/SYSTICK` (1 ms tick on the TIMER driver), `utilities/PGM.h` (flash strings).
- `APP/main.c` moved to `Main/main.c`. All includes are relative paths.
- HAL/APP renamed to the same style (`_void`, `Copy_`, `local_`, `u8` status) and formatted
  with `.clang-format` (tabs, Allman braces, braces on every if).

## Added to the assignment drivers
- DIO: `PIN0_ID..PIN7_ID`, `PORT_OUTPUT/INPUT`, `DIO_u8SetPinPullUp`, `DIO_voidDisableJTAG`,
  inline fast access (one instruction each) for the TFT bus.
- ADC: `ADC_u8ReadMilliVolt`, `ADC_voidEnable/Disable`.
- UART: buffered receive (`UART_u8EnableRxBuffer`, `UART_u8ReadBufferedByte`, `UART_u8RxAvailable`,
  `UART_voidFlushRx`, `UART_u8RxOverflowFlag`), `UART_u8SendStringFlashSynch`, 19200 baud.
- STD_TYPES: `TRUE/FALSE`, `E_TIMEOUT`, `E_BUSY`. Marocs.h: `MIN/MAX`. MCU.h: GIFR, ACSR, SFIOR, EEPROM registers.
- Watchdog (2.1 s) used by the phone: main loop, delays and modem waits feed it; off in power-down.

## Bugs fixed in the assignment drivers
1. DIO.h included `../../Utilities/...` with a capital U: fails on case-sensitive file systems (Linux, CI).
2. ADC async ISR never stored the result and left the ADC interrupt on.
3. ADC read had no channel check: channel > 7 overwrote the reference bits.
4. EXTI callback index unchecked (wrong source wrote past the array); no default cases.
5. EXTI enable did not clear the pending flag: an old edge fired the ISR at once.
6. UART receive-string had no length limit (buffer overflow on a long line).
7. UART async send of "" wrote '\0' then read past the string; TX ISR had no NULL check.
8. UART init did not clear UCSRA: a U2X bit left by a bootloader doubles the baud rate.
9. `sei()/cli()` had no memory barrier: the compiler could move code out of a critical section.
10. ISRs lacked `used, externally_visible`: with -flto (needed for flash size) they were dropped.

## Bugs fixed in the phone code
1. BUTTON: pin value could be used uninitialised if the read failed (spurious key press).
2. GSM: comment for AT+CHFA had slipped below `#endif` (misleading next to AT+MORING).
3. power.c: the watchdog is now stopped before power-down and restarted on wake.
