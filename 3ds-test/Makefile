.SUFFIXES:
.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM is unset. Install devkitPro/devkitARM.")
endif

include $(DEVKITARM)/3ds_rules

TARGET := ben10_3ds_test
BUILD := build
SOURCES := source
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -g -Wall -Wextra -O2 -mword-relocations -ffunction-sections $(ARCH) -D__3DS__
LDFLAGS := -specs=3dsx.specs -g $(ARCH)
LIBS := -lctru
INCLUDE := -I$(DEVKITPRO)/libctru/include
LIBPATH := -L$(DEVKITPRO)/libctru/lib

.PHONY: all clean
all: $(TARGET).3dsx

$(BUILD):
	mkdir -p $@

$(BUILD)/main.o: $(SOURCES)/main.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

$(TARGET).elf: $(BUILD)/main.o
	$(CC) $(LDFLAGS) $^ $(LIBPATH) $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	3dsxtool $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx
