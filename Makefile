MCU ?= atmega32a
F_CPU ?= 16000000UL
BUILD_DIR ?= build
AVR_TOOLCHAIN_DIR ?= $(HOME)/.platformio/packages/toolchain-atmelavr/bin

AVR_GCC ?= $(shell command -v avr-gcc 2>/dev/null || printf '%s' '$(AVR_TOOLCHAIN_DIR)/avr-gcc')
AVR_OBJCOPY ?= $(shell command -v avr-objcopy 2>/dev/null || printf '%s' '$(AVR_TOOLCHAIN_DIR)/avr-objcopy')
AVR_SIZE ?= $(shell command -v avr-size 2>/dev/null || printf '%s' '$(AVR_TOOLCHAIN_DIR)/avr-size')

CPPFLAGS := -Iinclude -DF_CPU=$(F_CPU)
CFLAGS := -Os -fno-lto -std=gnu11 -Wall \
	-ffunction-sections -fdata-sections \
	-fshort-enums -funsigned-char -funsigned-bitfields
LDFLAGS := -Wl,--gc-sections -Wl,-T,vostok_apps.ld

SOURCES := $(wildcard src/*.c)
OBJ_DIR := $(BUILD_DIR)/$(MCU)
OBJECTS := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)
ELF := $(OBJ_DIR)/firmware.elf
HEX := $(OBJ_DIR)/firmware.hex

.PHONY: all size matrix clean help check-toolchain \
	atmega16 atmega32a atmega328p atmega1284p atmega2560

all: check-toolchain $(HEX) size

$(OBJ_DIR)/%.o: src/%.c
	@mkdir -p $(@D)
	$(AVR_GCC) -mmcu=$(MCU) $(CPPFLAGS) $(CFLAGS) -MMD -MP \
		-MF $(@:.o=.d) -c $< -o $@

$(ELF): $(OBJECTS) vostok_apps.ld
	$(AVR_GCC) -mmcu=$(MCU) $(OBJECTS) $(LDFLAGS) -o $@

$(HEX): $(ELF)
	$(AVR_OBJCOPY) -O ihex -R .eeprom $< $@

size: $(ELF)
	$(AVR_SIZE) -C --mcu=$(MCU) $<

check-toolchain:
	@test -x "$(AVR_GCC)" || { echo "avr-gcc not found; set AVR_GCC or AVR_TOOLCHAIN_DIR"; exit 1; }
	@test -x "$(AVR_OBJCOPY)" || { echo "avr-objcopy not found; set AVR_OBJCOPY or AVR_TOOLCHAIN_DIR"; exit 1; }
	@test -x "$(AVR_SIZE)" || { echo "avr-size not found; set AVR_SIZE or AVR_TOOLCHAIN_DIR"; exit 1; }

matrix:
	@set -e; for target in atmega16 atmega32a atmega328p atmega1284p atmega2560; do \
		$(MAKE) --no-print-directory MCU=$$target all; \
	done

atmega16:
	$(MAKE) MCU=atmega16 all

atmega32a:
	$(MAKE) MCU=atmega32a all

atmega328p:
	$(MAKE) MCU=atmega328p all

atmega1284p:
	$(MAKE) MCU=atmega1284p all

atmega2560:
	$(MAKE) MCU=atmega2560 all

clean:
	rm -rf $(BUILD_DIR)

help:
	@echo "make [MCU=atmega32a|atmega16|atmega328p|atmega1284p|atmega2560]"
	@echo "make matrix   Build all supported MCUs"
	@echo "make clean    Remove generated build outputs"

-include $(DEPS)
