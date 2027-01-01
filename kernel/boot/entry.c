#include <stddef.h>
#include <stdint.h>

#include "boot_info.h"
#include "product_identity.h"
#include "idt.h"
#include "frame_allocator.h"
#include "invariants.h"
#include "capability_ledger.h"
#include "event_journal.h"
#include "duck/limine_abi.h"
#include "interrupts.h"
#include "../drivers/acpi_mcfg.h"
#include "../drivers/acpi_madt.h"
#include "../drivers/device.h"
#include "../drivers/firmware_inventory.h"
#include "../drivers/pci.h"
#include "../graphics/framebuffer_compositor.h"
#include "../arch/common/cpu_model.h"
#include "../arch/x86_64/cpu.h"
#include "../arch/x86_64/gdt.h"
#include "../arch/x86_64/paging.h"
#include "../arch/x86_64/address_space.h"
#include "../../foundation/rule_epoch.h"
#include "../../foundation/predictive_guard.h"
#include "dak/power_runtime.h"
#include "x86_64_power_discovery.h"

#define SERIAL_PORT 0x3f8u
#define MAX_BOOT_REGIONS DAK_BOOT_MAX_MEMORY_REGIONS
#define DAK_BOOT_AUDIT_RECORDS 32u
#define DAK_BOOT_AUDIT_SUBSYSTEM 1u

enum {
    DAK_BOOT_EVENT_JOURNAL_READY = 1u,
    DAK_BOOT_EVENT_LEDGER_READY = 2u,
    DAK_BOOT_EVENT_GDT_READY = 3u,
    DAK_BOOT_EVENT_IDT_READY = 4u,
    DAK_BOOT_EVENT_INFO_VALIDATED = 5u,
    DAK_BOOT_EVENT_MEMORY_READY = 6u,
    DAK_BOOT_EVENT_INTEGRITY_READY = 7u,
    DAK_BOOT_EVENT_PAGING_READY = 8u,
    DAK_BOOT_EVENT_STAGE1_READY = 9u,
    DAK_BOOT_EVENT_PCI_READY = 10u,
    DAK_BOOT_EVENT_FAILURE = 255u
};

extern unsigned char __kernel_start[];
extern unsigned char __kernel_end[];
extern unsigned char __limine_requests_start[];
extern unsigned char __limine_requests_end[];
extern unsigned char __text_start[];
extern unsigned char __text_end[];
extern unsigned char __rodata_start[];
extern unsigned char __rodata_end[];
extern unsigned char __data_start[];
extern unsigned char __data_end[];
extern unsigned char _binary_dabi64_smoke_elf_start[];
extern unsigned char _binary_dabi64_smoke_elf_end[];

extern const unsigned char dak_dabi64_smoke_start[];
extern const unsigned char dak_dabi64_smoke_end[];

extern const unsigned char dak_dabi64_smoke_start[];
extern const unsigned char dak_dabi64_smoke_end[];

__attribute__((used, section(".limine_requests_start"), aligned(8)))
static volatile uint64_t requests_start[4] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile uint64_t base_revision[3] = LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_bootloader_info_request bootloader_request = {
    .id = LIMINE_BOOTLOADER_INFO_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_firmware_type_request firmware_request = {
    .id = LIMINE_FIRMWARE_TYPE_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_smbios_request smbios_request = {
    .id = LIMINE_SMBIOS_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_dtb_request dtb_request = {
    .id = LIMINE_DTB_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_memmap_request memory_map_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_executable_address_request executable_address_request = {
    .id = LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_stack_size_request stack_size_request = {
    .id = LIMINE_STACK_SIZE_REQUEST_ID,
    .revision = 0,
    .stack_size = 0x40000
};

__attribute__((used, section(".limine_requests_end"), aligned(8)))
static volatile uint64_t requests_end[2] = LIMINE_REQUESTS_END_MARKER;

static DAK_memory_region boot_regions[MAX_BOOT_REGIONS];
static struct limine_framebuffer *active_framebuffer;
static dakos_frame_allocator early_frame_allocator;
static dak_cpu_descriptor boot_cpu_descriptor;
static uint64_t boot_cpu_feature_words[8];
static uint64_t first_frame_phys;
static duckos_page_table_space kernel_page_tables;
static dak_driver_registry boot_driver_registry;
static dak_pci_function boot_pci_functions[DAK_PCI_MAX_FUNCTIONS];
static dak_pci_ecam_allocation boot_pci_ecam_allocations[
    DAK_ACPI_MCFG_MAX_ALLOCATIONS];
static dak_fdt_inventory boot_fdt_inventory;
static dak_rule_registry active_rule_models;
static dak_predictor install_predictor;
static DakProcessorPowerRuntime processor_power_runtime;

/* Boot-only state: interrupts remain disabled and all storage is static. */
static dak_event_journal boot_audit_journal;
static dak_event_record boot_audit_storage[DAK_BOOT_AUDIT_RECORDS];
static dak_capability_ledger boot_capabilities;
static const dak_capability_principal boot_kernel_authority = {
    UINT64_C(1), UINT64_C(1)
};
static uint64_t boot_audit_tick;
static int boot_audit_ready;
static dak_fault_guard_v1 boot_fault_guard;
static int boot_fault_guard_ready;

#define BOOT_SURFACE_MAX_WIDTH 1280u
#define BOOT_SURFACE_MAX_HEIGHT 720u
static uint32_t boot_surface_pixels[BOOT_SURFACE_MAX_WIDTH * BOOT_SURFACE_MAX_HEIGHT];
static duckos_framebuffer_compositor boot_compositor;
static uint32_t boot_surface_width;
static uint32_t boot_surface_height;
static int boot_surface_initialized;
static int boot_mora_scene_rendered;
static duckos_framebuffer_surface boot_surfaces[1];
static dak_text_console boot_text_console;

static inline void port_out8(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t port_in8(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void) {
    port_out8((uint16_t)(SERIAL_PORT + 1u), 0x00u);
    port_out8((uint16_t)(SERIAL_PORT + 3u), 0x80u);
    port_out8((uint16_t)(SERIAL_PORT + 0u), 0x01u);
    port_out8((uint16_t)(SERIAL_PORT + 1u), 0x00u);
    port_out8((uint16_t)(SERIAL_PORT + 3u), 0x03u);
    port_out8((uint16_t)(SERIAL_PORT + 2u), 0xc7u);
    port_out8((uint16_t)(SERIAL_PORT + 4u), 0x0bu);
}

static void serial_putc(char value) {
    for (uint32_t spin = 0u; spin < 1000000u; ++spin) {
        if ((port_in8((uint16_t)(SERIAL_PORT + 5u)) & 0x20u) != 0u) {
            port_out8((uint16_t)SERIAL_PORT, (uint8_t)value);
            return;
        }
    }
}

static void serial_write(const char *text) {
    if (text == NULL) return;
    while (*text != '\0') {
        if (*text == '\n') serial_putc('\r');
        serial_putc(*text++);
    }
}

static void serial_hex(uint64_t value) {
    static const char digits[] = "0123456789abcdef";
    serial_write("0x");
    for (int shift = 60; shift >= 0; shift -= 4) {
        serial_putc(digits[(value >> (uint32_t)shift) & 0x0fu]);
    }
}

static void serial_decimal(uint64_t value) {
    char buffer[21];
    size_t length = 0u;
    do {
        buffer[length++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && length < sizeof(buffer));
    while (length != 0u) serial_putc(buffer[--length]);
}

static int initialize_boot_cpu_profile(void) {
    if (!dak_x86_64_cpu_probe_descriptor(
            &boot_cpu_descriptor,
            boot_cpu_feature_words,
            sizeof(boot_cpu_feature_words) / sizeof(boot_cpu_feature_words[0])
        )) {
        return 0;
    }
    if (!dak_cpu_descriptor_validate(&boot_cpu_descriptor)) return 0;

    serial_write("cpu_arch=x86_64 vendor=");
    serial_write(boot_cpu_descriptor.vendor);
    serial_write(" model=");
    serial_write(boot_cpu_descriptor.model);
    serial_write(" register_bits=");
    serial_decimal(boot_cpu_descriptor.register_bits);
    serial_write(" physical_address_bits=");
    serial_decimal(boot_cpu_descriptor.physical_address_bits);
    serial_write(" virtual_address_bits=");
    serial_decimal(boot_cpu_descriptor.virtual_address_bits);
    serial_write(" logical_cpu_id=");
    serial_decimal(boot_cpu_descriptor.topology.logical_id);
    serial_write(" features[sse2,avx2,avx512f]=");
    serial_putc(dak_cpu_feature_bitmap_test(
        &boot_cpu_descriptor.features, DAK_CPU_FEATURE_X86_SSE2) == 1 ? '1' : '0');
    serial_putc(dak_cpu_feature_bitmap_test(
        &boot_cpu_descriptor.features, DAK_CPU_FEATURE_X86_AVX2) == 1 ? '1' : '0');
    serial_putc(dak_cpu_feature_bitmap_test(
        &boot_cpu_descriptor.features, DAK_CPU_FEATURE_X86_AVX512F) == 1 ? '1' : '0');
    serial_write("\n");
    return 1;
}

static void halt_forever(void) __attribute__((noreturn));
static void halt_forever(void) {
    for (;;) __asm__ volatile ("cli; hlt");
}

static void draw_rect(uint64_t x, uint64_t y, uint64_t width,
                      uint64_t height, uint8_t r, uint8_t g, uint8_t b) {
    const uint32_t pixel = UINT32_C(0xff000000) |
        ((uint32_t)r << 16U) | ((uint32_t)g << 8U) | (uint32_t)b;
    uint64_t row, column;
    if (x >= boot_surface_width || y >= boot_surface_height) return;
    if (width > (uint64_t)boot_surface_width - x)
        width = (uint64_t)boot_surface_width - x;
    if (height > (uint64_t)boot_surface_height - y)
        height = (uint64_t)boot_surface_height - y;
    for (row = 0U; row < height; ++row) {
        uint32_t *destination =
            &boot_surface_pixels[(y + row) * BOOT_SURFACE_MAX_WIDTH + x];
        for (column = 0U; column < width; ++column) {
            destination[column] = pixel;
        }
    }
}

static uint8_t glyph_row(char value, uint8_t row) {
    static const uint8_t alphabet[26][7] = {
        {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
        {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
        {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
        {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
        {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
        {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
        {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
        {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
    };
    static const uint8_t zero[7] = {14,17,19,21,25,17,14};
    if (value >= 'a' && value <= 'z') value = (char)(value - 'a' + 'A');
    if (value >= 'A' && value <= 'Z') return alphabet[(uint8_t)value - (uint8_t)'A'][row];
    if (value == '0') return zero[row];
    return 0u;
}

static void draw_text(
    uint64_t x,
    uint64_t y,
    const char *text,
    uint64_t scale,
    uint8_t r,
    uint8_t g,
    uint8_t b
) {
    if (text == NULL || scale == 0u) return;
    while (*text != '\0') {
        for (uint8_t row = 0u; row < 7u; ++row) {
            const uint8_t bits = glyph_row(*text, row);
            for (uint8_t column = 0u; column < 5u; ++column) {
                if ((bits & (uint8_t)(1u << (4u - column))) == 0u) continue;
                draw_rect(
                    x + (uint64_t)column * scale,
                    y + (uint64_t)row * scale,
                    scale,
                    scale,
                    r, g, b
                );
            }
        }
        x += 6u * scale;
        ++text;
    }
}

static int present_boot_surface(void) {
    return duckos_framebuffer_compositor_present(&boot_compositor) ==
           DUCKOS_FRAMEBUFFER_OK;
}

static int boot_console_write(const char *text) {
    size_t length = 0u;
    if (text == NULL) return 0;
    while (text[length] != '\0' && length <= DAK_TEXT_CONSOLE_MAX_WRITE) {
        ++length;
    }
    if (length > DAK_TEXT_CONSOLE_MAX_WRITE) return 0;
    return dak_text_console_write(&boot_text_console, text, length) ==
           DAK_TEXT_CONSOLE_OK;
}

static void boot_console_write_number(uint64_t value, uint8_t radix) {
    (void)dak_text_console_write_u64(&boot_text_console, value, radix);
}

static void boot_console_write_field(const char *label, uint64_t value, uint8_t radix) {
    (void)boot_console_write(label);
    boot_console_write_number(value, radix);
    (void)boot_console_write("\n");
}

static void populate_boot_console(const dakos_boot_info_v1 *info) {
    uint16_t sample_cell = 0u;
    uint32_t cursor_row = 0u;
    uint32_t cursor_column = 0u;

    if (info == NULL ||
        dak_text_console_clear(&boot_text_console) != DAK_TEXT_CONSOLE_OK) {
        return;
    }
    (void)boot_console_write("DAK KERNEL BOOT\n");
    (void)boot_console_write("PROTOCOL LIMINE\n");
    (void)boot_console_write("BOOT INFO V1 VALIDATED\n");
    boot_console_write_field("FIRMWARE TYPE=", info->flags, 10u);
    boot_console_write_field("MEMORY REGIONS=", info->memory_region_count, 10u);
    boot_console_write_field("KERNEL PHYS=0x", info->kernel_phys_base, 16u);
    boot_console_write_field("KERNEL BYTES=", info->kernel_size, 10u);
    if (info->framebuffer_width != 0u && info->framebuffer_height != 0u) {
        (void)boot_console_write("FRAMEBUFFER ");
        boot_console_write_number(info->framebuffer_width, 10u);
        (void)boot_console_write("X");
        boot_console_write_number(info->framebuffer_height, 10u);
        (void)boot_console_write("X");
        boot_console_write_number(info->framebuffer_bpp, 10u);
        (void)boot_console_write("\n");
    } else {
        (void)boot_console_write("FRAMEBUFFER UNAVAILABLE\n");
    }
    if (dak_text_console_format_cell((uint8_t)'A', 10u, 0u, &sample_cell) ==
        DAK_TEXT_CONSOLE_OK) {
        (void)boot_console_write("SAMPLE CELL=0x0");
        boot_console_write_number(sample_cell, 16u);
        (void)boot_console_write("\n");
    }
    (void)dak_text_console_get_cursor(
        &boot_text_console, &cursor_row, &cursor_column);
    (void)boot_console_write("CURSOR POS ROW=");
    boot_console_write_number(cursor_row, 10u);
    (void)boot_console_write(" COL=");
    boot_console_write_number(cursor_column, 10u);
    (void)boot_console_write("\n");
    (void)boot_console_write("DAK BOOT OK STAGE 1\n");
}

static void boot_console_dump_serial(void) {
    uint32_t row;
    uint16_t first_cell = 0u;
    if (dak_text_console_get_cell(
            &boot_text_console, 0u, 0u, &first_cell) != DAK_TEXT_CONSOLE_OK) {
        return;
    }
    for (row = 0u; row < DAK_TEXT_CONSOLE_ROWS; ++row) {
        uint32_t length = DAK_TEXT_CONSOLE_COLUMNS;
        uint32_t column;
        uint16_t cell = 0u;
        while (length > 0u &&
               dak_text_console_get_cell(
                   &boot_text_console, row, length - 1u, &cell) ==
                   DAK_TEXT_CONSOLE_OK &&
               (uint8_t)(cell & UINT16_C(0x00ff)) == (uint8_t)' ') {
            --length;
        }
        if (length == 0u) continue;
        for (column = 0u; column < length; ++column) {
            if (dak_text_console_get_cell(
                    &boot_text_console, row, column, &cell) == DAK_TEXT_CONSOLE_OK) {
                serial_putc((char)(uint8_t)(cell & UINT16_C(0x00ff)));
            }
        }
        serial_write("\n");
    }
}

static int initialize_boot_console_surface(void) {
    struct limine_framebuffer *fb = active_framebuffer;
    duckos_framebuffer_target target = {0};
    duckos_framebuffer_surface surface = {0};
    uint64_t mapped_bytes;

    if (fb == NULL || fb->address == NULL ||
        fb->memory_model != LIMINE_FRAMEBUFFER_RGB || fb->bpp != 32u ||
        fb->width < 480u || fb->width > 8192u ||
        fb->height < 200u || fb->height > 8192u ||
        fb->pitch == 0u || fb->pitch > UINT32_MAX ||
        fb->height > UINT64_MAX / fb->pitch) {
        return 0;
    }
    mapped_bytes = fb->pitch * fb->height;
    if (mapped_bytes > SIZE_MAX ||
        mapped_bytes > (uint64_t)(UINTPTR_MAX - (uintptr_t)fb->address) ||
        ((uintptr_t)fb->address & (uintptr_t)3u) != 0u) {
        return 0;
    }

    target.pixels = (volatile uint32_t *)fb->address;
    target.mapped_bytes = mapped_bytes;
    target.width = (uint32_t)fb->width;
    target.height = (uint32_t)fb->height;
    target.pitch_bytes = (uint32_t)fb->pitch;
    target.red_mask_size = fb->red_mask_size;
    target.red_mask_shift = fb->red_mask_shift;
    target.green_mask_size = fb->green_mask_size;
    target.green_mask_shift = fb->green_mask_shift;
    target.blue_mask_size = fb->blue_mask_size;
    target.blue_mask_shift = fb->blue_mask_shift;

    boot_surface_width = fb->width > BOOT_SURFACE_MAX_WIDTH ?
        BOOT_SURFACE_MAX_WIDTH : (uint32_t)fb->width;
    boot_surface_height = fb->height > BOOT_SURFACE_MAX_HEIGHT ?
        BOOT_SURFACE_MAX_HEIGHT : (uint32_t)fb->height;

    surface.id = 1u;
    surface.pixels = boot_surface_pixels;
    surface.buffer_bytes = sizeof(boot_surface_pixels);
    surface.width = boot_surface_width;
    surface.height = boot_surface_height;
    surface.pitch_bytes = BOOT_SURFACE_MAX_WIDTH * 4u;
    surface.x = (int32_t)((fb->width - boot_surface_width) / 2u);
    surface.y = (int32_t)((fb->height - boot_surface_height) / 2u);
    surface.z = 0;
    surface.opacity = 255u;
    surface.visible = 1u;

    if (duckos_framebuffer_compositor_init(
            &boot_compositor, &target, boot_surfaces, 1u,
            UINT32_C(0xfff2eee6)) != DUCKOS_FRAMEBUFFER_OK) {
        boot_surface_width = 0u;
        boot_surface_height = 0u;
        return 0;
    }
    if (duckos_framebuffer_surface_add(
            &boot_compositor, &surface) != DUCKOS_FRAMEBUFFER_OK) {
        boot_surface_width = 0u;
        boot_surface_height = 0u;
        return 0;
    }
    boot_surface_initialized = 1;
    return 1;
}

static void draw_boot_screen(void) {
    if (boot_surface_width >= DAK_MORA_KERNEL_MIN_WIDTH &&
        boot_surface_height >= DAK_MORA_KERNEL_MIN_HEIGHT) {
        const dak_mora_kernel_render_status mora_status =
            dak_mora_kernel_shell_render(
                boot_surface_pixels,
                sizeof(boot_surface_pixels) / sizeof(boot_surface_pixels[0]),
                boot_surface_width,
                boot_surface_height,
                BOOT_SURFACE_MAX_WIDTH
            );
        if (mora_status == DAK_MORA_KERNEL_RENDER_OK) {
            boot_mora_scene_rendered = 1;
        } else {
            serial_write("MORA kernel renderer rejected framebuffer: ");
            serial_write(dak_mora_kernel_render_status_name(mora_status));
            serial_write("\n");
        }
    }

    /* Keep the existing text console as the smaller-mode and diagnostic fallback. */
    if (boot_mora_scene_rendered == 0 &&
        dak_framebuffer_console_render_argb32(
            &boot_text_console, boot_surface_pixels,
            sizeof(boot_surface_pixels), boot_surface_width,
            boot_surface_height, BOOT_SURFACE_MAX_WIDTH * 4u) !=
        DAK_FRAMEBUFFER_CONSOLE_OK) {
        serial_write("boot text renderer rejected framebuffer; serial console remains active\n");
        boot_surface_initialized = 0;
        return;
    }

    if (!present_boot_surface()) {
        serial_write("framebuffer compositor present failed; serial console remains active\n");
        boot_surface_initialized = 0;
        boot_mora_scene_rendered = 0;
    }
}


static int memory_type_from_limine(uint64_t source, uint32_t *destination) {
    if (destination == NULL) return 0;
    switch (source) {
        case LIMINE_MEMMAP_USABLE:
            *destination = DAK_MEMORY_USABLE;
            return 1;
        case LIMINE_MEMMAP_RESERVED:
        case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE:
        case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES:
        case LIMINE_MEMMAP_RESERVED_MAPPED:
            *destination = DAK_MEMORY_RESERVED;
            return 1;
        case LIMINE_MEMMAP_ACPI_RECLAIMABLE:
            *destination = DAK_MEMORY_ACPI_RECLAIMABLE;
            return 1;
        case LIMINE_MEMMAP_ACPI_NVS:
            *destination = DAK_MEMORY_ACPI_NVS;
            return 1;
        case LIMINE_MEMMAP_BAD_MEMORY:
            *destination = DAK_MEMORY_BAD;
            return 1;
        case LIMINE_MEMMAP_FRAMEBUFFER:
            *destination = DAK_MEMORY_MMIO;
            return 1;
        default:
            return 0;
    }
}

static int prepare_boot_info(DAK_boot_info_v1 *info) {
    struct limine_memmap_response *map = memory_map_request.response;
    struct limine_executable_address_response *image = executable_address_request.response;
    struct limine_hhdm_response *hhdm = hhdm_request.response;

    if (info == NULL || map == NULL || image == NULL || hhdm == NULL) {
        serial_write("DAK_BOOT_ERROR missing required Limine response\n");
        return 0;
    }
    if (map->entry_count == 0u || map->entry_count > MAX_BOOT_REGIONS ||
        map->entries == NULL) {
        serial_write("DAK_BOOT_ERROR memory map exceeds v1 capacity\n");
        return 0;
    }
    if (image->virtual_base != (uint64_t)(uintptr_t)__kernel_start) {
        serial_write("DAK_BOOT_ERROR kernel virtual base mismatch\n");
        return 0;
    }

    for (uint64_t index = 0u; index < map->entry_count; ++index) {
        const struct limine_memmap_entry *source = map->entries[index];
        if (source == NULL ||
            !memory_type_from_limine(source->type, &boot_regions[index].type)) {
            serial_write("DAK_BOOT_ERROR unsupported memory-map entry\n");
            return 0;
        }
        boot_regions[index].base = source->base;
        boot_regions[index].length = source->length;
        boot_regions[index].flags = 0u;
    }

    info->struct_size = (uint32_t)sizeof(*info);
    info->version = DAK_BOOT_INFO_VERSION;
    info->flags = 0u;
    info->kernel_phys_base = image->physical_base;
    info->kernel_size =
        (uint64_t)(uintptr_t)__kernel_end - (uint64_t)(uintptr_t)__kernel_start;
    info->initramfs_phys_base = 0u;
    info->initramfs_size = 0u;
    info->framebuffer_phys_base = 0u;
    info->framebuffer_size = 0u;
    info->framebuffer_width = 0u;
    info->framebuffer_height = 0u;
    info->framebuffer_pitch = 0u;
    info->framebuffer_bpp = 0u;
    info->memory_region_count = (uint32_t)map->entry_count;
    info->reserved = 0u;

    struct limine_firmware_type_response *firmware = firmware_request.response;
    if (firmware != NULL) info->flags = firmware->firmware_type;

    struct limine_framebuffer_response *fb_response = framebuffer_request.response;
    if (fb_response != NULL && fb_response->framebuffer_count != 0u &&
        fb_response->framebuffers != NULL && fb_response->framebuffers[0] != NULL) {
        active_framebuffer = fb_response->framebuffers[0];
        const struct limine_framebuffer *fb = active_framebuffer;
        if (fb->address == NULL || (uint64_t)(uintptr_t)fb->address < hhdm->offset ||
            fb->width == 0u || fb->height == 0u ||
            fb->width > UINT32_MAX || fb->height > UINT32_MAX ||
            fb->pitch == 0u || fb->pitch > UINT32_MAX ||
            (fb->bpp != 16u && fb->bpp != 24u && fb->bpp != 32u) ||
            fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
            fb->height > UINT64_MAX / fb->pitch) {
            serial_write("DAK_BOOT_ERROR invalid framebuffer response\n");
            return 0;
        }

        info->framebuffer_phys_base =
            (uint64_t)(uintptr_t)fb->address - hhdm->offset;
        info->framebuffer_size = fb->pitch * fb->height;
        info->framebuffer_width = (uint32_t)fb->width;
        info->framebuffer_height = (uint32_t)fb->height;
        info->framebuffer_pitch = (uint32_t)fb->pitch;
        info->framebuffer_bpp = fb->bpp;
    }
    return 1;
}

static int initialize_early_memory(uint32_t memory_region_count) {
    struct limine_hhdm_response *hhdm = hhdm_request.response;
    if (hhdm == NULL) return 0;

    if (DAK_frame_allocator_init(
            &early_frame_allocator,
            boot_regions,
            memory_region_count,
            0x00100000u
        ) != DAK_FRAME_ALLOCATOR_OK) {
        return 0;
    }

    if (DAK_frame_allocator_allocate(
            &early_frame_allocator,
            &first_frame_phys
        ) != DAK_FRAME_ALLOCATOR_OK ||
        !DAK_frame_allocator_accounting_valid(&early_frame_allocator)) {
        return 0;
    }

    const uint64_t original_frame_phys = first_frame_phys;
    if (hhdm->offset > (uint64_t)UINTPTR_MAX ||
        original_frame_phys > (uint64_t)UINTPTR_MAX - hhdm->offset) {
        return 0;
    }

    const uintptr_t mapped_address =
        (uintptr_t)(hhdm->offset + original_frame_phys);
    volatile uint64_t *page = (volatile uint64_t *)mapped_address;
    for (size_t index = 0u;
         index < (size_t)(DAK_FRAME_PAGE_SIZE / sizeof(uint64_t));
         ++index) {
        page[index] = 0u;
    }

    if (duckos_frame_allocator_release(
            &early_frame_allocator, original_frame_phys, 1u
        ) != DUCKOS_FRAME_ALLOCATOR_OK) {
        return 0;
    }

    uint64_t reused_frame_phys = 0u;
    if (duckos_frame_allocator_allocate(
            &early_frame_allocator, &reused_frame_phys
        ) != DUCKOS_FRAME_ALLOCATOR_OK || reused_frame_phys != original_frame_phys) {
        return 0;
    }

    first_frame_phys = reused_frame_phys;
    return early_frame_allocator.allocated_pages == 1u &&
        early_frame_allocator.free_pages + early_frame_allocator.allocated_pages ==
            early_frame_allocator.total_pages;
}

static int protect_kernel_sections(void) {
    uint64_t read_only = DUCKOS_PAGE_PRESENT;
    uint64_t writable = DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE;
    if (duckos_x86_paging_nx_enabled()) {
        read_only |= DUCKOS_PAGE_NX;
        writable |= DUCKOS_PAGE_NX;
    }

    return duckos_x86_paging_protect_range(
            &kernel_page_tables,
            (uint64_t)(uintptr_t)__limine_requests_start,
            (uint64_t)(uintptr_t)__limine_requests_end,
            read_only
        ) &&
        duckos_x86_paging_protect_range(
            &kernel_page_tables,
            (uint64_t)(uintptr_t)__text_start,
            (uint64_t)(uintptr_t)__text_end,
            DUCKOS_PAGE_PRESENT
        ) &&
        duckos_x86_paging_protect_range(
            &kernel_page_tables,
            (uint64_t)(uintptr_t)__rodata_start,
            (uint64_t)(uintptr_t)__rodata_end,
            read_only
        ) &&
        duckos_x86_paging_protect_range(
            &kernel_page_tables,
            (uint64_t)(uintptr_t)__data_start,
            (uint64_t)(uintptr_t)__data_end,
            writable
        );
}

static int verify_kernel_page_permissions(void) {
    uint64_t physical = 0u;
    uint64_t flags = 0u;
    const uint64_t text_address = (uint64_t)(uintptr_t)__text_start;
    const uint64_t rodata_address = (uint64_t)(uintptr_t)__rodata_start;
    const uint64_t data_address = (uint64_t)(uintptr_t)__data_start;

    if (duckos_page_table_translate(
            &kernel_page_tables, text_address, &physical, &flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        (flags & DUCKOS_PAGE_WRITABLE) != 0u) {
        return 0;
    }
    if (duckos_x86_paging_nx_enabled() != 0 &&
        (flags & DUCKOS_PAGE_NX) != 0u) {
        return 0;
    }

    if (duckos_page_table_translate(
            &kernel_page_tables, rodata_address, &physical, &flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        (flags & DUCKOS_PAGE_WRITABLE) != 0u) {
        return 0;
    }
    if (duckos_x86_paging_nx_enabled() != 0 &&
        (flags & DUCKOS_PAGE_NX) == 0u) {
        return 0;
    }

    if (duckos_page_table_translate(
            &kernel_page_tables, data_address, &physical, &flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        (flags & DUCKOS_PAGE_WRITABLE) == 0u) {
        return 0;
    }
    if (duckos_x86_paging_nx_enabled() != 0 &&
        (flags & DUCKOS_PAGE_NX) == 0u) {
        return 0;
    }
    return 1;
}


static int verify_live_page_mapping(void) {
    const uint64_t test_virtual = UINT64_C(0xFFFF900000000000);
    uint64_t test_physical = 0u;
    uint64_t translated = 0u;
    uint64_t flags = 0u;
    const uint64_t map_flags = DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
        (duckos_x86_paging_nx_enabled() ? DUCKOS_PAGE_NX : 0u);

    if (duckos_frame_allocator_allocate(&early_frame_allocator,
                                        &test_physical) != DUCKOS_FRAME_ALLOCATOR_OK) {
        return 0;
    }
    if (duckos_page_table_map(&kernel_page_tables, test_virtual,
                              test_physical, map_flags) != DUCKOS_PAGE_TABLE_OK) {
        (void)duckos_frame_allocator_release(&early_frame_allocator,
                                              test_physical, 1u);
        return 0;
    }

    const int mapped = duckos_page_table_translate(
        &kernel_page_tables, test_virtual, &translated, &flags);
    const int mapping_valid = mapped == DUCKOS_PAGE_TABLE_OK &&
        translated == test_physical &&
        (flags & (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE)) ==
            (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE);

    const int unmapped = duckos_page_table_unmap(&kernel_page_tables, test_virtual);
    const int absent = duckos_page_table_translate(
        &kernel_page_tables, test_virtual, &translated, &flags) ==
        DUCKOS_PAGE_TABLE_NOT_MAPPED;
    const int released = duckos_frame_allocator_release(
        &early_frame_allocator, test_physical, 1u) == DUCKOS_FRAME_ALLOCATOR_OK;
    return mapping_valid && unmapped == DUCKOS_PAGE_TABLE_OK && absent && released;
}

static int verify_128_level_process_address_spaces(void) {
    dak_x86_address_space process_a = {0};
    dak_x86_address_space process_b = {0};
    dak_address_path shared_key = {{0u}, 0u};
    dak_address_path private_key;
    dak_address_path byte_key;
    const uint64_t baseline_pages = early_frame_allocator.allocated_pages;
    const uint64_t hhdm = hhdm_request.response != NULL ?
        hhdm_request.response->offset : 0u;
    const uint64_t user_flags =
        DAK_ADDRESS_READ | DAK_ADDRESS_USER |
        (kernel_page_tables.supports_nx != 0u ?
            DAK_ADDRESS_WRITE : DAK_ADDRESS_EXEC);
    uint64_t address_a = 0u;
    uint64_t address_b = 0u;
    uint64_t address_private = 0u;
    uint64_t physical_a = 0u;
    uint64_t physical_b = 0u;
    uint64_t kernel_physical = 0u;
    uint64_t process_kernel_physical = 0u;
    uint64_t resolved_address = 0u;
    uint64_t resolved_physical = 0u;
    uint64_t user_effective = 0u;
    uint64_t pte_flags = 0u;
    const uint64_t kernel_text =
        (uint64_t)(uintptr_t)__text_start;
    int process_a_ready = 0;
    int process_b_ready = 0;
    int success = 0;

    for (uint32_t depth = 0u; depth < DAK_ADDRESS_FABRIC_LEVELS; ++depth) {
        shared_key.index[depth] =
            (uint16_t)((depth * 29u + 11u) % DAK_ADDRESS_FABRIC_FANOUT);
    }
    private_key = shared_key;
    private_key.index[DAK_ADDRESS_FABRIC_LEVELS - 1u] =
        (uint16_t)((private_key.index[DAK_ADDRESS_FABRIC_LEVELS - 1u] + 1u) %
                   DAK_ADDRESS_FABRIC_FANOUT);

    if (hhdm == 0u ||
        dak_x86_address_space_init(
            &process_a, &kernel_page_tables, &early_frame_allocator, hhdm, 8u
        ) != DAK_X86_ADDRESS_SPACE_OK) {
        goto cleanup;
    }
    process_a_ready = 1;
    if (dak_x86_address_space_init(
            &process_b, &kernel_page_tables, &early_frame_allocator, hhdm, 8u
        ) != DAK_X86_ADDRESS_SPACE_OK) {
        goto cleanup;
    }
    process_b_ready = 1;

    if (process_a.hardware.root_physical == process_b.hardware.root_physical ||
        !duckos_page_table_root_slot_available(
            &kernel_page_tables, DAK_X86_ADDRESS_SPACE_BASE
        )) {
        goto cleanup;
    }

    /* The same 1,164-bit logical key gets the same linear slot but private frames. */
    if (dak_x86_address_space_map(
            &process_a, &shared_key, user_flags, &address_a
        ) != DAK_X86_ADDRESS_SPACE_OK ||
        dak_x86_address_space_map(
            &process_b, &shared_key, user_flags, &address_b
        ) != DAK_X86_ADDRESS_SPACE_OK ||
        address_a != address_b) {
        goto cleanup;
    }

    byte_key = shared_key;
    byte_key.offset = 0x345u;
    if (dak_x86_address_space_resolve(
            &process_a, &byte_key, &resolved_address, &physical_a,
            &user_effective
        ) != DAK_X86_ADDRESS_SPACE_OK ||
        resolved_address != address_a + byte_key.offset ||
        dak_x86_address_space_resolve(
            &process_b, &byte_key, &resolved_address, &physical_b, NULL
        ) != DAK_X86_ADDRESS_SPACE_OK ||
        physical_a == physical_b ||
        (user_effective & DAK_ADDRESS_USER) == 0u) {
        goto cleanup;
    }

    if (duckos_page_table_translate(
            &process_a.hardware, address_a, &resolved_physical, &pte_flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        resolved_physical !=
            (physical_a & ~(uint64_t)(DAK_FRAME_PAGE_SIZE - 1u)) ||
        (pte_flags & DUCKOS_PAGE_USER) == 0u ||
        (((user_effective & DAK_ADDRESS_WRITE) != 0u) !=
         ((pte_flags & DUCKOS_PAGE_WRITABLE) != 0u)) ||
        (kernel_page_tables.supports_nx != 0u &&
         (((user_effective & DAK_ADDRESS_EXEC) == 0u) !=
          ((pte_flags & DUCKOS_PAGE_NX) != 0u)))) {
        goto cleanup;
    }

    /* The supervisor kernel mapping is shared and remains supervisor-only. */
    if (duckos_page_table_translate(
            &kernel_page_tables, kernel_text, &kernel_physical, NULL
        ) != DUCKOS_PAGE_TABLE_OK ||
        duckos_page_table_translate(
            &process_a.hardware, kernel_text, &process_kernel_physical, &pte_flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        process_kernel_physical != kernel_physical ||
        (pte_flags & DUCKOS_PAGE_USER) != 0u ||
        duckos_page_table_translate(
            &process_b.hardware, kernel_text, &process_kernel_physical, &pte_flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        process_kernel_physical != kernel_physical ||
        (pte_flags & DUCKOS_PAGE_USER) != 0u) {
        goto cleanup;
    }

    /* A mapping created in A is absent from B and from the kernel root. */
    if (dak_x86_address_space_map(
            &process_a, &private_key,
            DAK_ADDRESS_READ | DAK_ADDRESS_USER, &address_private
        ) != DAK_X86_ADDRESS_SPACE_OK ||
        dak_x86_address_space_resolve(
            &process_b, &private_key, &resolved_address, &resolved_physical, NULL
        ) != DAK_X86_ADDRESS_SPACE_NOT_MAPPED ||
        duckos_page_table_translate(
            &process_b.hardware, address_private, &resolved_physical, NULL
        ) != DUCKOS_PAGE_TABLE_NOT_MAPPED ||
        duckos_page_table_translate(
            &kernel_page_tables, address_a, &resolved_physical, NULL
        ) != DUCKOS_PAGE_TABLE_NOT_MAPPED ||
        dak_x86_address_space_unmap(&process_a, &private_key) !=
            DAK_X86_ADDRESS_SPACE_OK) {
        goto cleanup;
    }

    /* Exercise real CR3 transitions without changing DABI64 pointer layout. */
    if (dak_x86_address_space_activate(&process_a) != DAK_X86_ADDRESS_SPACE_OK ||
        (duckos_x86_paging_read_cr3() & process_a.hardware.physical_address_mask) != process_a.hardware.root_physical ||
        dak_x86_address_space_activate(&process_b) != DAK_X86_ADDRESS_SPACE_OK ||
        (duckos_x86_paging_read_cr3() & process_b.hardware.physical_address_mask) != process_b.hardware.root_physical ||
        !duckos_x86_paging_activate_space(&kernel_page_tables) ||
        (duckos_x86_paging_read_cr3() & kernel_page_tables.physical_address_mask) != kernel_page_tables.root_physical) {
        goto cleanup;
    }

    success = 1;

cleanup:
    /* Never free an address space while its CR3 is active. */
    if (kernel_page_tables.active == 0u &&
        !duckos_x86_paging_activate_space(&kernel_page_tables)) {
        success = 0;
    }
    if (process_a_ready != 0 &&
        dak_x86_address_space_destroy(&process_a) != DAK_X86_ADDRESS_SPACE_OK) {
        success = 0;
    }
    if (process_b_ready != 0 &&
        dak_x86_address_space_destroy(&process_b) != DAK_X86_ADDRESS_SPACE_OK) {
        success = 0;
    }
    if (early_frame_allocator.allocated_pages != baseline_pages ||
        !dakos_frame_allocator_accounting_valid(&early_frame_allocator)) {
        success = 0;
    }
    return success;
}

static int append_boot_event(uint16_t code, uint8_t severity, const char *message) {
    dak_event_input event = {0};
    size_t length = 0u;

    if (boot_audit_ready == 0 || message == NULL || boot_audit_tick == UINT64_MAX)
        return 0;

    /* Boot-local ordering only; no wall clock or calibrated timer is assumed. */
    event.monotonic_ticks = boot_audit_tick;
    event.subsystem = DAK_BOOT_AUDIT_SUBSYSTEM;
    event.code = code;
    event.severity = severity;

    /* Reject truncation; the journal accepts only printable ASCII messages. */
    while (length + 1u < sizeof(event.message) && message[length] != '\0') {
        event.message[length] = message[length];
        ++length;
    }
    if (message[length] != '\0') return 0;

    if (dak_event_journal_append(&boot_audit_journal, &event, NULL) !=
        DAK_EVENT_JOURNAL_OK) {
        return 0;
    }
    ++boot_audit_tick;
    return 1;
}

static void record_fault_observation(
    uint32_t source,
    uint32_t domain,
    uint64_t raw_code
) {
    dak_fault_observation_v1 observation = {0};
    dak_fault_decision_v1 decision = {0};
    uint64_t logical_ticks = boot_audit_tick;

    if (boot_audit_ready != 0 && source != DAK_FAULT_SOURCE_KERNEL) {
        (void)append_boot_event(
            DAK_BOOT_EVENT_FAILURE,
            DAK_EVENT_CRITICAL,
            "fault policy captured a critical boot event");
        logical_ticks = boot_audit_tick;
    }
    if (logical_ticks == 0u) logical_ticks = 1u;
    if (boot_fault_guard_ready != 0 &&
        logical_ticks < boot_fault_guard.last_observed_ticks) {
        logical_ticks = boot_fault_guard.last_observed_ticks;
    }

    observation.struct_size = (uint32_t)sizeof(observation);
    observation.version = DAK_FAULT_GUARD_VERSION;
    observation.observed_at_ticks = logical_ticks;
    observation.subject_id = UINT64_C(1);
    observation.raw_code = raw_code;
    observation.code_namespace = DAK_FAULT_NS_DUCK_NATIVE;
    observation.source = source;
    observation.domain = domain;
    observation.severity = DAK_FAULT_SEVERITY_FATAL;
    observation.flags = DAK_FAULT_OBSERVATION_HAS_FAULT;

    if (boot_fault_guard_ready != 0 &&
        dak_fault_guard_evaluate(
            &boot_fault_guard,
            &observation,
            &decision
        ) == DAK_FAULT_GUARD_OK) {
        serial_write("DAK_FAULT_GUARD sequence=");
        serial_decimal(decision.sequence);
        serial_write(" source=");
        serial_decimal(decision.source);
        serial_write(" domain=");
        serial_decimal(decision.domain);
        serial_write(" raw=");
        serial_hex(decision.raw_code);
        serial_write(" actions=");
        serial_hex(decision.actions);
        serial_write("\n");
    } else {
        serial_write("DAK_FAULT_GUARD unavailable; preserving fatal halt path\n");
    }
}

static int initialize_boot_security(void) {
    if (dak_event_journal_init(
            &boot_audit_journal,
            boot_audit_storage,
            DAK_BOOT_AUDIT_RECORDS
        ) != DAK_EVENT_JOURNAL_OK) {
        return 0;
    }
    boot_audit_ready = 1;
    if (!append_boot_event(
            DAK_BOOT_EVENT_JOURNAL_READY,
            DAK_EVENT_INFO,
            "boot audit journal initialized")) {
        return 0;
    }

    if (dak_capability_ledger_init(
            &boot_capabilities,
            UINT64_C(1),
            boot_kernel_authority,
            NULL
        ) != DAK_CAPABILITY_OK) {
        (void)append_boot_event(
            DAK_BOOT_EVENT_FAILURE,
            DAK_EVENT_CRITICAL,
            "capability ledger initialization failed");
        return 0;
    }
    return append_boot_event(
        DAK_BOOT_EVENT_LEDGER_READY,
        DAK_EVENT_INFO,
        "capability ledger initialized");
}

static void initialize_kernel_integrity_core(void) {
    /* No model is active at cold boot; install remains denied until verified publication. */
    dak_rule_registry_init(&active_rule_models);
    dak_predictor_init(&install_predictor);
}

static const uint8_t *map_acpi_physical(
    void *opaque,
    uint64_t physical_address,
    size_t length
) {
    uint64_t hhdm_offset;
    uint64_t virtual_address;
    if (opaque == NULL || length == 0u) return NULL;
    hhdm_offset = *(const uint64_t *)opaque;
    if (hhdm_offset > UINT64_MAX - physical_address) return NULL;
    virtual_address = hhdm_offset + physical_address;
    if ((uint64_t)(length - 1u) > UINT64_MAX - virtual_address) return NULL;
    return (const uint8_t *)(uintptr_t)virtual_address;
}

static int initialize_pci_discovery(void) {
    dak_pci_config_ops config_ops;
    dak_pci_binding_summary binding = {0u, 0u, 0u, 0u};
    dak_pci_status scan_status;
    dak_acpi_map_ops acpi_map;
    dak_acpi_madt_info madt_info;
    dak_firmware_map_ops firmware_map;
    dak_smbios_summary smbios_summary;
    dak_firmware_status smbios_status = DAK_FIRMWARE_NOT_FOUND;
    dak_firmware_status fdt_status = DAK_FIRMWARE_NOT_FOUND;
    size_t mcfg_count = 0u;
    size_t ecam_segments = 0u;
    size_t discovered = 0u;
    size_t pcie_devices = 0u;
    uint64_t hhdm_offset = hhdm_request.response != NULL
        ? hhdm_request.response->offset : 0u;

    dak_driver_registry_init(&boot_driver_registry);
    firmware_map.context = &hhdm_offset;
    firmware_map.map = map_acpi_physical;

    if (smbios_request.response != NULL) {
        void *entry_point = smbios_request.response->entry_64 != NULL
            ? smbios_request.response->entry_64
            : smbios_request.response->entry_32;
        if (entry_point != NULL) {
            smbios_status = dak_smbios_discover(
                entry_point, &firmware_map, &smbios_summary);
            if (smbios_status == DAK_FIRMWARE_OK) {
                serial_write("firmware.smbios version=");
                serial_decimal(smbios_summary.major_version);
                serial_putc('.');
                serial_decimal(smbios_summary.minor_version);
                serial_write(" processors=");
                serial_decimal(smbios_summary.processor_count);
                serial_write(" memory_devices=");
                serial_decimal(smbios_summary.memory_device_count);
                serial_write(" manufacturer=");
                serial_write(smbios_summary.system_manufacturer);
                serial_write(" product=");
                serial_write(smbios_summary.product_name);
                serial_write("\n");
            } else {
                serial_write("firmware.smbios status=");
                serial_decimal((uint64_t)(-smbios_status));
                serial_write("\n");
            }
        }
    }

    if (dtb_request.response != NULL && dtb_request.response->dtb_ptr != NULL) {
        const uint8_t *dtb = (const uint8_t *)dtb_request.response->dtb_ptr;
        const uint32_t dtb_length = ((uint32_t)dtb[4] << 24u) |
            ((uint32_t)dtb[5] << 16u) |
            ((uint32_t)dtb[6] << 8u) | (uint32_t)dtb[7];
        if (dtb_length >= 40u && dtb_length <= (2u * 1024u * 1024u)) {
            fdt_status = dak_fdt_discover(
                dtb, dtb_length, &boot_fdt_inventory);
            serial_write("firmware.fdt status=");
            serial_decimal((uint64_t)(fdt_status == DAK_FIRMWARE_OK
                ? 0u : (uint64_t)(-fdt_status)));
            serial_write(" compatible_nodes=");
            serial_decimal(boot_fdt_inventory.count);
            serial_write("\n");
        } else {
            serial_write("firmware.fdt invalid-size\n");
        }
    }

    if (dak_pci_register_builtin_drivers(&boot_driver_registry) != DAK_DRIVER_OK) {
        serial_write("pci.init=failed reason=builtin-driver-registration\n");
        return 0;
    }

    if (rsdp_request.response != NULL &&
        rsdp_request.response->address != NULL &&
        hhdm_request.response != NULL) {
        acpi_map.context = &hhdm_offset;
        acpi_map.map = map_acpi_physical;
        const dak_acpi_mcfg_status mcfg_status = dak_acpi_mcfg_discover(
            rsdp_request.response->address,
            &acpi_map,
            boot_pci_ecam_allocations,
            DAK_ACPI_MCFG_MAX_ALLOCATIONS,
            &mcfg_count
        );
        if (mcfg_status != DAK_ACPI_MCFG_OK &&
            mcfg_status != DAK_ACPI_MCFG_CAPACITY &&
            mcfg_status != DAK_ACPI_MCFG_NOT_FOUND) {
            serial_write("pci.acpi_mcfg=invalid status=");
            serial_decimal((uint64_t)(-mcfg_status));
            serial_write("; using legacy config fallback\n");
            mcfg_count = 0u;
        }
    }

    if (rsdp_request.response != NULL &&
        rsdp_request.response->address != NULL) {
        const dak_acpi_mcfg_status madt_status = dak_acpi_madt_discover(
            rsdp_request.response->address, &acpi_map, &madt_info);
        serial_write("firmware.madt status=");
        serial_decimal(madt_status == DAK_ACPI_MCFG_OK
            ? 0u : (uint64_t)(-madt_status));
        if (madt_status == DAK_ACPI_MCFG_OK) {
            serial_write(" local_apic=");
            serial_hex(madt_info.local_apic_address);
            serial_write(" processors=");
            serial_decimal(madt_info.processor_count);
            serial_write(" ioapics=");
            serial_decimal(madt_info.ioapic_count);
            serial_write(" irq_overrides=");
            serial_decimal(madt_info.override_count);
        }
        serial_write("\n");
    }

    for (size_t index = 0u; index < mcfg_count; ++index) {
        if (boot_pci_ecam_allocations[index].segment == 0u) {
            ++ecam_segments;
        }
    }
    dak_pci_x86_64_config_ops_with_ecam(
        &config_ops,
        &kernel_page_tables,
        hhdm_offset,
        boot_pci_ecam_allocations,
        mcfg_count
    );
    serial_write("pci.ecam segment0_windows=");
    serial_decimal(ecam_segments);
    serial_write(" config_bytes=");
    serial_decimal(config_ops.config_space_size);
    serial_write("\n");

    scan_status = dak_pci_enumerate(
        &config_ops,
        boot_pci_functions,
        DAK_PCI_MAX_FUNCTIONS,
        &discovered
    );
    if (scan_status != DAK_PCI_OK && scan_status != DAK_PCI_CAPACITY) {
        serial_write("pci.scan=failed status=");
        serial_decimal((uint64_t)(-scan_status));
        serial_write("\n");
        return 0;
    }

    if (dak_pci_bind_all(
            &boot_driver_registry,
            boot_pci_functions,
            discovered,
            &binding
        ) != DAK_PCI_OK) {
        serial_write("pci.bind=failed\n");
        return 0;
    }

    for (size_t index = 0u; index < discovered; ++index) {
        if (boot_pci_functions[index].pcie_present != 0u) ++pcie_devices;
    }

    serial_write(ecam_segments != 0u
        ? "pci.scan config=acpi-ecam+legacy-fallback status="
        : "pci.scan config=legacy-type1 status=");
    serial_write(scan_status == DAK_PCI_CAPACITY ? "capacity-limited" : "ok");
    serial_write(" discovered=");
    serial_decimal(binding.discovered);
    serial_write(" pcie_devices=");
    serial_decimal(pcie_devices);
    serial_write(" bound=");
    serial_decimal(binding.bound);
    serial_write(" unbound=");
    serial_decimal(binding.unbound);
    serial_write(" failed=");
    serial_decimal(binding.failed);
    serial_write("\n");

    for (size_t index = 0u; index < discovered; ++index) {
        const dak_pci_function *function = &boot_pci_functions[index];
        const dak_device *device = &function->device;
        serial_write("pci.device bdf=");
        serial_hex(((uint64_t)function->bus << 8u) |
                   ((uint64_t)function->device_number << 3u) |
                   (uint64_t)function->function);
        serial_write(" id=");
        serial_hex(device->id.vendor);
        serial_putc(':');
        serial_hex(device->id.device);
        serial_write(" class=");
        serial_hex(device->id.class_code);
        serial_putc(':');
        serial_hex(device->id.subclass);
        serial_write(" pcie=");
        serial_write(function->pcie_present != 0u ? "yes" : "no");
        if (function->pcie_present != 0u) {
            serial_write(" pcie_type=");
            serial_hex(function->pcie_device_type);
            serial_write(" ext_caps=");
            serial_decimal(function->pcie_extended_capability_count);
        }
        serial_write(" driver=");
        if (device->bound_driver != NULL) {
            const dak_driver *driver = (const dak_driver *)device->bound_driver;
            serial_write(driver->name);
        } else {
            serial_write("unbound");
        }
        serial_write("\n");
    }

    return 1;
}

static void boot_failure(const char *reason) __attribute__((noreturn));
static void boot_failure(const char *reason) {
    serial_write("DAK_BOOT_ERROR ");
    serial_write(reason);
    serial_write("\n");
    (void)boot_console_write("BOOT FAILURE: ");
    (void)boot_console_write(reason);
    (void)boot_console_write("\n");
    if (boot_surface_initialized != 0) {
        if (dak_framebuffer_console_render_argb32(
                &boot_text_console, boot_surface_pixels, sizeof(boot_surface_pixels),
                boot_surface_width, boot_surface_height, BOOT_SURFACE_MAX_WIDTH * 4u) !=
            DAK_FRAMEBUFFER_CONSOLE_OK) {
            boot_surface_initialized = 0;
        } else {
            draw_rect(0u, 0u, boot_surface_width, 12u, 180u, 30u, 30u);
            if (!present_boot_surface()) boot_surface_initialized = 0;
        }
    }
    if (boot_surface_initialized == 0) boot_console_dump_serial();
    halt_forever();
}

static void record_boot_milestone(uint16_t code, const char *message) {
    if (!append_boot_event(code, DAK_EVENT_INFO, message))
        boot_failure("boot audit journal rejected a milestone");
}


static const char *exception_name(uint64_t vector) {
    static const char *const names[DAK_X86_EXCEPTION_COUNT] = {
        "DIVIDE ERROR", "DEBUG", "NON-MASKABLE INTERRUPT", "BREAKPOINT",
        "OVERFLOW", "BOUND RANGE", "INVALID OPCODE", "DEVICE NOT AVAILABLE",
        "DOUBLE FAULT", "COPROCESSOR OVERRUN", "INVALID TSS",
        "SEGMENT NOT PRESENT", "STACK FAULT", "GENERAL PROTECTION",
        "PAGE FAULT", "RESERVED", "X87 FLOATING POINT", "ALIGNMENT CHECK",
        "MACHINE CHECK", "SIMD FLOATING POINT", "VIRTUALIZATION",
        "CONTROL PROTECTION", "RESERVED", "RESERVED", "RESERVED",
        "RESERVED", "RESERVED", "RESERVED", "HYPERVISOR INJECTION",
        "VMM COMMUNICATION", "SECURITY EXCEPTION", "RESERVED"
    };
    return vector < DAK_X86_EXCEPTION_COUNT ? names[vector] : "UNKNOWN";
}

void DAK_x86_exception_dispatch(const DAK_x86_exception_frame *frame) {
    __asm__ volatile ("cli");
    serial_write("\nDAK_EXCEPTION ");
    if (frame == NULL) {
        serial_write("frame=null\n");
    } else {
        serial_write("vector=");
        serial_decimal(frame->vector);
        serial_write(" name=");
        serial_write(exception_name(frame->vector));
        serial_write(" error=");
        serial_hex(frame->error_code);
        if (frame->vector == 14u) {
            uint64_t fault_address;
            __asm__ volatile ("mov %%cr2, %0" : "=r"(fault_address));
            serial_write(" cr2=");
            serial_hex(fault_address);
        }
        serial_write(" rip=");
        serial_hex(frame->rip);
        serial_write(" cs=");
        serial_hex(frame->cs);
        serial_write(" rflags=");
        serial_hex(frame->rflags);
        serial_write("\n");
    }

    if (boot_surface_initialized != 0) {
        draw_rect(0u, 0u, boot_surface_width, 84u, 150u, 22u, 22u);
        draw_text(24u, 20u, "KERNEL EXCEPTION", 3u, 255u, 255u, 255u);
        draw_text(24u, 52u, "SYSTEM HALTED", 2u, 255u, 215u, 0u);
        (void)present_boot_surface();
    }
    halt_forever();
}

static int boot_mark_subsystem_ready(uint16_t subsystem_id) {
    return dak_kernel_system_mark_ready(&boot_system, subsystem_id) == DAK_KERNEL_SYSTEM_OK;
}

static void report_kernel_core(dak_kernel_system_core_id core_id) {
    dak_kernel_system_core_snapshot snapshot;
    if (dak_kernel_system_core_snapshot_get(&boot_system, core_id, &snapshot) != DAK_KERNEL_SYSTEM_OK) {
        serial_write("kernel_core=invalid\n");
        return;
    }
    serial_write("kernel_core=");
    serial_write(snapshot.name);
    serial_write(" state=");
    switch (snapshot.state) {
        case DAK_KERNEL_SUBSYSTEM_DECLARED: serial_write("declared"); break;
        case DAK_KERNEL_SUBSYSTEM_STARTING: serial_write("starting"); break;
        case DAK_KERNEL_SUBSYSTEM_READY: serial_write("ready"); break;
        case DAK_KERNEL_SUBSYSTEM_DEGRADED: serial_write("degraded"); break;
        case DAK_KERNEL_SUBSYSTEM_FAILED: serial_write("failed"); break;
        default: serial_write("invalid"); break;
    }
    serial_write(" ready=");
    serial_decimal((uint64_t)snapshot.ready_count);
    serial_putc('/');
    serial_decimal((uint64_t)snapshot.subsystem_count);
    serial_write(" failed=");
    serial_decimal((uint64_t)snapshot.failed_count);
    serial_write("\n");
}

void _start(void) __attribute__((noreturn));
void _start(void) {
    __asm__ volatile ("cli");
    serial_init();
    if (dak_text_console_init(
            &boot_text_console, DAK_TEXT_LIGHT_GRAY, DAK_TEXT_BLACK) !=
        DAK_TEXT_CONSOLE_OK) {
        boot_failure("could not initialize bounded boot text console");
    }
    serial_write("security=capability-ledger-v1 audit=bounded-memory-journal\n");
    if (!initialize_boot_cpu_profile()) {
        boot_failure("could not enumerate and validate the current CPU");
    }
    if (!dakos_x86_gdt_init()) {
        boot_failure("could not install owned x86_64 GDT/TSS");
    }
    record_boot_milestone(DAK_BOOT_EVENT_GDT_READY, "bootstrap GDT and TSS ready");
    serial_write("gdt=owned tss=loaded rsp0=bootstrap ist=df,nmi,pf\n");
    if (!DAK_x86_interrupts_init()) {
        boot_failure("could not install CPU exception IDT");
    }
    serial_write("exceptions=0..31 idt=loaded maskable_interrupts=disabled\n");
    record_boot_milestone(DAK_BOOT_EVENT_IDT_READY, "CPU exception IDT ready");
    if (!boot_mark_subsystem_ready(DAK_KSUB_INTERRUPT_EXCEPTION_TABLES)) {
        boot_failure("could not register the CPU exception IDT");
    }
    serial_write("exception_ist=double-fault:1 nmi:2 page-fault:3\n");
    serial_write("\nDAK_BOOT begin protocol=limine base_revision=6\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        boot_failure("bootloader does not support required Limine base revision 6");
    }

    struct limine_bootloader_info_response *bootloader = bootloader_request.response;
    if (bootloader != NULL) {
        serial_write("bootloader=");
        serial_write(bootloader->name);
        serial_write(" version=");
        serial_write(bootloader->version);
        serial_write("\n");
    }

    DAK_boot_info_v1 info;
    if (!prepare_boot_info(&info)) {
        boot_failure("could not construct the v1 boot handoff");
    }

    const DAK_boot_info_status validation =
        DAK_boot_info_validate(
            &info,
            boot_regions,
            (size_t)info.memory_region_count
        );
    if (validation != DAK_BOOT_INFO_OK) {
        serial_write("boot-info status=");
        serial_write(DAK_boot_info_status_name(validation));
        serial_write("\n");
        boot_failure("boot handoff validation rejected firmware state");
    }
    (void)boot_console_write("BOOT INFO V1 VALIDATED\n");

    if (!initialize_early_memory(info.memory_region_count)) {
        boot_failure("bootstrap physical frame allocation failed");
    }
    (void)boot_console_write("EARLY FRAME ALLOCATOR READY\n");
    if (!initialize_kernel_integrity_core()) {
        boot_failure("native kernel-integrity core initialization failed");
    }
    if (!initialize_processor_power_runtime()) {
        boot_failure("processor power runtime discovery failed");
    }
    const DakProcessorStatus power_apply_status =
        dak_processor_power_apply(&processor_power_runtime);
    serial_write("processor-power=connected auto_apply=enabled profile=balanced adapters=");
    serial_decimal((uint64_t)processor_power_runtime.adapter_count);
    serial_write(" frequency=discovered thermal=discovered writes=qualification-gated apply=");
    serial_write(dak_processor_status_name(power_apply_status));
    serial_write("\n");

    if (!duckos_x86_paging_takeover(
            &kernel_page_tables,
            &early_frame_allocator,
            hhdm_request.response->offset
        )) {
        boot_failure("could not clone and activate owned x86_64 page tables");
    }
    if (!protect_kernel_sections()) {
        boot_failure("could not establish kernel section page permissions");
    }
    if (!verify_kernel_page_permissions()) {
        boot_failure("kernel text, rodata or data page permissions are invalid");
    }
    if (!verify_live_page_mapping()) {
        boot_failure("live page-table map/protect/unmap smoke test failed");
    }
    if (!verify_128_level_process_address_spaces()) {
        boot_failure("128-level logical address-space isolation verification failed");
    }
    serial_write("[vm] logical-depth=128 private-user-roots=2 shared-kernel-supervisor=verified\\n");

    serial_write("paging=owned-cr3 root=");
    serial_hex(kernel_page_tables.root_physical);
    serial_write(" nx=");
    serial_write(duckos_x86_paging_nx_enabled() ? "enabled" : "unavailable");
    serial_write(" write_protect=enabled vm=map-protect-unmap-verified\n");
    record_boot_milestone(
        DAK_BOOT_EVENT_PAGING_READY,
        "owned page tables and isolated 128-level logical address spaces verified");

    if (!initialize_pci_discovery()) {
        boot_failure("PCI configuration-space discovery failed");
    }
    if (!append_boot_event(
            DAK_BOOT_EVENT_PCI_READY,
            DAK_EVENT_INFO,
            "PCI configuration-space inventory completed")) {
        boot_failure("could not record PCI discovery milestone");
    }

    serial_write("firmware=");
    serial_decimal(info.flags);
    serial_write(" memory_regions=");
    serial_decimal(info.memory_region_count);
    serial_write(" kernel_phys=");
    serial_hex(info.kernel_phys_base);
    serial_write(" kernel_bytes=");
    serial_decimal(info.kernel_size);
    serial_write("\n");

    serial_write("dak-kernel-integrity=initialized rule-model=empty predictor=ready DAKS=v1\n");

    serial_write("memory=early-frame-allocator page_size=4096 usable_pages=");
    serial_decimal(early_frame_allocator.total_pages);
    serial_write(" free_pages=");
    serial_decimal(early_frame_allocator.total_pages - early_frame_allocator.allocated_pages);
    serial_write(" allocated_pages=");
    serial_decimal(early_frame_allocator.allocated_pages);
    serial_write(" reserved_pages=");
    serial_decimal(early_frame_allocator.reserved_pages);
    serial_write(" managed_pages=");
    serial_decimal(early_frame_allocator.managed_pages);
    serial_write(" first_frame_phys=");
    serial_hex(first_frame_phys);
    serial_write(" reuse=verified\n");

    populate_boot_console(&info);
    if (active_framebuffer != NULL && initialize_boot_console_surface()) {
        draw_boot_screen();
    } else {
        boot_surface_initialized = 0;
    }

    serial_write("DAK_BOOT_OK stage=1 handoff=v1 frames=1 processor_power=connected auto_apply=enabled reaper_policy=reference-only\n");
    halt_forever();
}
