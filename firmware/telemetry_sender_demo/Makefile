# make       build the STM32 program
# make test  test STM32 messages with the ESP32's decoder (needs gcc and g++)

PREFIX  ?= arm-none-eabi-
HOSTCC  ?= gcc
HOSTCXX ?= g++

NAME   := telemetry_sender_demo
RC     := ../rc_receiver_test
DASH   := ../telemetry_dashboard
SRC    := src/main.c src/telemetry_msg.c $(RC)/src/crsf.c $(RC)/src/startup.c
HDR    := src/telemetry_msg.h $(RC)/src/crsf.h $(RC)/src/stm32g474_regs.h
WARN   := -Wall -Wextra -Werror
CFLAGS := -std=gnu11 $(WARN) -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -Os -g3 \
          -ffreestanding -ffunction-sections -fdata-sections
LDFLAGS := -T $(RC)/stm32g474re.ld -nostartfiles --specs=nano.specs -Wl,--gc-sections

.PHONY: all test
all: build/$(NAME).elf

build/$(NAME).elf: $(SRC) $(HDR) $(RC)/stm32g474re.ld Makefile | build
	$(PREFIX)gcc $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
	$(PREFIX)objcopy -O ihex $@ build/$(NAME).hex
	$(PREFIX)size $@

test: | build
	$(HOSTCC) -std=gnu11 $(WARN) -c src/telemetry_msg.c -o build/msg.o
	$(HOSTCC) -std=gnu11 $(WARN) -c $(RC)/src/crsf.c -o build/crsf.o
	$(HOSTCXX) -std=c++11 $(WARN) $(DASH)/tests/test_link.cpp build/msg.o build/crsf.o -o build/test_link.exe
	./build/test_link.exe

build:
	mkdir build
