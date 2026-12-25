# Touch-Screen GSM Mobile Phone on the AVR ATmega32A

A working, battery-powered mobile phone built around an 8-bit **ATmega32A** microcontroller.
It places and receives voice calls, sends and reads SMS, and is driven entirely from a 2.8-inch
resistive touch screen. All firmware is **bare-metal C written at register level**: no Arduino, no RTOS, no display or touch libraries.

**Course:** ECE5206 Embedded Systems, Arab Academy for Science, Technology and Maritime Transport (AAST), College of Engineering and Technology, Computer Engineering Department
**Supervisor:** Dr. Amr Fahmy
**Team:** Mahmoud Hany Sharaby (231017889) · Malek Ahmed Mohamed (221007608)

<p align="center">
  <img src="images/finished_phone.jpg" alt="The finished phone in its laser-cut acrylic case" height="420">
  &nbsp;&nbsp;
  <img src="images/ui_screens.png" alt="Six of the sixteen user-interface screens" height="420">
</p>

## Contents

- [Features](#features)
- [Hardware](#hardware)
- [System design](#system-design)
- [Repository layout](#repository-layout)
- [Build and flash](#build-and-flash)
- [From prototype to PCB](#from-prototype-to-pcb)
- [Results](#results)
- [Problems we solved](#problems-we-solved)
- [Documents](#documents)

## Features

- **Calls:** touch dial pad, incoming-call screen with caller ID, answer / reject / hang up, in-call volume, mute and DTMF tones
- **SMS:** inbox, read, compose with a multi-tap 12-key pad, and send; Arabic messages decoded from UCS2 and drawn right-to-left
- **Contacts:** 20-entry phonebook stored in EEPROM
- **Status bar:** signal bars, battery level, network time, operator name and unread-SMS count
- **Settings:** speaker, ringer and microphone levels, touch recalibration, and an About page with the IMEI
- **Power saving:** after 30 s idle the screen is blanked and the MCU enters power-down; it wakes on an incoming call or SMS (the modem's RING line) or the WAKE key
- **Reliability:** 2.1 s watchdog, brown-out reset at 4.0 V, and timeouts on every modem command

## Hardware

| Part | Role |
|---|---|
| ATmega32A-PU (DIP-40, 16 MHz crystal) | Main controller: 32 KB flash, 2 KB RAM, 1 KB EEPROM |
| SIM800L module (red mini board) | Quad-band GSM modem for voice and SMS, UART at 19,200 baud |
| MAR2808 2.8" TFT (ILI9341, 240 × 320) | Display on an 8-bit parallel bus (PORTC), with a 4-wire resistive touch panel read by the ADC |
| PAM8403 + 8 Ω speaker, electret microphone | Call and ringtone audio |
| 2 × 18650 cells in parallel, TP4056 charger, MT3608 boost (5 V) | Battery, USB charging and the 5 V rail; the modem runs straight from the battery |
| Custom PCB rev B (132 × 118 mm) + laser-cut acrylic case | Final build |

The full pin map, level shifting (5 V ↔ 2.8 V with resistor dividers and diodes) and power design are in Section 3 of the [final report](docs/Final_Report.pdf).

## System design

<p align="center"><img src="images/block_diagram.png" alt="System block diagram showing power and signal paths" width="720"></p>

The firmware has three layers:

| Layer | Modules |
|---|---|
| `APP` | Screen manager (16 screens), widgets, multi-tap text input, phonebook and settings in EEPROM, power manager |
| `HAL` | ILI9341 driver and graphics with a 5×7 font and Arabic glyphs, resistive touch, SIM800L driver (line parser, event queue, AT commands), buttons, 1 ms system tick |
| `MCAL` | DIO, UART (128-byte interrupt receive buffer), ADC, EXTI, TIMER, WDT, EEPROM, SLEEP |

A cooperative main loop replaces an RTOS. Modem lines are parsed on every pass, touch and buttons are read every 20 ms, the clock updates every second, and signal and battery are refreshed every 10 s. There is no frame buffer (the chip has only 2 KB of RAM), so everything is drawn straight into the display's memory, and all fonts, strings and tables live in flash.

## Repository layout

```
.
├── README.md                 this file
├── docs/
│   ├── Final_Report.pdf      final project report (also .docx)
│   ├── Project_Proposal.pdf  approved project proposal (also .docx)
│   └── FLASHING.md           how to program the phone with a USBasp
├── firmware/                 full source code (avr-gcc + Makefile)
│   ├── Main/                 main.c: start-up, modem bring-up, main loop
│   ├── APP/                  screens, widgets, text input, storage, power
│   ├── HAL/                  TFT, TOUCH, GSM, BUTTON, SYSTICK
│   ├── MCAL/                 DIO, UART, ADC, EXTI, TIMER, WDT, EEPROM, SLEEP
│   ├── utilities/            STD_TYPES.h, bit macros, register map, flash strings
│   ├── tests/                stand-alone test programs for each driver
│   ├── sim/                  PC simulator that renders the real UI code to PNG
│   ├── docs/                 wiring diagrams and screenshots of every screen
│   ├── Makefile
│   ├── README.md             firmware details and prototype wiring
│   └── CHANGES.md            changes and bug fixes to the course drivers
├── prebuilt/                 ready-to-flash .hex files
├── images/                   photos used in this README
└── .vscode/tasks.json        one-click upload tasks for VS Code on Windows
```

## Build and flash

**Build** (needs `avr-gcc`, `avr-libc` and `make`):

```bash
cd firmware
make              # -> build/phone.hex   (30,262 bytes flash, 1,201 bytes RAM)
make test_uart    # driver tests: test_tft, test_touch, test_gsm, test_call, test_ntra, test_uart
```

**Flash** with a USBasp on the 10-pin ISP header:

```bash
make fuses        # once per new chip: LFUSE 0x3F, HFUSE 0xC1
make flash
```

No toolchain? Flash [`prebuilt/AVR_GSM_Phone.hex`](prebuilt/AVR_GSM_Phone.hex) directly. [`docs/FLASHING.md`](docs/FLASHING.md) covers the wiring, the VS Code tasks and plain avrdude commands.
On the first start the phone runs a 3-point touch calibration and stores it in EEPROM.

## From prototype to PCB

The project was built in two stages. Every driver was first proven on the course's **Eta32 development kit** with modules on a breadboard, then the same firmware moved onto a **custom PCB**.

<p align="center">
  <img src="images/prototype_stage1.jpg" alt="Stage 1 prototype on the Eta32 kit" height="300">
  &nbsp;
  <img src="images/pcb_revB_bare.jpg" alt="Bare rev B PCB, solder side" height="300">
  &nbsp;
  <img src="images/pcb_assembly.jpg" alt="PCB assembly in progress" height="300">
</p>

| | Stage 1: prototype | Stage 2: PCB rev B |
|---|---|---|
| MCU board | Eta32 kit | ATmega32A in a DIP-40 socket on the custom board |
| Power | 5 V 2 A charger | 2 × 18650 cells, TP4056 charger, MT3608 boost |
| Modem supply | 5 V pin of the module | Straight from the battery, 2200 µF at the modem |
| Wiring | Jumper wires | Two-layer board, 57 hand-soldered vias |
| Case | None | Laser-cut acrylic |

## Results

<p align="center">
  <img src="images/prototype_calls.jpg" alt="Home screen, outgoing call and incoming call with caller ID" height="260">
  &nbsp;
  <img src="images/prototype_sms.jpg" alt="SMS inbox and an SMS from the phone received on a smartphone" height="260">
</p>

| Function | Result |
|---|---|
| Modem link | The modem answers `AT` with `OK` at 19,200 baud |
| Start-up on battery | Modem, SIM and network checks pass, then the home screen appears |
| Incoming and outgoing calls | Caller ID shown; two-way audio through the microphone and the speaker |
| SMS | Sent and received on the prototype, including Arabic text |
| Touch | Dial pad and menus work after calibration |
| Sleep and wake | Screen off after 30 s; wakes on the WAKE key or an incoming call |
| Battery | Runs from the two 18650 cells; charges over USB |
| Resources | Flash 92.4 % (30,262 / 32,768 bytes), static RAM 58.6 % (1,201 / 2,048 bytes); builds with no warnings |

## Problems we solved

Sixteen problems came up between the first prototype and the finished PCB, and all were fixed. The main ones:

- **Supply sag:** the SIM800L draws 2 A bursts when it transmits. With the amplifier loud, the battery voltage sagged and the modem or the whole board reset. Fixed by lowering the amplifier gain, using thicker battery leads and setting the 5 V rail to 5.0–5.1 V.
- **"No modem" on the PCB:** the modem's receive line was open at a hand-soldered via. We found it with a purpose-built serial-link test ([`firmware/tests/test_uart.c`](firmware/tests/test_uart.c)) and a loopback check, then bridged it with a wire.
- **Mirrored, noisy screen:** a solder blob shorted display data line D7 to ground.
- **Dead touch after that fix:** a bad calibration from the faulty run was kept in EEPROM, so it was cleared and the panel recalibrated.
- **Firmware:** link-time optimisation removed the interrupt handlers, and we fixed ten bugs in the reused course drivers (see [`firmware/CHANGES.md`](firmware/CHANGES.md)).

The full problem log, with root causes, is in Section 5 of the [final report](docs/Final_Report.pdf).

## Documents

| Document | Formats |
|---|---|
| Final project report (30 pages): related work, design, AT-command and display-command tables, problem log, results | [PDF](docs/Final_Report.pdf) · [Word](docs/Final_Report.docx) |
| Project proposal | [PDF](docs/Project_Proposal.pdf) · [Word](docs/Project_Proposal.docx) |
| Firmware details and prototype wiring | [firmware/README.md](firmware/README.md) |
| Flashing guide | [docs/FLASHING.md](docs/FLASHING.md) |
