CC = clang
LD = ld.lld
BUILD_DIR := build
INCLUDES := -Iinclude -I../../foundation -I../../kernel/core -I../../kernel/include -I../../kernel/net
CFLAGS := --target=x86_64-unknown-none-elf -std=c11 -O2 -Wall -Wextra -Werror \
	-ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables \
	-mno-red-zone -mcmodel=kernel -mno-mmx -mno-sse -mno-sse2
LDFLAGS := -nostdlib -static -no-pie -z max-page-size=0x1000 -T linker.ld

SOURCES := src/kernel.c src/serial.c src/initramfs.c src/memory.c src/boot_trace.c src/device_registry.c src/desktop_services.c src/system_services.c src/limine_memory.c src/system_compat.c src/pci_probe.c src/service_registry.c
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES)) $(BUILD_DIR)/netstack.o $(BUILD_DIR)/heap.o $(BUILD_DIR)/process.o $(BUILD_DIR)/vfs.o $(BUILD_DIR)/cycle-sentinel.o $(BUILD_DIR)/resource-governor.o $(BUILD_DIR)/desktop-core.o $(BUILD_DIR)/context-switch.o $(BUILD_DIR)/security-foundation.o $(BUILD_DIR)/security-api.o

.PHONY: all clean
all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/cycle-sentinel.o: ../../kernel/core/cycle_sentinel.c ../../kernel/core/cycle_sentinel.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/security-foundation.o: ../../foundation/security.c ../../foundation/security.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -fno-builtin -DDUCKOS_SECURITY_FREESTANDING $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/security-api.o: src/security.c include/security_api.h ../../foundation/security.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -fno-builtin $(INCLUDES) -c $< -o $@


$(BUILD_DIR)/memory.o: src/memory.c include/runtime_memory.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/resource-governor.o: ../../foundation/resource_governor.c ../../foundation/resource_governor.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/desktop-core.o: ../../kernel/core/desktop_core.c ../../kernel/core/desktop_core.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@


$(BUILD_DIR)/netstack.o: ../../kernel/net/netstack.c ../../kernel/net/netstack.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/heap.o: ../../kernel/src/heap.c ../../kernel/include/duckos/kernel.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/process.o: ../../kernel/src/process.c ../../kernel/include/duckos/kernel.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/vfs.o: ../../kernel/src/vfs.c ../../kernel/include/duckos/kernel.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

clean:
	rm -rf $(BUILD_DIR)

$(BUILD_DIR)/context-switch.o: ../../kernel/arch/x86_64/context_switch.S | $(BUILD_DIR)
	$(CC) --target=x86_64-unknown-none-elf -mno-red-zone -c $< -o $@
