# Flashing the phone (USBasp + avrdude)

The ready-to-flash firmware is in [`prebuilt/`](../prebuilt):

| File | What it is |
|---|---|
| `AVR_GSM_Phone.hex` | The full phone firmware (built from `firmware/` with `make`) |
| `uart_link_test.hex` | Serial-link test: sends `AT` to the SIM800L at 5 baud rates and shows the reply (built with `make test_uart`) |

## Hardware before every upload

- Phone switched **off** and the battery disconnected.
- USBasp jumper on **5 V**, so the programmer powers the ATmega32A. Never with the battery connected at the same time.
- SIM800L and PAM8403 unplugged (the screen can stay on; unplug it if the upload fails).
- USBasp cable to the 10-pin ISP header **J2**: MOSI 1, VCC 2, GND 4, RESET 5, SCK 7, MISO 9.

## Option A: VS Code tasks (Windows)

1. Install [PlatformIO](https://platformio.org/) in VS Code once, so that avrdude is at
   `%USERPROFILE%\.platformio\packages\tool-avrdude\`. If yours is elsewhere, edit `AVRDUDE` / `AVRCONF`
   in [`.vscode/tasks.json`](../.vscode/tasks.json).
2. If the USBasp is not found, install its driver with [Zadig](https://zadig.akeo.ie/) (libusb-win32).
3. Open the repository folder in VS Code, then **Terminal → Run Task…**:

| Task | When | Expect |
|---|---|---|
| 1. Check connection (slow, safe) | Always first | Reads back the fuses, no error |
| 2. Write fuses (FIRST TIME ONLY) | Once per new chip; asks YES/NO | Reads back `0x3f` and `0xc1` |
| 3. Upload code (every time) | `Ctrl+Shift+B` also runs it | Ends with `verified` / `done` |
| 4. Verify code on the chip | Optional | `verified` |

## Option B: command line (any OS)

```bash
# once per new chip: external 16 MHz crystal, BOD 4.0 V, JTAG off, EEPROM kept on re-flash
avrdude -c usbasp -p m32 -B 32 -U lfuse:w:0x3F:m -U hfuse:w:0xC1:m

# every upload
avrdude -c usbasp -p m32 -B 4 -U flash:w:prebuilt/AVR_GSM_Phone.hex:i
```

Or build and flash from source with `make fuses` and `make flash` in [`firmware/`](../firmware).

## If the connection check fails

Check the cable direction (pin 1), the 5 V jumper and the chip's notch, then unplug the screen and try again.
A new ATmega32A runs at 1 MHz from the factory (fuses `0xE1` / `0x99`), so use the slow `-B 32` clock until the fuses are written.
