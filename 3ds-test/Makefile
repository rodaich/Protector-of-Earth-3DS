.SUFFIXES:
.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM is unset. Install devkitPro/devkitARM.")
endif

include $(DEVKITARM)/3ds_rules

TARGET := ben10_3ds_game
BUILD := build
SOURCES := source
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -g -Wall -Wextra -O2 -mword-relocations -ffunction-sections $(ARCH) -D__3DS__
CFLAGS += -I$(DEVKITPRO)/libctru/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH)
LIBS := -lcitro3d -lctru -lm
LIBPATH := -L$(DEVKITPRO)/libctru/lib

PICAFILES := $(notdir $(wildcard $(SOURCES)/*.v.pica))
SHBINFILES := $(PICAFILES:.v.pica=.shbin)
OFILES := $(BUILD)/main.o $(addprefix $(BUILD)/,$(SHBINFILES:.shbin=.shbin.o))

.PHONY: all clean
all: $(TARGET).3dsx

$(BUILD):
	mkdir -p $@

$(BUILD)/main.o: $(SOURCES)/main.c $(BUILD)/ben10_vshader_shbin.h | $(BUILD)
	$(CC) $(CFLAGS) -I$(BUILD) -c $< -o $@

$(BUILD)/ben10.v.shbin: $(SOURCES)/ben10.v.pica | $(BUILD)
	picasso -o $@ $<

$(BUILD)/ben10_vshader_shbin.h: $(BUILD)/ben10.v.shbin
	$(bin2o)

$(BUILD)/ben10.v.shbin.o: $(BUILD)/ben10.v.shbin
	$(bin2o)

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $^ $(LIBPATH) $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	3dsxtool $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx
