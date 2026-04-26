# Makefile for GD32F103TBU6 Template Project
#
# Build:  make
# Clean:  make clean

# Target device
DEVICE = GD32F103_MD
CPU = cortex-m3
PREFIX = arm-none-eabi-

# Directories
PROJECT_ROOT = .
CORE_SRC = $(PROJECT_ROOT)/Core/Src
ENCODER_SRC = $(PROJECT_ROOT)/Core/Encoder/Src
MODULATION_SRC = $(PROJECT_ROOT)/Core/Modulation/Src
DRIVERS_SRC = $(PROJECT_ROOT)/Drivers
BUILD_DIR = $(PROJECT_ROOT)/build
OBJ_DIR = $(BUILD_DIR)

# Include paths
INC = -I$(PROJECT_ROOT)/Core/Inc \
       -I$(PROJECT_ROOT)/Core/Encoder/Inc \
       -I$(PROJECT_ROOT)/Core/Modulation/Inc \
       -I$(DRIVERS_SRC)/CMSIS \
       -I$(DRIVERS_SRC)/CMSIS/GD/GD32F10x/GD32F10x/Include \
       -I$(DRIVERS_SRC)/GD32F10x_standard_peripheral/Include

# Flags
CFLAGS = -mcpu=$(CPU) -mthumb -mfloat-abi=soft -ffreestanding -fno-builtin \
         -Wall -O0 -g $(INC) -D$(DEVICE) -DGD32F10X_MD -std=gnu99 -fno-exceptions \
         -Wno-unused-function
AFLAGS = -mcpu=$(CPU) -mthumb -mfloat-abi=soft -g $(INC) -D$(DEVICE)
LDFLAGS = -mcpu=$(CPU) -mthumb -mfloat-abi=soft \
          -specs=nosys.specs -lc -lm -lnosys \
          -Wl,-Map=$(BUILD_DIR)/gd32f103_template.map \
          -T$(DRIVERS_SRC)/CMSIS/GD/GD32F10x/GD32F10x/Source/GD32F103xB.ld

# Tools
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
LD = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE = $(PREFIX)size

# Source files
STARTUP = $(CORE_SRC)/startup_gd32f10x_gcc.s
SYSTEM = $(CORE_SRC)/system_gd32f10x.c
CORE_CSRCS = $(wildcard $(CORE_SRC)/*.c)
CORE_CSRCS := $(filter-out $(SYSTEM),$(CORE_CSRCS))
ENCODER_CSRCS = $(wildcard $(ENCODER_SRC)/*.c)
MODULATION_CSRCS = $(wildcard $(MODULATION_SRC)/*.c)
DRIVER_CSRCS = $(wildcard $(DRIVERS_SRC)/GD32F10x_standard_peripheral/Source/*.c)

# Object files
OBJS = $(patsubst $(CORE_SRC)/%.s,$(OBJ_DIR)/%.o,$(STARTUP)) \
        $(patsubst $(CORE_SRC)/%.c,$(OBJ_DIR)/%.o,$(CORE_CSRCS)) \
        $(patsubst $(ENCODER_SRC)/%.c,$(OBJ_DIR)/%.o,$(ENCODER_CSRCS)) \
        $(patsubst $(MODULATION_SRC)/%.c,$(OBJ_DIR)/%.o,$(MODULATION_CSRCS)) \
        $(patsubst $(DRIVERS_SRC)/GD32F10x_standard_peripheral/Source/%.c,$(OBJ_DIR)/%.o,$(DRIVER_CSRCS)) \
        $(OBJ_DIR)/system_gd32f10x.o

TARGET = $(BUILD_DIR)/gd32f103_template.elf

.PHONY: all clean

all: $(TARGET)
	@echo ""
	@echo "Build complete!"
	@echo "ELF:   $(TARGET)"
	@$(SIZE) $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking: $@"
	@mkdir -p $(BUILD_DIR)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	$(OBJCOPY) -O ihex $@ $(BUILD_DIR)/gd32f103_template.hex
	$(OBJCOPY) -O binary $@ $(BUILD_DIR)/gd32f103_template.bin

$(OBJ_DIR)/%.o: $(CORE_SRC)/%.s
	@echo "Assembling: $<"
	@mkdir -p $(BUILD_DIR)
	$(AS) $(AFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(CORE_SRC)/%.c
	@echo "Compiling: $<"
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(ENCODER_SRC)/%.c
	@echo "Compiling: $<"
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(MODULATION_SRC)/%.c
	@echo "Compiling: $<"
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(DRIVERS_SRC)/GD32F10x_standard_peripheral/Source/%.c
	@echo "Compiling: $<"
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/system_gd32f10x.o: $(SYSTEM)
	@echo "Compiling: $<"
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

help:
	@echo "GD32F103TBU6 Template Project"
	@echo "  make all   - Build project"
	@echo "  make clean - Clean build"
