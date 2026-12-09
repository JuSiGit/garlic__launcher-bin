# garlic_launcher — payload GoldHEN (.bin)
# Construit avec le SDK Scene-Collective (variable PS4SDK fournie par l'image Docker).

PS4SDK ?= /lib/ps4-payload-sdk
LIBPS4 := $(PS4SDK)/libPS4

CC      := gcc
OBJCOPY := objcopy
ODIR    := build
SDIR    := source
IDIR    := $(LIBPS4)/include

TARGET  := garlic_launcher

CFLAGS  := -I$(IDIR) -Os -std=c11 -ffunction-sections -fdata-sections -fno-builtin \
           -nostartfiles -nostdlib -Wall -Wextra -masm=intel -march=btver2 \
           -mtune=btver2 -m64 -mabi=sysv -mcmodel=small -fpie -fPIC
LFLAGS  := -Os -L$(LIBPS4) -Xlinker -T $(LIBPS4)/linker.x -Wl,--build-id=none \
           -nostartfiles -nostdlib -pie

CFILES  := $(wildcard $(SDIR)/*.c)
OBJS    := $(patsubst $(SDIR)/%.c, $(ODIR)/%.o, $(CFILES))

all: $(TARGET).bin

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(TARGET).elf: $(ODIR) $(ODIR)/crt0.o $(OBJS)
	$(CC) $(ODIR)/crt0.o $(OBJS) -o $@ $(CFLAGS) $(LFLAGS) -lPS4

$(ODIR)/crt0.o: $(LIBPS4)/crt0.s
	$(CC) -c -o $@ $< $(CFLAGS)

$(ODIR)/%.o: $(SDIR)/%.c
	$(CC) -c -o $@ $< $(CFLAGS)

$(ODIR):
	@mkdir -p $@

clean:
	rm -rf $(ODIR) $(TARGET).elf $(TARGET).bin

.PHONY: all clean
