CC = clang
LD = ld.lld
BUILD_DIR := build
REAPER_C ?=
REAPER_OSABI_TOOL ?=
REAPER_SOURCE ?= ../../../projects/reaper/targets/dak/freestanding_stage0.rpr
REAPER_ASM := $(BUILD_DIR)/reaper-kernel-policy.S
REAPER_OBJECT := $(BUILD_DIR)/reaper-kernel-policy.o
INCLUDES := -Iinclude -I../../foundation -I../../kernel/core -I../../kernel/include -I../../kernel/net -I../../kernel/drivers -I../../native/kernel/include
CFLAGS := --target=x86_64-unknown-none-elf -std=c11 -O2 -Wall -Wextra -Werror \
	-ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables \
	-mno-red-zone -mcmodel=kernel -mno-mmx -mno-sse -mno-sse2
LDFLAGS := -nostdlib -static -no-pie -z max-page-size=0x1000 -T linker.ld

SOURCES := src/kernel.c src/serial.c src/initramfs.c src/memory.c \
	src/limine_memory.c src/limine_map_contract.c \
	src/boot_trace.c src/device_registry.c src/desktop_services.c \
	src/desktop_bootstrap.c src/duck_cpu_x86_64.c src/duck_pci.c \
	src/duck_pci_legacy.c src/duck_pci_ecam.c src/duck_acpi.c \
	src/duck_pci_resources.c src/duck_dma.c src/duck_scheduler.c \
	src/duck_syscall.c src/duck_apic.c src/duck_xhci.c src/duck_nvme.c \
	src/duck_vfs.c src/hw_resource_runtime.c src/pci_runtime.c src/e1000.c
ASM_SOURCES := arch/x86_64/context_switch.S arch/x86_64/syscall_entry.S
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES)) \
	$(BUILD_DIR)/security-foundation.o $(BUILD_DIR)/security-api.o \
	$(BUILD_DIR)/cycle-sentinel.o $(BUILD_DIR)/desktop-core.o \
	$(BUILD_DIR)/resource-governor.o \
	$(BUILD_DIR)/netstack.o $(BUILD_DIR)/netstack-ipv6.o $(BUILD_DIR)/udp-sockets.o \
	$(BUILD_DIR)/firewall.o $(BUILD_DIR)/firewall-control.o \
	$(BUILD_DIR)/firewall-system.o $(BUILD_DIR)/capability-ledger.o \
	$(BUILD_DIR)/bav-kernel-broker.o $(BUILD_DIR)/crypto-fabric.o \
	$(BUILD_DIR)/bav-bundle.o $(BUILD_DIR)/bav-file-guard.o \
	$(BUILD_DIR)/bav-file-events.o $(BUILD_DIR)/duckos-memory.o $(BUILD_DIR)/duckos-heap.o \
	$(BUILD_DIR)/duckos-process.o $(BUILD_DIR)/duckos-vfs.o $(BUILD_DIR)/duckos-serial.o \
	$(BUILD_DIR)/page-ownership.o $(REAPER_OBJECT)

.PHONY: all clean
all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Reaper owns the stage-zero policy code; the adapter crosses into DABI64
# while remaining a freestanding x86-64 object with no hosted runtime.
$(REAPER_ASM): $(REAPER_SOURCE) | $(BUILD_DIR)
	@test -n "$(REAPER_C)" && test -x "$(REAPER_C)" || { echo "REAPER_C must point to the built native reaper-c compiler" >&2; exit 1; }
	"$(REAPER_C)" --emit-asm --target reaper-freestanding-x86_64-v1 "$<" -o "$@"

$(REAPER_OBJECT): $(REAPER_ASM) | $(BUILD_DIR)
	@test -n "$(REAPER_OSABI_TOOL)" && test -x "$(REAPER_OSABI_TOOL)" || { echo "REAPER_OSABI_TOOL must point to the native Reaper DAK ELF marker" >&2; exit 1; }
	$(CC) --target=x86_64-unknown-none-elf -mno-red-zone -mcmodel=kernel -c "$<" -o "$@"
	"$(REAPER_OSABI_TOOL)" "$@"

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


$(BUILD_DIR)/udp-sockets.o: ../../kernel/net/udp_sockets.c ../../kernel/net/udp_sockets.h ../../kernel/net/firewall.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/firewall.o: ../../kernel/net/firewall.c ../../kernel/net/firewall.h ../../kernel/net/netstack.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/firewall-control.o: ../../kernel/net/firewall_control.c ../../kernel/net/firewall_control.h ../../kernel/core/capability_ledger.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/firewall-system.o: ../../kernel/net/firewall_system.c ../../kernel/net/firewall_system.h ../../kernel/core/capability_ledger.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/capability-ledger.o: ../../kernel/core/capability_ledger.c ../../kernel/core/capability_ledger.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/bav-kernel-broker.o: ../../kernel/security/bav_kernel_broker.c ../../kernel/security/bav_kernel_broker.h ../../kernel/net/firewall_control.h ../../kernel/core/capability_ledger.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/crypto-fabric.o: ../../foundation/crypto_fabric.c ../../foundation/crypto_fabric.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -DDAK_CRYPTO_FREESTANDING $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/bav-bundle.o: ../../kernel/security/bav_bundle.c ../../kernel/security/bav_bundle.h ../../foundation/crypto_fabric.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/bav-file-guard.o: ../../kernel/security/bav_file_guard.c ../../kernel/security/bav_file_guard.h ../../kernel/security/bav_bundle.h ../../native/kernel/include/duck_vfs.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -I../../native/kernel/include -c $< -o $@

$(BUILD_DIR)/bav-file-events.o: ../../kernel/security/bav_file_events.c ../../kernel/security/bav_file_events.h ../../kernel/security/bav_file_guard.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/duckos-memory.o: ../../kernel/src/memory.c ../../kernel/include/duckos/kernel.h ../../kernel/include/duckos/arch_x86_64.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/duckos-heap.o: ../../kernel/src/heap.c ../../kernel/include/duckos/kernel.h ../../foundation/heap_math.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/duckos-process.o: ../../kernel/src/process.c ../../kernel/include/duckos/kernel.h ../../kernel/include/duckos/arch_x86_64.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/duckos-vfs.o: ../../kernel/src/vfs.c ../../kernel/include/duckos/kernel.h ../../kernel/security/bav_file_guard.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/duckos-serial.o: ../../kernel/src/serial.c ../../kernel/include/duckos/kernel.h ../../kernel/include/duckos/arch_x86_64.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/page-ownership.o: ../../kernel/core/page_ownership.c ../../kernel/core/page_ownership.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/memory.o: src/memory.c include/runtime_memory.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/resource-governor.o: ../../foundation/resource_governor.c ../../foundation/resource_governor.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/desktop-core.o: ../../kernel/core/desktop_core.c ../../kernel/core/desktop_core.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@


$(BUILD_DIR)/netstack.o: ../../kernel/net/netstack.c ../../kernel/net/netstack.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/netstack-ipv6.o: ../../kernel/net/netstack_ipv6.c ../../kernel/net/netstack.h | $(BUILD_DIR)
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
