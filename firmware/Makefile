# =============================================================================
#  AVR GSM Phone - ATmega32A @ 16 MHz (FARESPCB Eta32 kit)
#  make            -> build build/phone.hex
#  make flash      -> program with USBasp (avrdude)
#  make fuses      -> set fuses: ext. crystal 16 MHz, JTAG off, BOD 4.0 V
#  make size       -> flash / RAM usage
#  make test_tft | test_touch | test_gsm | test_call | test_ntra | test_uart -> single-driver test programs
#  make clean
# =============================================================================
MCU      = atmega32a
F_CPU    = 16000000UL
TARGET   = phone
BUILD    = build

CC       = avr-gcc
OBJCOPY  = avr-objcopy
SIZE     = avr-size
AVRDUDE  = avrdude
PROG     = usbasp

SRC_DIRS = MCAL/DIO MCAL/UART MCAL/ADC MCAL/EXTI MCAL/TIMER MCAL/WDT MCAL/EEPROM MCAL/SLEEP \
           HAL/SYSTICK HAL/TFT HAL/TOUCH HAL/GSM HAL/BUTTON \
           APP Main

SRCS     = $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.c))
DRV_SRCS = $(foreach d,$(filter-out APP Main,$(SRC_DIRS)),$(wildcard $(d)/*.c))
OBJS     = $(patsubst %.c,$(BUILD)/%.o,$(SRCS))
# every #include uses a relative path ("../../utilities/STD_TYPES.h"), no -I needed
INCS     =

# -mcall-prologues / -mrelax / -flto save ~4 KB of flash
OPT      = -Os -mcall-prologues -mrelax -flto
CFLAGS   = -mmcu=$(MCU) -DF_CPU=$(F_CPU) $(OPT) -std=gnu99 -Wall -Wextra \
           -ffunction-sections -fdata-sections -fshort-enums $(INCS)
LDFLAGS  = -mmcu=$(MCU) $(OPT) -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map

# Fuses (ATmega32A):
#  LFUSE 0x3F : external crystal (CKSEL=1111, SUT=11), BOD enabled at 4.0 V
#  HFUSE 0xC1 : JTAG off, SPI programming on, CKOPT on (needed above 8 MHz),
#               EESAVE on (contacts survive re-flashing), no boot-reset
#  NOTE: flashing with USBasp erases the Eta32 UART bootloader.
LFUSE    = 0x3F
HFUSE    = 0xC1

all: $(BUILD)/$(TARGET).hex size

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: $(BUILD)/$(TARGET).elf
	$(SIZE) --format=avr --mcu=$(MCU) $<

flash: $(BUILD)/$(TARGET).hex
	$(AVRDUDE) -c $(PROG) -p m32 -U flash:w:$<:i

fuses:
	$(AVRDUDE) -c $(PROG) -p m32 -U lfuse:w:$(LFUSE):m -U hfuse:w:$(HFUSE):m

# ---- single-driver test programs (tests/test_*.c + drivers, no APP) ----
TESTS    = test_tft test_touch test_gsm test_ntra test_call test_uart
$(TESTS): test_%: tests/test_%.c $(DRV_SRCS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $(BUILD)/$@.elf
	$(OBJCOPY) -O ihex -R .eeprom $(BUILD)/$@.elf $(BUILD)/$@.hex
	$(SIZE) --format=avr --mcu=$(MCU) $(BUILD)/$@.elf | grep -E "Program|Data"
	@echo "flash with:  avrdude -c $(PROG) -p m32 -U flash:w:$(BUILD)/$@.hex:i"

clean:
	rm -rf $(BUILD)

.PHONY: all size flash fuses clean $(TESTS)
