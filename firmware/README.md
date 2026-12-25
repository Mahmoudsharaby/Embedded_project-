# AVR GSM Phone — firmware

> This file documents the firmware and the **Stage 1 prototype** wiring on the Eta32 kit.
> The final rev B PCB uses the same firmware and pin map; its circuit, assembly and test results are in
> [`../docs/Final_Report.pdf`](../docs/Final_Report.pdf). See the [main README](../README.md) for an overview.

ATmega32A @ 16 MHz (FARESPCB **Eta32** kit) + **MAR2808** 2.8" TFT (ILI9341, 8-bit bus, resistive touch) + **SIM800L**.
Bare-metal C, no Arduino. Builds to **30.3 KB flash (92 %)** and **1.2 KB static RAM (59 %)**.
The MCAL drivers and `utilities/` come from the assignment-1 driver set; everything else follows the same style.

## Folder layout

```
utilities/      STD_TYPES.h, Marocs.h (bit macros), MCU.h (register map),
                PGM.h (strings/tables in flash without <avr/io.h>)
MCAL/           assignment drivers: DIO, EXTI, ADC, UART, TIMER, WDT
                + new in the same style: EEPROM (internal), SLEEP
HAL/SYSTICK     1 ms tick on Timer0 (millis, delays, time-outs)
HAL/TFT         ILI9341 8-bit driver (TFT_*), graphics + 5x7 font (GFX_*)
HAL/TOUCH       4-wire resistive touch on the ADC, calibration, tap events
HAL/GSM         SIM800L: line parser, event queue (RING/SMS/...), AT commands
HAL/BUTTON      Kit SW1..SW4 (keypad in DIRECT mode)
Main/           main.c: start-up, modem bring-up, main loop
APP/            screen manager (ui_core), widgets, multi-tap input, power,
                EEPROM phonebook/settings (storage), screens scr_*.c
tests/          stand-alone driver tests: test_tft, test_touch, test_gsm,
                test_call, test_ntra, test_uart (MCU <-> modem serial link)
sim/            PC simulator that renders the real UI code to PNG (docs only)
docs/           wiring.png, screens/*.png
```

Each driver = `X_interface.h` (API) + `X_config.h` (pins/settings) + `X_private.h` (internals) + `X_program.c`
(the assignment's DIO, EXTI and ADC keep their own file names: `DIO.h/.c`, `EXTI_INT.h/EXTI_PRG.c`, `ADC_int.h/ADC.c`).
Includes use relative paths (`"../../utilities/STD_TYPES.h"`), so the project also builds in Eclipse / Atmel Studio
without include settings. Code style: `MODULE_u8Verb` / `MODULE_voidVerb`, `Copy_` arguments, `local_` variables,
tabs, Allman braces (`.clang-format` in the root).

## Build & flash (VS Code + Makefile, USBasp)

Install: `avr-gcc`, `avr-libc`, `avrdude`, `make` (Windows: WinAVR / Microchip AVR toolchain + `make`).

```
make                # build build/phone.hex
make fuses          # ONCE: external 16 MHz crystal, JTAG off, BOD 4.0 V, EESAVE
make flash          # program with USBasp
make test_tft       # driver tests -> build/test_*.hex (flash the printed avrdude line)
make test_touch
make test_gsm
make test_uart      # serial-link check: sends AT at 5 baud rates, shows the bytes and a verdict
```

> ⚠ Programming over ICSP **erases the Eta32 UART bootloader**. FARESPCB can supply it again if you ever want Eta Burner back.
> Fuses: LFUSE `0x3F`, HFUSE `0xC1`. JTAG is also disabled in software at start-up (`DIO_vDisableJTAG`).

## Kit DIP switches / jumpers

| Set **OFF** | Why |
|---|---|
| I2C (RTC/EEPROM), Buzzer, Relay 1 | PORTC is the TFT data bus |
| VR2/LM35, LCD 4x20, 7-segment, Green & Blue LEDs, Relay 2 | PA1–PA5 are TFT control lines |
| VR1 / LDR | PA0 reads the battery voltage (battery build) (turn VR1 **ON** instead to *simulate* the battery with the pot) |
| USB-serial (CH340), RS232, RS485 | PD0/PD1 belong to the SIM800L |
| IR receiver | PD2 = SIM RI |
| Keypad **MODE jumper → DIRECT** | SW1 Home · SW2 Back/End call · SW3 Vol − · SW4 Vol + |

## Wiring (see docs/wiring.png)

| From | To | Notes |
|---|---|---|
| LCD_D0…D7 | PC0…PC7 | D0 = touch X+, D1 = touch Y− |
| LCD_CS / RS / WR / RD / RST | PA1 / PA2 / PA3 / PA4 / PA5 | CS = touch Y+ (ADC1), RS = touch X− (ADC2) |
| LCD 5V, GND | kit 5V, GND | 3V3 and SD pins unused |
| SIM TXD | 1N4148 (cathode at TXD) → PD0, 10 kΩ PD0 → 5V | 2.8 V → 5 V (a 74HCT125 also works; **not** 74HC125) |
| SIM RI | 1N4148 (cathode at RI) → PD2, 10 kΩ PD2 → 5V | |
| PD1 | 10 kΩ → SIM RXD, and 15 kΩ from RXD to GND | 5 V → 3.0 V |
| PD4 | 10 kΩ → 2N2222 base (any small NPN: BC547, 2N2222, 2N3904); collector → SIM RST; emitter → GND | PD4 high = reset |
| SIM +5V | kit 5V pin (kit fed by a 5V 2A phone charger on USB-B); later MT3608 set to 5.0 V | **2200 µF** + 100 nF at the SIM +5V pin |
| SIM GND | kit GND | grounds must be common |
| Electret mic | + leg → SIM MIC, case leg → GND | optional 33 pF across the pins |
| SIM SPK | 1 µF → PAM8403 L-IN, PAM input GND → GND | PAM VCC from the same +5V |

SIM board = **ESP-800L** (8 pins, 2×4). Top view, can facing you, pins at the bottom:
row next to the can `GND RST SPK RXD`, row at the board edge `TXD RI MIC +5V` (square pad = TXD).
See `docs/sim800l_circuit_diagram_esp800l.png` and `docs/wiring_diagram_esp800l.png`.

Power: the module pulls 2 A peaks. A PC USB port is not enough — use a 5V 2A charger on the kit's USB-B
(don't let the USBasp power the kit at the same time). Kit VCC must stay above ~4.6 V during calls
(brown-out reset is at 4.0 V). For the battery build: 18650 → TP4056 → MT3608 at **5.0 V** (set it before connecting).

## Bring-up order

1. `make fuses`, then `make test_tft` → expect **ID 0x9341** and colour bars.
   Mirrored picture → change `TFT_MADCTL_VALUE` in `HAL/TFT/TFT_config.h`.
2. `make test_touch` → raw X must change left↔right, raw Y up↕down.
   If not, fix the four pins in `HAL/TOUCH/TOUCH_config.h` (check with a multimeter, power off: a few hundred Ω between X+/X− and Y+/Y−).
3. Power the kit from the 5V 2A charger, `make test_gsm` → AT / SIM / network OK, call the SIM to see RING.
4. `make flash` (full phone). First boot runs the 3-point touch calibration (stored in EEPROM).

## Firmware notes

- Cooperative main loop, no RTOS: modem lines are parsed continuously; touch and buttons every 20 ms; UI tick every 1 s; signal/battery every 10 s, time/operator every 30 s.
- UART 19200 baud (SIM800L auto-baud), 128-byte interrupt RX buffer (`UART_u8EnableRxBuffer`).
- Watchdog 2.1 s: fed by the main loop, by every SYSTICK delay and while waiting for the modem;
  switched off during power-down (it would reset the phone while it sleeps).
- Unsolicited modem messages (RING, +CLIP, +CMTI, NO CARRIER, BUSY, NO ANSWER, MO RING, MO CONNECTED) become events; AT commands block with time-outs but keep parsing.
- No frame buffer (2 KB RAM): everything is drawn straight to the ILI9341 RAM; fonts/strings/tables in flash (`PROGMEM`).
- EEPROM: settings, touch calibration, 20 contacts × 32 bytes. `EESAVE` keeps them when re-flashing.
- Text entry: multi-tap 12-key pad. `*` = mode (Abc / abc / ABC / 123), `#` = delete, `0` = space. Dialer: `**` → `+`.

## Power management (APP/power.c, MCAL/SLEEP, MCAL/WDT)
- Awake: the CPU sleeps in IDLE between main-loop passes (woken by the 1 ms tick or UART).
- After 30 s without touch/button (and no call): screen filled black (the backlight is wired on), display Sleep In, modem sleep (if DTR wired),
  CPU POWER-DOWN. Wakes on the modem RING line (incoming call or SMS, INT0 low level) or SW4 (PD3/INT1).
- Touch cannot wake the CPU (touch pins are not interrupt pins) - press SW4.
- Options: `TFT_PWR_ENABLED` (TFT_config.h) cuts the LCD supply through a P-MOSFET on PB0 (PCB),
  `GSM_USE_DTR_SLEEP` (GSM_config.h) needs PB1 -> 10k -> DTR, 15k DTR -> GND.
