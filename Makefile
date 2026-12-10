# LegacyShot build. 32-bit uses Open Watcom. 64-bit uses MinGW with no CRT.

VERSION := $(shell cat VERSION)

WATCOM ?= $(HOME)/opt/watcom
# wcc386 and wlink find libs and headers through WATCOM.
# wlink also needs its own directory on PATH to find wlink.lnk.
export WATCOM
export PATH := $(WATCOM)/binl64:$(PATH)
WCC := $(WATCOM)/binl64/wcc386
WLINK := $(WATCOM)/binl64/wlink
CC64 := x86_64-w64-mingw32-gcc

BUILD := build
DIST := dist

EXE32 := $(DIST)/LegacyShot-$(VERSION)-x86-32.exe
EXE64 := $(DIST)/LegacyShot-$(VERSION)-x86-64.exe

SRC_COMMON := src/main.c src/core/tray.c src/core/menu.c src/core/settings.c \
	src/core/autostart.c src/core/single.c src/core/state.c \
	src/core/image.c src/core/capture.c src/core/save.c \
	src/ui/window_picker.c src/util/paths.c src/util/registry.c \
	src/platform/common/feature.c
SRC64_EXTRA := src/platform/common/entry_win64.c src/util/mem.c

CFILES := $(SRC_COMMON) $(SRC64_EXTRA)

OBJ32 := $(patsubst %.c,$(BUILD)/x86-32/%.obj,$(SRC_COMMON))
OBJ64 := $(patsubst %.c,$(BUILD)/x86-64/%.o,$(SRC_COMMON) $(SRC64_EXTRA))

CFLAGS32 := -bt=nt -q -wx -i=$(WATCOM)/h -i=$(WATCOM)/h/nt -i=src
CFLAGS64 := -std=c89 -Wall -Wextra -Werror -ffreestanding -fno-builtin \
	-fno-stack-protector -fno-asynchronous-unwind-tables \
	-mno-stack-arg-probe -DWINVER=0x0400 -D_WIN32_WINNT=0x0400 -Isrc

LDFLAGS64 := -nostdlib -Wl,--subsystem,windows:5.02 \
	-Wl,--major-os-version,5 -Wl,--minor-os-version,2 \
	-Wl,--major-subsystem-version,5 -Wl,--minor-subsystem-version,2 \
	-Wl,-e,ls_startup
LIBS64 := -lkernel32 -luser32 -lshell32 -lgdi32 -ladvapi32 -lole32

.PHONY: all x86-32 x86-64 format format-check lint imports clean

all: x86-32 x86-64

x86-32: $(EXE32)

x86-64: $(EXE64)

$(BUILD)/x86-32/%.obj: %.c
	@mkdir -p $(dir $@)
	$(WCC) $(CFLAGS32) -fo=$@ $<

$(EXE32): $(OBJ32)
	@mkdir -p $(BUILD)/x86-32 $(DIST)
	$(file >$(BUILD)/x86-32/app.lnk,system nt_win)
	$(file >>$(BUILD)/x86-32/app.lnk,option osversion=4.0)
	$(file >>$(BUILD)/x86-32/app.lnk,option quiet)
	$(file >>$(BUILD)/x86-32/app.lnk,option map=$(BUILD)/x86-32/LegacyShot.map)
	$(file >>$(BUILD)/x86-32/app.lnk,name $(BUILD)/x86-32/LegacyShot.exe)
	$(file >>$(BUILD)/x86-32/app.lnk,$(foreach o,$(OBJ32),file $o))
	$(WLINK) @$(BUILD)/x86-32/app.lnk
	cp $(BUILD)/x86-32/LegacyShot.exe $@

$(BUILD)/x86-64/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC64) $(CFLAGS64) -c $< -o $@

$(EXE64): $(OBJ64)
	@mkdir -p $(DIST)
	$(CC64) $(CFLAGS64) $(LDFLAGS64) $(OBJ64) $(LIBS64) -o $@

format:
	clang-format -i $(CFILES) $(wildcard src/*.h src/*/*.h src/*/*/*.h)

format-check:
	clang-format --dry-run --Werror $(CFILES) \
		$(wildcard src/*.h src/*/*.h src/*/*/*.h)

lint:
	shellcheck scripts/*.sh

imports: $(EXE32) $(EXE64)
	scripts/check_imports.sh $(EXE32) 32
	scripts/check_imports.sh $(EXE64) 64

check: format-check lint imports

clean:
	rm -rf $(BUILD) $(DIST)
