# Host unit tests for app/ and bringup/.Needs gcc (or clang: make CC=clang).
#   make -C tests            build and run (Linux/macOS/WSL, with sanitizers)
#   make -C tests SAN=       on MinGW/MSYS2, which has no AddressSanitizer
# CC ?= gcc would not work: make predefines CC=cc (absent on MinGW). Override only that default.
ifeq ($(origin CC),default)
CC = gcc
endif
SAN ?= -fsanitize=address,undefined -fno-omit-frame-pointer
CFLAGS = -DBRINGUP -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wno-sign-conversion -O1 -g $(SAN)
LDLIBS = -lm

APP = ../app
SRCS = test_main.c fake_port.c fake_ble.c fake_bringup_hw.c \
       ../bringup/bringup.c \
       $(APP)/ble/ble_uuid.c $(APP)/ble/ancs.c $(APP)/ble/cts.c $(APP)/ble/phone.c \
       $(APP)/util/crc32.c \
       $(APP)/drivers/fram.c \
       $(APP)/drivers/spiflash.c \
       $(APP)/drivers/mcp2518fd.c \
       $(APP)/inputs/pulse_meter.c $(APP)/inputs/debounce.c $(APP)/inputs/analog.c $(APP)/inputs/turn.c \
       $(APP)/storage/rec_store.c $(APP)/storage/settings.c $(APP)/storage/odometer.c \
       $(APP)/storage/fault_log.c \
       $(APP)/logic/warnings.c \
       $(APP)/can/can_msgs.c

run: test_app
	./test_app

test_app: $(SRCS) $(wildcard $(APP)/*/*.h) $(wildcard ../bringup/*.h) $(wildcard *.h) $(APP)/port.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f test_app test_app.exe

.PHONY: run clean
