# Minimal Linux OpenOrbis build based on the official hello_world sample.
# This creates a test ELF and SELF eboot.bin; it is not the Pokémon runtime.

CC ?= clang
LD ?= ld.lld
OO_PS4_TOOLCHAIN ?= $(shell printenv OO_PS4_TOOLCHAIN)
BUILD_DIR := build
NAME := letsgo_ps4_bootstrap
OBJS := $(BUILD_DIR)/main.o $(BUILD_DIR)/storage.o
ELF := $(BUILD_DIR)/$(NAME).elf
OELF := $(BUILD_DIR)/$(NAME).oelf
EBOOT := eboot.bin

ifeq ($(strip $(OO_PS4_TOOLCHAIN)),)
$(error OO_PS4_TOOLCHAIN must point to the OpenOrbis PS4Toolchain directory)
endif

.PHONY: all clean
all: $(EBOOT)

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: %.c storage.h | $(BUILD_DIR)
	$(CC) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c \
		-isysroot "$(OO_PS4_TOOLCHAIN)" \
		-isystem "$(OO_PS4_TOOLCHAIN)/include" \
		-Wall -Wextra -Werror -o "$@" "$<"

$(EBOOT): $(OBJS)
	$(LD) -m elf_x86_64 --script "$(OO_PS4_TOOLCHAIN)/link.x" \
		--eh-frame-hdr -L"$(OO_PS4_TOOLCHAIN)/lib" \
		-o "$(ELF)" $(OBJS) -lc -lkernel "$(OO_PS4_TOOLCHAIN)/lib/crt1.o"
	"$(OO_PS4_TOOLCHAIN)/bin/linux/create-fself" \
		-in="$(ELF)" -out="$(OELF)" --eboot "$@" --paid 0x3800000000000011

clean:
	rm -rf "$(BUILD_DIR)" "$(EBOOT)"
