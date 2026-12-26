# =============================================================================
# firmware/Makefile — LPC1765 固件构建（与 build.sh / build.ps1 规则一致）
# 用法：make / make clean / make size / make dump
# =============================================================================
TC ?= $(patsubst %/,%,$(dir $(shell command -v arm-none-eabi-gcc 2>/dev/null)))
ifeq ($(strip $(TC)),)
TC := C:/Program Files (x86)/Arm GNU Toolchain arm-none-eabi/14.2 rel1/bin
endif
CC      := $(TC)/arm-none-eabi-gcc
AS      := $(TC)/arm-none-eabi-gcc
OBJCOPY := $(TC)/arm-none-eabi-objcopy
OBJDUMP := $(TC)/arm-none-eabi-objdump
SIZE    := $(TC)/arm-none-eabi-size

COMMON_CFLAGS := $(strip $(file <compiler_flags.txt))
CFLAGS  := $(COMMON_CFLAGS)
ASFLAGS := $(COMMON_CFLAGS)
LDFLAGS := -T linker/lpc1765.ld -nostdlib

BUILD_DIR := build
OBJECTS   := $(BUILD_DIR)/obj/startup.o $(BUILD_DIR)/obj/data_image.o \
             $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(shell find src generated -name '*.c' | sort))
TARGET    := $(BUILD_DIR)/firmware

all: $(TARGET).elf $(TARGET).hex $(TARGET).bin

$(TARGET).elf: $(OBJECTS) linker/lpc1765.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) -lgcc -Wl,--gc-sections -Wl,-Map,$(TARGET).map

$(BUILD_DIR)/obj/startup.o: startup/startup_lpc1765.s
	mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -c -o $@ $<
$(BUILD_DIR)/obj/data_image.o: startup/data_image.s
	mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -c -o $@ $<
$(BUILD_DIR)/obj/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@
$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) --gap-fill 0xFF -O binary --only-section=.isr_vector --only-section=.crp --only-section=.text --only-section=.fw_image $< $@

size: $(TARGET).elf
	$(SIZE) $<
dump: $(TARGET).elf
	$(OBJDUMP) -D $< > $(TARGET).lst
clean:
	rm -rf $(BUILD_DIR)
.PHONY: all clean size dump
