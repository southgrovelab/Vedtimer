# Vedtimer – STM32L010C6T6
#
#   make            bygg build/vedtimer.hex
#   make TEST=1     testläge: sekunder i stället för minuter
#   make DEBUG=1    debugger fungerar även i Stop-läge (drar mer ström)
#   make clean      ta bort byggfiler

TARGET  = vedtimer
BUILD   = build

PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

SRCS_C  = src/main.c cmsis/device/system_stm32l0xx.c
SRCS_S  = cmsis/device/startup_stm32l010x6.s
LDSCRIPT = stm32l010c6.ld

MCU     = -mcpu=cortex-m0plus -mthumb
DEFS    = -DSTM32L010x6
INCS    = -Isrc -Icmsis/device -Icmsis/core

ifeq ($(TEST),1)
DEFS   += -DTEST_MODE=1
endif
ifeq ($(DEBUG),1)
DEFS   += -DDEBUG_IN_STOP=1
endif

CFLAGS  = $(MCU) $(DEFS) $(INCS) -Os -g3 -std=c11 -Wall -Wextra \
          -ffunction-sections -fdata-sections
ASFLAGS = $(MCU)
LDFLAGS = $(MCU) -T$(LDSCRIPT) -nostdlib \
          -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage

OBJS = $(addprefix $(BUILD)/,$(notdir $(SRCS_C:.c=.o)) $(notdir $(SRCS_S:.s=.o)))
vpath %.c $(sort $(dir $(SRCS_C)))
vpath %.s $(sort $(dir $(SRCS_S)))

all: $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: %.c src/config.h Makefile | $(BUILD)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD)/%.o: %.s Makefile | $(BUILD)
	$(CC) -c $(ASFLAGS) $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	$(CC) $(OBJS) $(LDFLAGS) -lgcc -o $@
	$(SIZE) $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
