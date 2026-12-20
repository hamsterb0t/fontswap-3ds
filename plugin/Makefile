# FontSwap 자동 전환 플러그인 (.3gx). devkitARM + libctru. 패킹은 PC 파이썬(tools/mk3gx.py).
#   make   ->  build/fontswap.elf
#   python -I ../tools/mk3gx.py build/fontswap.elf fontswap.3gx [--homebrew]
DEVKITPRO ?= /opt/devkitpro
CTRU := $(DEVKITPRO)/libctru
CC := arm-none-eabi-gcc
CFLAGS := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -marm -Os -g -Wall -Wextra -Wno-unused-parameter \
          -ffunction-sections -fdata-sections -fno-common -fno-exceptions -D__3DS__ -I$(CTRU)/include -I../include $(EXTRA)
LDFLAGS := -nostartfiles -T plugin.ld -Wl,--gc-sections -Wl,--no-warn-rwx-segments -Wl,-Map,build/fontswap.map -L$(CTRU)/lib
SRC := source/main.c ../src/fontrule.c ../src/fontrule_ex.c

all: build/fontswap.elf

build/fontswap.elf: $(SRC) plugin.ld ../include/fontrule.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SRC) -lctru -lc -lgcc
	@arm-none-eabi-size $@

# test only: plugin events raised by the plugin itself (Azahar has none) -> scripts/plugin_events_test.ps1
fake: build/fontswap_fake.elf
build/fontswap_fake.elf: $(SRC) plugin.ld ../include/fontrule.h
	@mkdir -p build
	$(CC) $(CFLAGS) -DFSWP_FAKE_EVENTS $(subst fontswap.map,fontswap_fake.map,$(LDFLAGS)) -o $@ $(SRC) -lctru -lc -lgcc

clean:
	rm -rf build fontswap.3gx
.PHONY: all fake clean
