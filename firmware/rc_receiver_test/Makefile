# make             build the receiver test
# make SELFTEST=1  build the self-test (disconnect the receiver, wire D8 to D2)
# make test        run the decoder tests on this PC (needs gcc)

SELFTEST ?= 0
PREFIX   ?= arm-none-eabi-
HOSTCC   ?= gcc

ifeq ($(SELFTEST),1)
NAME := rc_receiver_selftest
else
NAME := rc_receiver_test
endif

SRC    := src/main.c src/crsf.c src/startup.c
HDR    := src/crsf.h src/stm32g474_regs.h
WARN   := -std=gnu11 -Wall -Wextra -Werror
CFLAGS := $(WARN) -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -Os -g3 -ffreestanding \
          -ffunction-sections -fdata-sections -DSELFTEST=$(SELFTEST)
LDFLAGS := -T stm32g474re.ld -nostartfiles --specs=nano.specs -Wl,--gc-sections

.PHONY: all test
all: build/$(NAME).elf

build/$(NAME).elf: $(SRC) $(HDR) stm32g474re.ld Makefile | build
	$(PREFIX)gcc $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
	$(PREFIX)objcopy -O ihex $@ build/$(NAME).hex
	$(PREFIX)size $@

test: | build
	$(HOSTCC) $(WARN) tests/test_crsf.c src/crsf.c -o build/test_crsf.exe
	./build/test_crsf.exe

build:
	mkdir build
