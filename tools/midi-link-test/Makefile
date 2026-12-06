.DEFAULT_GOAL := all
DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CTRULIB ?= $(DEVKITPRO)/libctru
CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
HOSTCC ?= gcc
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := $(ARCH) -std=gnu11 -O2 -Wall -Wextra -mword-relocations -ffunction-sections -fdata-sections -D__3DS__
.PHONY: all clean host-check
all: build/midi-link-test.3dsx
build:
	mkdir -p build
build/midi-link-test.elf: main.c probe.c probe.h | build
	$(CC) $(CFLAGS) -I$(CTRULIB)/include main.c probe.c $(ARCH) -specs=3dsx.specs -L$(CTRULIB)/lib -Wl,--gc-sections -lctru -lm -o $@
build/midi-link-test.3dsx: build/midi-link-test.elf
	$(DEVKITPRO)/tools/bin/3dsxtool $< $@
host-check: | build
	$(HOSTCC) -std=c11 -O2 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all probe.c test.c -lm -o build/probe-test
	build/probe-test build
clean:
	rm -rf build
