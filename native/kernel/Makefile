CC = clang
LD = ld.lld
BUILD_DIR := build
INCLUDES := -Iinclude -I../../foundation -I../../kernel/core
CFLAGS := --target=x86_64-unknown-none-elf -std=c11 -O2 -Wall -Wextra -Werror \
	-ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables \
	-mno-red-zone -mcmodel=kernel -mno-mmx -mno-sse -mno-sse2
LDFLAGS := -nostdlib -static -no-pie -z max-page-size=0x1000 -T linker.ld

SOURCES := src/kernel.c src/serial.c src/initramfs.c src/memory.c \
	src/limine_memory.c src/limine_map_contract.c \
	src/boot_trace.c src/device_registry.c src/desktop_services.c \
	src/desktop_bootstrap.c
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES)) \
	$(BUILD_DIR)/security-foundation.o $(BUILD_DIR)/security-api.o \
	$(BUILD_DIR)/cycle-sentinel.o $(BUILD_DIR)/page-ownership.o \
	$(BUILD_DIR)/desktop-core.o \
	$(BUILD_DIR)/resource-governor.o

.PHONY: all clean
all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/cycle-sentinel.o: ../../kernel/core/cycle_sentinel.c ../../kernel/core/cycle_sentinel.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/page-ownership.o: ../../kernel/core/page_ownership.c ../../kernel/core/page_ownership.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/desktop-core.o: ../../kernel/core/desktop_core.c ../../kernel/core/desktop_core.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/resource-governor.o: ../../foundation/resource_governor.c ../../foundation/resource_governor.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/security-foundation.o: ../../foundation/security.c ../../foundation/security.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -fno-builtin -DDUCKOS_SECURITY_FREESTANDING $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/security-api.o: src/security.c include/security_api.h ../../foundation/security.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -fno-builtin $(INCLUDES) -c $< -o $@


$(BUILD_DIR)/memory.o: src/memory.c include/runtime_memory.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
$(BUILD_DIR)/kernel.elf: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

clean:
	rm -rf $(BUILD_DIR)

$(BUILD_DIR)/context-switch.o: ../../kernel/arch/x86_64/context_switch.S | $(BUILD_DIR)
	$(CC) --target=x86_64-unknown-none-elf -mno-red-zone -c $< -o $@
