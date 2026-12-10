.DEFAULT_GOAL := all
DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CTRULIB ?= $(DEVKITPRO)/libctru
CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
PACK := $(DEVKITPRO)/tools/bin/3dsxtool
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := $(ARCH) -std=gnu11 -O2 -Wall -Wextra -mword-relocations -ffunction-sections -fdata-sections -D__3DS__
CPPFLAGS := -Iinclude -I$(CTRULIB)/include
LDFLAGS := $(ARCH) -specs=3dsx.specs -L$(CTRULIB)/lib -Wl,--gc-sections,-Map,build/pocket-studio.map
.PHONY: all clean check-sdk
all: pocket-studio-test06.3dsx
check-sdk:
	@test -x "$(CC)" || (echo 'Install devkitPro 3DS Development first.' >&2; exit 1)
	@test -x "$(PACK)" || (echo '3dsxtool missing; install 3ds-dev.' >&2; exit 1)
build:
	mkdir -p build
build/%.o: source/%.c $(wildcard include/*.h) | build check-sdk
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
build/pocket-studio.elf: build/main.o build/studio.o build/ui.o build/random.o
	$(CC) $(LDFLAGS) $^ -lctru -lm -o $@
pocket-studio-test06.3dsx: build/pocket-studio.elf
	$(PACK) $< $@
clean:
	rm -rf build pocket-studio-test06.3dsx
