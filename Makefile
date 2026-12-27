# SPDX-License-Identifier: GPL-3.0-or-later
# make        编译 PS5 正式版和测试版
# make test   在电脑上测试
# make send ELF=... PS5_HOST=...   发送到主机上的 elfldr
# 探测程序见 probe/Makefile。
PS5_PAYLOAD_SDK ?= $(HOME)/ps5-payload-sdk
PS5_CC := $(PS5_PAYLOAD_SDK)/bin/prospero-clang
PS5_HOST ?= ps5
PS5_PORT ?= 9021
ELF ?= build/rest-reminder.elf

# Homebrew 的 LLVM 不在 PATH 里，SDK 的编译脚本需要知道它在哪。
ifneq ($(wildcard /opt/homebrew/opt/llvm/bin/llvm-config),)
    export LLVM_CONFIG ?= /opt/homebrew/opt/llvm/bin/llvm-config
endif

HOST_CC ?= clang
# macOS 27 SDK 与 Xcode 自带的 ld 不兼容，装了 lld 就用它。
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

# 测试版：50 分钟变 50 秒，75 分钟变 75 秒，休息 5 分钟变 5 秒。
build/rest-reminder-test.elf: $(SRC) $(HDR) VERSION | build
	$(PS5_CC) $(WARN) -O2 -DVERSION='"$(VERSION)-test"' -DMINUTE_MS=1000 -o $@ $(SRC) $(PS5_LIBS)

# 新样式通知的试验程序，见 probe/toast_trial.c。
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

# 像素图在 tools/make_icon.py 里。
icon:
	python3 tools/make_icon.py

send:
	nc $(PS5_HOST) $(PS5_PORT) < $(ELF)

build:
	mkdir -p build

clean:
	rm -rf build

.PHONY: all trial test icon send clean
