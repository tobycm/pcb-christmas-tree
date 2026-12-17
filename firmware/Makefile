TARGET := christmas_tree
TARGET_MCU := CH32V203
TARGET_MCU_PACKAGE := CH32V203F8U6

CH32FUN := ch32fun/ch32fun
BUILD_DIR := out
LINKER_SCRIPT := $(BUILD_DIR)/ch32v203.ld
EXTRA_CFLAGS := -Iinclude

# Default target must come before include
.PHONY : all flash clean compiledb
all : $(BUILD_DIR)/$(TARGET).bin

include $(CH32FUN)/ch32fun.mk

SRCS := $(SYSTEM_C) $(wildcard src/*.c)
ELF  := $(BUILD_DIR)/$(TARGET).elf
BIN  := $(BUILD_DIR)/$(TARGET).bin
HEX  := $(BUILD_DIR)/$(TARGET).hex
LST  := $(BUILD_DIR)/$(TARGET).lst
MAP  := $(BUILD_DIR)/$(TARGET).map

COMMA := ,
LDFLAGS := $(filter-out -Wl$(COMMA)-Map=%,$(LDFLAGS)) -Wl,-Map=$(MAP)

$(BUILD_DIR) :
	mkdir -p $(BUILD_DIR)

$(LINKER_SCRIPT) : | $(BUILD_DIR)
	$(PREFIX)-gcc -E -P -x c -DTARGET_MCU=$(TARGET_MCU) -DMCU_PACKAGE=$(MCU_PACKAGE) -DTARGET_MCU_LD=$(TARGET_MCU_LD) -DTARGET_MCU_MEMORY_SPLIT=$(TARGET_MCU_MEMORY_SPLIT) $(CH32FUN)/ch32fun.ld > $@

$(ELF) : $(SRCS) $(LINKER_SCRIPT) | $(BUILD_DIR)
	$(PREFIX)-gcc -o $@ $(SRCS) $(CFLAGS) $(LDFLAGS)

$(BIN) : $(ELF)
	$(PREFIX)-objdump -S $< > $(LST)
	$(PREFIX)-objcopy -R .storage -O binary $< $(BIN)
	$(PREFIX)-objcopy -O ihex $< $(HEX)

flash : $(BIN) $(MINICHLINK)/minichlink
	$(MINICHLINK)/minichlink -w $(BIN) $(WRITE_SECTION) -b

clean :
	rm -rf $(BUILD_DIR)

compiledb :
	$(MAKE) clean
	mkdir -p $(BUILD_DIR)
	bear --output $(BUILD_DIR)/compile_commands.json -- $(MAKE) all
