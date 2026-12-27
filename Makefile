# 在电脑上测试状态机。PS5 探测程序见 probe/Makefile。
HOST_CC ?= clang
# macOS 27 SDK 与 Xcode 自带的 ld 不兼容，装了 lld 就用它。
HOST_LDFLAGS ?= $(if $(shell command -v ld.lld),-fuse-ld=lld)
HOST_CFLAGS := -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined

test: build/test_reminder
	./build/test_reminder

build/test_reminder: test/test_reminder.c src/reminder.c src/reminder.h
	mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) $(HOST_LDFLAGS) -o $@ test/test_reminder.c src/reminder.c

clean:
	rm -rf build

.PHONY: test clean
