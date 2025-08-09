TARGET        := kernel
BUILD_DIR     := build
SRC_DIR       := src
INC_DIR       := include

# Cross toolchain (override on cmdline if needed)
CROSS         ?= aarch64-none-elf-
CC            := $(CROSS)gcc
LD            := $(CROSS)ld
OBJCOPY       := $(CROSS)objcopy
OBJDUMP       := $(CROSS)objdump

CFLAGS_COMMON := -Wall -Wextra -Werror -O2 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nostartfiles -mgeneral-regs-only -I$(INC_DIR)
LDFLAGS       := -T linker.ld -nostdlib

SRC_ASM := \
  $(SRC_DIR)/start.S

SRC_C := \
  $(SRC_DIR)/hypervisor.c \
  $(SRC_DIR)/guest.c \
  $(SRC_DIR)/uart.c

OBJ := $(patsubst $(SRC_DIR)/%.S,$(BUILD_DIR)/%.o,$(SRC_ASM)) \
       $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRC_C))

# Add additional assembly sources
SRC_ASM_EXTRA := $(SRC_DIR)/el2_vectors.S
OBJ += $(patsubst $(SRC_DIR)/%.S,$(BUILD_DIR)/%.o,$(SRC_ASM_EXTRA))

all: $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.S | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: linker.ld $(OBJ)
	$(LD) $(LDFLAGS) -o $@ $(OBJ)

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	@echo Built $@

dump: $(BUILD_DIR)/$(TARGET).elf
	$(OBJDUMP) -d $< | less

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean dump


