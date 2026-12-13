# LegacyShot build. 32-bit uses Open Watcom. 64-bit uses MinGW with no CRT.

VERSION := $(shell cat VERSION)

# Use the first Watcom we find. Override with: make WATCOM=/path/to/watcom
WATCOM ?= $(or $(wildcard $(HOME)/opt/watcom),$(wildcard /opt/watcom),$(HOME)/opt/watcom)
# wcc386 and wlink find libs and headers through WATCOM.
# wlink also needs its own directory on PATH to find wlink.lnk.
export WATCOM
export PATH := $(WATCOM)/binl64:$(PATH)
WCC := $(WATCOM)/binl64/wcc386
WLINK := $(WATCOM)/binl64/wlink
WRC := $(WATCOM)/binl64/wrc
CC64 := x86_64-w64-mingw32-gcc
WINDRES := x86_64-w64-mingw32-windres

BUILD := build
DIST := dist

EXE32 := $(DIST)/LegacyShot-$(VERSION)-x86-32.exe
EXE64 := $(DIST)/LegacyShot-$(VERSION)-x86-64.exe
# Two kinds of setup. The NSIS one has an uninstaller and file types, but it
# needs a newer CPU. The 386 one is small and starts on a 486 or an old
# Pentium; the program file sits inside it as a resource.
SETUP32 := $(DIST)/LegacyShot-$(VERSION)-setup-386-x86-32.exe
SETUP64 := $(DIST)/LegacyShot-$(VERSION)-setup-386-x86-64.exe
NSIS32 := $(DIST)/LegacyShot-$(VERSION)-setup-x86-32.exe
NSIS64 := $(DIST)/LegacyShot-$(VERSION)-setup-x86-64.exe
SETUP_C := installer/setup.c
NSI := installer/legacyshot.nsi
MAKENSIS ?= makensis

SRC_COMMON := src/app/main.c src/ui/tray.c src/ui/menu.c src/app/settings.c \
	src/app/autostart.c src/app/single.c src/app/state.c \
	src/bitmap/image.c src/capture/capture.c src/capture/save.c \
	src/bitmap/quantize.c src/bitmap/encode.c src/bitmap/encode_bmp.c \
	src/bitmap/encode_png.c src/bitmap/encode_gif.c src/bitmap/encode_jpeg.c \
	src/ui/window_picker.c src/ui/prefs.c src/ui/cc.c src/ui/about.c \
	src/ui/firstrun.c src/ui/notice.c \
	src/util/paths.c \
	src/util/registry.c src/util/buf.c src/util/fileio.c \
	src/util/zalloc.c src/util/strnum.c src/util/clipboard.c \
	src/util/filelist.c \
	src/app/hotkeys.c src/capture/cursor.c src/media/record.c \
	src/media/avi.c src/media/audio.c src/media/codec.c \
	src/media/avip.c src/media/avap.c src/bitmap/decode.c \
	src/bitmap/decode_bmp.c \
	src/bitmap/decode_gif.c src/bitmap/decode_png.c src/bitmap/decode_jpeg.c \
	src/bitmap/inflate.c \
	src/ui/viewer.c src/ui/player.c src/ui/filedlg.c \
	src/platform/common/feature.c
SRC64_EXTRA := src/platform/common/entry_win64.c src/util/mem.c
SRC_ZLIB := src/third_party/zlib/adler32.c src/third_party/zlib/crc32.c \
	src/third_party/zlib/deflate.c src/third_party/zlib/trees.c

OUR_C := $(SRC_COMMON) $(SRC64_EXTRA)
OUR_H := $(wildcard src/*.h src/app/*.h src/bitmap/*.h src/capture/*.h \
	src/media/*.h src/ui/*.h src/util/*.h \
	src/platform/*.h src/platform/*/*.h)

OBJ32 := $(patsubst %.c,$(BUILD)/x86-32/%.obj,$(SRC_COMMON) $(SRC_ZLIB))
OBJ64 := $(patsubst %.c,$(BUILD)/x86-64/%.o,$(SRC_COMMON) $(SRC64_EXTRA) \
	$(SRC_ZLIB))

# Icon resources. Both builds embed the same icon.
RES32 := $(BUILD)/x86-32/resources.res
RES64 := $(BUILD)/x86-64/resources.res.o
RES_DEPS := resources.rc src/resource.h assets/camera.ico \
	assets/app.manifest

# 386 setup: a Watcom build with the program in a resource. It runs on
# 486 and Pentium CPUs, where the NSIS setup is too slow or does not start.
$(BUILD)/x86-32/installer/setup.obj: $(SETUP_C) $(VERSION_H)
	@mkdir -p $(dir $@)
	$(WCC) $(CFLAGS32) -fo=$@ $<

$(BUILD)/x86-32/setup32.res: $(EXE32) assets/camera.ico assets/picture.ico assets/video.ico
	@mkdir -p $(dir $@)
	@printf '1 RCDATA "%s"\n2 RCDATA "assets/picture.ico"\n3 RCDATA "assets/video.ico"\n1 ICON "assets/camera.ico"\n' \
		"$(abspath $(EXE32))" > $(BUILD)/x86-32/setup32.rc
	$(WRC) -bt=nt -q -r -fo=$@ $(BUILD)/x86-32/setup32.rc

$(BUILD)/x86-32/setup64.res: $(EXE64) assets/camera.ico assets/picture.ico assets/video.ico
	@mkdir -p $(dir $@)
	@printf '1 RCDATA "%s"\n2 RCDATA "assets/picture.ico"\n3 RCDATA "assets/video.ico"\n1 ICON "assets/camera.ico"\n' \
		"$(abspath $(EXE64))" > $(BUILD)/x86-32/setup64.rc
	$(WRC) -bt=nt -q -r -fo=$@ $(BUILD)/x86-32/setup64.rc

$(SETUP32): $(BUILD)/x86-32/installer/setup.obj $(BUILD)/x86-32/setup32.res
	@mkdir -p $(DIST)
	$(file >$(BUILD)/x86-32/setup.lnk,system nt_win)
	$(file >>$(BUILD)/x86-32/setup.lnk,option osversion=4.0)
	$(file >>$(BUILD)/x86-32/setup.lnk,option quiet)
	$(file >>$(BUILD)/x86-32/setup.lnk,name $(BUILD)/x86-32/setup.exe)
	$(file >>$(BUILD)/x86-32/setup.lnk,file $(BUILD)/x86-32/installer/setup.obj)
	$(file >>$(BUILD)/x86-32/setup.lnk,option resource=$(BUILD)/x86-32/setup32.res)
	$(file >>$(BUILD)/x86-32/setup.lnk,library ole32.lib)
	$(file >>$(BUILD)/x86-32/setup.lnk,library shell32.lib)
	$(WLINK) @$(BUILD)/x86-32/setup.lnk
	cp $(BUILD)/x86-32/setup.exe $@

$(SETUP64): $(BUILD)/x86-32/installer/setup.obj $(BUILD)/x86-32/setup64.res
	@mkdir -p $(DIST)
	$(file >$(BUILD)/x86-32/setup64.lnk,system nt_win)
	$(file >>$(BUILD)/x86-32/setup64.lnk,option osversion=4.0)
	$(file >>$(BUILD)/x86-32/setup64.lnk,option quiet)
	$(file >>$(BUILD)/x86-32/setup64.lnk,name $(BUILD)/x86-32/setup64.exe)
	$(file >>$(BUILD)/x86-32/setup64.lnk,file $(BUILD)/x86-32/installer/setup.obj)
	$(file >>$(BUILD)/x86-32/setup64.lnk,option resource=$(BUILD)/x86-32/setup64.res)
	$(file >>$(BUILD)/x86-32/setup64.lnk,library ole32.lib)
	$(file >>$(BUILD)/x86-32/setup64.lnk,library shell32.lib)
	$(WLINK) @$(BUILD)/x86-32/setup64.lnk
	cp $(BUILD)/x86-32/setup64.exe $@

# NSIS setup: the normal Windows installer. It needs the makensis program.
$(NSIS32): $(EXE32) $(NSI) assets/picture.ico assets/video.ico
	@command -v $(MAKENSIS) >/dev/null || { \
		echo "missing tool: $(MAKENSIS) (install the nsis package)"; \
		false; \
	}
	@mkdir -p $(DIST)
	$(MAKENSIS) -V2 -DSUFFIX=x86-32 -DVERSION=$(VERSION) \
		-DSOURCE=$(abspath $(EXE32)) -DASSETS=$(abspath assets) \
		-DOUT=$(abspath $@) $(NSI)

$(NSIS64): $(EXE64) $(NSI) assets/picture.ico assets/video.ico
	@command -v $(MAKENSIS) >/dev/null || { \
		echo "missing tool: $(MAKENSIS) (install the nsis package)"; \
		false; \
	}
	@mkdir -p $(DIST)
	$(MAKENSIS) -V2 -DSUFFIX=x86-64 -DVERSION=$(VERSION) \
		-DSOURCE=$(abspath $(EXE64)) -DASSETS=$(abspath assets) \
		-DOUT=$(abspath $@) $(NSI)

setup: $(SETUP32) $(SETUP64) $(NSIS32) $(NSIS64)

# Version string for the About box. Made from the VERSION file.
VERSION_H := $(BUILD)/version.h

CFLAGS32 := -bt=nt -q -wx -i=$(WATCOM)/h -i=$(WATCOM)/h/nt -i=src \
	-i=src/third_party/zlib -i=$(BUILD)
CFLAGS64 := -std=c89 -Wall -Wextra -Werror -ffreestanding -fno-builtin \
	-fno-stack-protector -fno-asynchronous-unwind-tables \
	-mno-stack-arg-probe -DWINVER=0x0400 -D_WIN32_WINNT=0x0400 -Isrc \
	-Isrc/third_party/zlib -I$(BUILD)

LDFLAGS64 := -nostdlib -Wl,--subsystem,windows:5.02 \
	-Wl,--major-os-version,5 -Wl,--minor-os-version,2 \
	-Wl,--major-subsystem-version,5 -Wl,--minor-subsystem-version,2 \
	-Wl,-e,ls_startup
LIBS64 := -lkernel32 -luser32 -lshell32 -lgdi32 -ladvapi32 -lole32 -lwinmm

.PHONY: all x86-32 x86-64 setup installer format format-check lint imports \
	check clean watcom-check

all: x86-32 x86-64

x86-32: watcom-check $(EXE32)

watcom-check:
	@test -x "$(WCC)" || { \
		echo "missing Open Watcom: $(WCC)"; \
		echo "set WATCOM=/your/watcom, or put it at $(HOME)/opt/watcom"; \
		false; \
	}

x86-64: $(EXE64)

$(VERSION_H): VERSION
	@mkdir -p $(BUILD)
	@printf '#define LS_VERSION "%s"\n' "$$(cat VERSION)" > $@

$(OBJ32) $(OBJ64): | $(VERSION_H)

$(RES32): $(RES_DEPS)
	@mkdir -p $(dir $@)
	$(WRC) -bt=nt -q -r -i=. -fo=$@ resources.rc

$(RES64): $(RES_DEPS)
	@mkdir -p $(dir $@)
	$(WINDRES) -I. -O coff -i resources.rc -o $@

$(BUILD)/x86-32/%.obj: %.c
	@mkdir -p $(dir $@)
	$(WCC) $(CFLAGS32) -fo=$@ $<

# Vendored code: no strict warnings.
$(BUILD)/x86-32/src/third_party/%.obj: src/third_party/%.c
	@mkdir -p $(dir $@)
	$(WCC) -bt=nt -q -i=$(WATCOM)/h -i=$(WATCOM)/h/nt \
		-i=src/third_party/zlib -fo=$@ $<

$(EXE32): $(OBJ32) $(RES32)
	@mkdir -p $(BUILD)/x86-32 $(DIST)
	$(file >$(BUILD)/x86-32/app.lnk,system nt_win)
	$(file >>$(BUILD)/x86-32/app.lnk,option osversion=4.0)
	$(file >>$(BUILD)/x86-32/app.lnk,option quiet)
	$(file >>$(BUILD)/x86-32/app.lnk,option map=$(BUILD)/x86-32/LegacyShot.map)
	$(file >>$(BUILD)/x86-32/app.lnk,name $(BUILD)/x86-32/LegacyShot.exe)
	$(file >>$(BUILD)/x86-32/app.lnk,$(foreach o,$(OBJ32),file $o))
	$(file >>$(BUILD)/x86-32/app.lnk,option resource=$(RES32))
	$(file >>$(BUILD)/x86-32/app.lnk,library winmm.lib)
	$(WLINK) @$(BUILD)/x86-32/app.lnk
	cp $(BUILD)/x86-32/LegacyShot.exe $@

$(BUILD)/x86-64/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC64) $(CFLAGS64) -c $< -o $@

$(BUILD)/x86-64/src/third_party/%.o: src/third_party/%.c
	@mkdir -p $(dir $@)
	$(CC64) -std=c89 -O2 -w -ffreestanding -fno-builtin \
		-fno-stack-protector -fno-asynchronous-unwind-tables \
		-mno-stack-arg-probe -Isrc/third_party/zlib -c $< -o $@

$(EXE64): $(OBJ64) $(RES64)
	@mkdir -p $(DIST)
	$(CC64) $(CFLAGS64) $(LDFLAGS64) $(OBJ64) $(RES64) $(LIBS64) -o $@

format:
	clang-format -i $(OUR_C) $(OUR_H) $(SETUP_C)

format-check:
	clang-format --dry-run --Werror $(OUR_C) $(OUR_H) $(SETUP_C)

lint:
	shellcheck scripts/*.sh

imports: $(EXE32) $(EXE64) $(SETUP32) $(SETUP64)
	scripts/check_imports.sh $(EXE32) 32
	scripts/check_imports.sh $(EXE64) 64
	scripts/check_imports.sh $(SETUP32) 32
	scripts/check_imports.sh $(SETUP64) 32

installer: setup
	scripts/ship.sh

check: format-check lint imports

clean:
	rm -rf $(BUILD) $(DIST)
