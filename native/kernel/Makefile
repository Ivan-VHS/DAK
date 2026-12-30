CC = clang
LD = ld.lld
BUILD_DIR := build
INCLUDES := -Iinclude -I../../foundation -I../../kernel/core -I../../kernel/include -I../../kernel/net -I../../kernel/drivers
CFLAGS := --target=x86_64-unknown-none-elf -std=c11 -O2 -Wall -Wextra -Werror \
	-ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables \
	-mno-red-zone -mcmodel=kernel -mno-mmx -mno-sse -mno-sse2
LDFLAGS := -nostdlib -static -no-pie -z max-page-size=0x1000 -T linker.ld

SOURCES := src/kernel.c src/serial.c src/initramfs.c src/memory.c src/boot_trace.c src/device_registry.c src/desktop_services.c src/system_services.c src/limine_memory.c src/system_compat.c src/pci_runtime.c src/firmware_runtime.c src/hw_resource_runtime.c src/xhci.c src/e1000.c src/service_registry.c
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES)) $(BUILD_DIR)/netstack.o $(BUILD_DIR)/heap.o $(BUILD_DIR)/process.o $(BUILD_DIR)/vfs.o $(BUILD_DIR)/pci.o $(BUILD_DIR)/device-driver-core.o $(BUILD_DIR)/pci-x86-64.o $(BUILD_DIR)/hw-resources.o $(BUILD_DIR)/acpi-mcfg.o $(BUILD_DIR)/acpi-madt.o $(BUILD_DIR)/page-table.o $(BUILD_DIR)/cycle-sentinel.o $(BUILD_DIR)/resource-governor.o $(BUILD_DIR)/desktop-core.o $(BUILD_DIR)/context-switch.o $(BUILD_DIR)/security-foundation.o $(BUILD_DIR)/security-api.o

.PHONY: all clean
all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/cycle-sentinel.o: ../../kernel/core/cycle_sentinel.c ../../kernel/core/cycle_sentinel.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/mora-visual-profile.o: ../../foundation/mora_visual_profile.c ../../foundation/mora_visual_profile.h | $(BUILD_DIR)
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


$(BUILD_DIR)/pci.o: ../../kernel/drivers/pci.c ../../kernel/drivers/pci.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/device-driver-core.o: ../../kernel/drivers/device.c ../../kernel/drivers/device.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/pci-x86-64.o: ../../kernel/drivers/pci_x86_64.c ../../kernel/drivers/pci.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/acpi-mcfg.o: ../../kernel/drivers/acpi_mcfg.c ../../kernel/drivers/acpi_mcfg.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/acpi-madt.o: ../../kernel/drivers/acpi_madt.c ../../kernel/drivers/acpi_madt.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/hw-resources.o: ../../kernel/drivers/hw_resources.c ../../kernel/drivers/hw_resources.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/page-table.o: ../../foundation/page_table.c ../../foundation/page_table.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

clean:
	rm -rf $(BUILD_DIR)

$(BUILD_DIR)/context-switch.o: ../../kernel/arch/x86_64/context_switch.S | $(BUILD_DIR)
	$(CC) --target=x86_64-unknown-none-elf -mno-red-zone -c $< -o $@
