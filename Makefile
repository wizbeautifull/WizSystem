DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
ARM_CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
3DSXTOOL := $(DEVKITPRO)/tools/bin/3dsxtool
SMDHTOOL := $(DEVKITPRO)/tools/bin/smdhtool
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CTRULIB := $(DEVKITPRO)/libctru

.PHONY: all clean test
all: build/WizSystem.3dsx

build/aero-wallpaper.t3x: assets/aero-wallpaper.png
	@mkdir -p build
	$(DEVKITPRO)/tools/bin/tex3ds -f rgb565 -o $@ $<

build/aero-wallpaper.S: build/aero-wallpaper.t3x
	$(DEVKITPRO)/tools/bin/bin2s $< > $@

build/aero-icons.t3x: assets/aero-icons/icons.t3s $(wildcard assets/aero-icons/*.png)
	@mkdir -p build
	$(DEVKITPRO)/tools/bin/tex3ds -i $< -o $@

build/aero-icons.S: build/aero-icons.t3x
	$(DEVKITPRO)/tools/bin/bin2s $< > $@

build/WizSystem.elf: source/main.c source/navigation.h source/modules.c source/modules.h source/storage.h source/storage.c build/aero-wallpaper.S build/aero-icons.S
	@mkdir -p build
	$(ARM_CC) $(ARCH) -O2 -Wall -Wextra -std=gnu11 -I$(CTRULIB)/include -D__3DS__  $< source/modules.c source/storage.c build/aero-wallpaper.S build/aero-icons.S -specs=3dsx.specs -L$(CTRULIB)/lib -lcitro2d -lcitro3d -lctru -lm -o $@

build/WizSystem.smdh: assets/icon.png
	@mkdir -p build
	$(SMDHTOOL) --create "WizSystem" "Dual-screen homebrew system shell" "WizSystem" $< $@

build/WizSystem.3dsx: build/WizSystem.elf build/WizSystem.smdh
	$(3DSXTOOL) $< $@ --smdh=build/WizSystem.smdh

test:
	@mkdir -p build
	$(CC) -std=c11 -Wall -Wextra -Werror tests/navigation.c -o build/navigation-test
	./build/navigation-test
	$(CC) -std=c11 -Wall -Wextra -Werror tests/storage.c source/storage.c -o build/storage-test
	./build/storage-test

clean:
	rm -rf build
