CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy

CFLAGS  := -mcpu=arm7tdmi -mtune=arm7tdmi -O2 -Wall
LDFLAGS := -specs=gba.specs

TARGET  := tf2_demake
SRC := source/main.c source/menu_bgs.c 

all: $(TARGET).gba

$(TARGET).elf: $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@

$(TARGET).gba: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -f $(TARGET).elf $(TARGET).gba

