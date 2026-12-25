ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>/devkitARM")
endif

include $(DEVKITARM)/gba_rules

TARGET    := tf2_demake
BUILD     := build
SOURCES   := source
INCLUDES  := include

export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
OFILES := $(CFILES:.c=.o)

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) -I$(CURDIR)/$(BUILD)
export CFLAGS := -g -Wall -O2 -mthumb -mthumb-interwork
export LDFLAGS := -specs=gba.specs -mthumb -mthumb-interwork

.PHONY: all clean

all: $(BUILD) $(TARGET).gba

$(TARGET).gba: $(BUILD)/$(TARGET).elf
	@arm-none-eabi-objcopy -O binary $< $@
	@gbafix $@

$(BUILD)/$(TARGET).elf: $(OFILES)
	@arm-none-eabi-gcc $(LDFLAGS) $(addprefix $(BUILD)/,$(OFILES)) -o $@

%.o: %.c
	@arm-none-eabi-gcc $(CFLAGS) $(INCLUDE) -c $< -o $(BUILD)/$@

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	@rm -rf $(BUILD) $(TARGET).gba
