# Minimal OpenOrbis bootstrap. This is not the Pokémon runtime or an FPKG.
CC ?= clang
LD ?= ld.lld
OO_PS4_TOOLCHAIN ?= $(shell printenv OO_PS4_TOOLCHAIN)
BUILD_DIR := build
NAME := letsgo_ps4_bootstrap
OBJS := $(BUILD_DIR)/main.o $(BUILD_DIR)/storage.o $(BUILD_DIR)/installer.o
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

$(BUILD_DIR)/%.o: %.c storage.h installer.h | $(BUILD_DIR)
	$(CC) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c \
		-isysroot "$(OO_PS4_TOOLCHAIN)" \
		-isystem "$(OO_PS4_TOOLCHAIN)/include" \
		-Wall -Wextra -Werror -o "$@" "$<"

# Match the upstream OpenOrbis v0.5.4 hello_world link order exactly:
# project objects first, then runtime libraries, then crt1.o.
# This matters for resolving startup symbols and libc/libkernel dependencies.
$(EBOOT): $(OBJS)
	$(LD) $(OBJS) -o "$(ELF)" -m elf_x86_64 -pie \
		--script "$(OO_PS4_TOOLCHAIN)/link.x" --eh-frame-hdr \
		-L"$(OO_PS4_TOOLCHAIN)/lib" -lc -lkernel -lc++ \
		"$(OO_PS4_TOOLCHAIN)/lib/crt1.o"
	"$(OO_PS4_TOOLCHAIN)/bin/linux/create-fself" \
		-in="$(ELF)" -out="$(OELF)" --eboot "$@" --paid 0x3800000000000011
	test -s "$@"
	test -s "$(OELF)"

clean:
	rm -rf "$(BUILD_DIR)" "$(EBOOT)"
