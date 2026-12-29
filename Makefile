# SPDX-License-Identifier: GPL-3.0-or-later
# make                             builds the PS5 payload and its test build
# make test                        runs the tests on this computer
# make send ELF=... PS5_HOST=...   sends a payload to the ELF loader on the console
# The probe has its own Makefile, in probe/.
PS5_PAYLOAD_SDK ?= $(HOME)/ps5-payload-sdk
PS5_CC := $(PS5_PAYLOAD_SDK)/bin/prospero-clang
PS5_HOST ?= ps5
PS5_PORT ?= 9021
ELF ?= build/rest-reminder.elf

# Homebrew's LLVM is not in PATH; the SDK's compiler scripts need to know where it is.
ifneq ($(wildcard /opt/homebrew/opt/llvm/bin/llvm-config),)
    export LLVM_CONFIG ?= /opt/homebrew/opt/llvm/bin/llvm-config
endif

HOST_CC ?= clang
# Xcode's ld cannot read the macOS 27 SDK; use lld if it is installed.
HOST_LDFLAGS ?= $(if $(shell command -v ld.lld),-fuse-ld=lld)
VERSION := $(shell cat VERSION)
WARN := -Wall -Wextra -Werror
HOST_CFLAGS := $(WARN) -g -fsanitize=address,undefined $(HOST_LDFLAGS)

SRC := src/main.c src/messages.c src/reminder.c src/toast.c
HDR := src/messages.h src/reminder.h src/toast.h src/app_dir.h src/icon.inc
PS5_LIBS := -lSceSystemService -lSceNotification
FAKE_DIR := $(CURDIR)/build/fake-data

all: build/rest-reminder.elf build/rest-reminder-test.elf

build/rest-reminder.elf: $(SRC) $(HDR) VERSION | build
	$(PS5_CC) $(WARN) -O2 -DVERSION='"$(VERSION)"' -o $@ $(SRC) $(PS5_LIBS)

# Test build: reminders after 50 and 75 seconds, or 25 after a short break. A short break is 4 seconds,
# a full one 20.
build/rest-reminder-test.elf: $(SRC) $(HDR) VERSION | build
	$(PS5_CC) $(WARN) -O2 -DVERSION='"$(VERSION)-test"' -DMINUTE_MS=1000 -DSHORT_MS=4000 -DREST_MS=20000 -o $@ $(SRC) $(PS5_LIBS)

# Shows the notifications one after another; see probe/toast_trial.c.
trial: build/toast-trial.elf

build/toast-trial.elf: probe/toast_trial.c src/toast.c src/messages.c $(HDR) | build
	$(PS5_CC) $(WARN) -O2 -o $@ probe/toast_trial.c src/toast.c src/messages.c $(PS5_LIBS)

test: build/test_reminder build/fake_payload
	./build/test_reminder
	python3 test/test_payload.py build/fake_payload $(FAKE_DIR)

build/test_reminder: test/test_reminder.c src/reminder.c src/messages.c $(HDR) | build
	$(HOST_CC) $(HOST_CFLAGS) -o $@ test/test_reminder.c src/reminder.c src/messages.c

build/fake_payload: test/fake_ps5.c $(SRC) $(HDR) VERSION | build
	$(HOST_CC) $(HOST_CFLAGS) -DVERSION='"$(VERSION)"' -DMINUTE_MS=100 -DTICK_MS=50 -DAPP_DIR='"$(FAKE_DIR)"' -o $@ test/fake_ps5.c $(SRC)

# Artwork: tools/make_icon.py.
icon:
	python3 tools/make_icon.py

send:
	nc $(PS5_HOST) $(PS5_PORT) < $(ELF)

build:
	mkdir -p build

clean:
	rm -rf build

.PHONY: all trial test icon send clean
