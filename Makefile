# Adapted from the preserved Pocket Studio ARM build. 
.DEFAULT_GOAL := all
DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CTRULIB ?= $(DEVKITPRO)/libctru
CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
PACK := $(DEVKITPRO)/tools/bin/3dsxtool
HOSTCC ?= gcc
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := $(ARCH) -std=gnu11 -O2 -Wall -Wextra -mword-relocations -ffunction-sections -fdata-sections -D__3DS__
CPPFLAGS := -Iinclude -I$(CTRULIB)/include
LDFLAGS := $(ARCH) -specs=3dsx.specs -L$(CTRULIB)/lib -Wl,--gc-sections,-Map,build/pocket-sampler.map
.PHONY: all clean check-sdk test
all: pocket-sampler-native-test03.3dsx
check-sdk:
	@test -x "$(CC)" || (echo 'Missing devkitARM. Install the target toolchain.' >&2; exit 1)
	@test -f "$(CTRULIB)/include/3ds.h" || (echo 'libctru headers missing.' >&2; exit 1)
	@test -x "$(PACK)" || (echo '3dsxtool missing; install 3ds-dev.' >&2; exit 1)
build:
	mkdir -p build
build/%.o: source/%.c $(wildcard include/*.h) | build check-sdk
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
build/pocket-sampler.elf: build/main.o build/sampler.o
	$(CC) $(LDFLAGS) $^ -lctru -lm -o $@
pocket-sampler-native-test03.3dsx: build/pocket-sampler.elf
	$(PACK) $< $@
test: | build
	mkdir -p evidence
	$(HOSTCC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude -fsanitize=undefined,address -fno-sanitize-recover=all -fno-pie -no-pie tests/test_sampler.c source/sampler.c -o build/host-test
	./build/host-test
	$(HOSTCC) -std=gnu11 -O2 -Wall -Wextra -Werror -Itests/mock -Iinclude -fsanitize=undefined,address -fno-sanitize-recover=all -fno-pie -no-pie tests/test_adapter.c source/sampler.c -o build/adapter-test
	./build/adapter-test
	$(HOSTCC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude -fsanitize=undefined,address -fno-sanitize-recover=all -fno-pie -no-pie tests/test_performance.c source/sampler.c -o build/performance-test
	./build/performance-test
	$(HOSTCC) -std=gnu11 -O2 -Wall -Wextra -Werror -Itests/mock -Iinclude -fsanitize=undefined,address -fno-sanitize-recover=all -fno-pie -no-pie tests/test_ui02.c source/sampler.c -o build/ui02-test
	./build/ui02-test
	$(HOSTCC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude -fsanitize=undefined,address -fno-sanitize-recover=all -fno-pie -no-pie tests/test_precision.c source/sampler.c -o build/precision-test
	./build/precision-test
	$(HOSTCC) -std=gnu11 -O2 -Wall -Wextra -Werror -Itests/mock -Iinclude -fsanitize=undefined,address -fno-sanitize-recover=all -fno-pie -no-pie tests/test_ui03.c source/sampler.c -o build/ui03-test
	./build/ui03-test
clean:
	rm -rf build pocket-sampler-native-test03.3dsx
