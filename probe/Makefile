# SPDX-License-Identifier: GPL-3.0-or-later
PS5_PAYLOAD_SDK ?= $(HOME)/ps5-payload-sdk
PS5_HOST ?= ps5
PS5_PORT ?= 9021

# Homebrew's LLVM is not in PATH; the SDK's compiler scripts need to know where it is.
ifneq ($(wildcard /opt/homebrew/opt/llvm/bin/llvm-config),)
    export LLVM_CONFIG ?= /opt/homebrew/opt/llvm/bin/llvm-config
endif

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

ELF := rest-probe.elf

all: $(ELF)

$(ELF): main.c
	$(CC) -Wall -Wextra -Werror -O2 -g -o $@ $< -lSceSystemService

clean:
	rm -f $(ELF)

deploy: $(ELF)
	nc $(PS5_HOST) $(PS5_PORT) < $<

.PHONY: all clean deploy
