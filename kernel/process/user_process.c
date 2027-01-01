#include "user_process.h"
#include "duckos/kernel.h"
#include "dabi64_frame.h"

#include "address_space.h"
#include "gdt.h"
#include "interrupts.h"
#include "dak/reaper/dabi64_process.h"
#include "dak/reaper/system.h"
#include "dakboot/elf64.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "dak/process/user_stack.h"

_Static_assert(sizeof(DakDabi64ProcessFrameV1) == 160u,
               "DABI64 process ABI v1 frame layout changed");

#define DAK_USER_PAGE_SIZE 4096u
#define DAK_USER_MAPPING_LIMIT 8u
#define DAK_DABI64_MAX_WRITE 512u
#define DAK_DABI64_SYSCALL_PLATFORM_SNAPSHOT DAK_SYSTEM_PLATFORM_SNAPSHOT_READ
#define DAK_DABI64_PLATFORM_RESULT_BYTES (DAK_DABI64_PLATFORM_RESULT_I64_COUNT * sizeof(int64_t))
#define DAK_DABI64_PLATFORM_MAX_REQUEST_BYTES 65536u

_Static_assert(DAK_SYSTEM_PROCESS_EXIT == 0x1004,
               "DABI64 process.exit must retain the Reaper System v1 ID");
_Static_assert(DAK_SYSTEM_CONSOLE_WRITE == 0xB001,
               "DABI64 console.write must retain the Reaper System v1 ID");
_Static_assert(DAK_SYSTEM_CAP_CONSOLE_WRITE == (UINT64_C(1) << 21),
               "DABI64 console capability bit must match Reaper System v1");

typedef enum dak_supervised_process_state {
    DAK_SUPERVISED_PROCESS_EMPTY = 0,
    DAK_SUPERVISED_PROCESS_CREATED,
    DAK_SUPERVISED_PROCESS_READY,
    DAK_SUPERVISED_PROCESS_RUNNING,
    DAK_SUPERVISED_PROCESS_EXITED,
    DAK_SUPERVISED_PROCESS_FAILED
} dak_supervised_process_state;

typedef struct dak_supervised_process {
    uint64_t pid;
    uint64_t generation;
    uint64_t capabilities;
    uint64_t platform_sequence;
    int64_t exit_status;
    dak_supervised_process_state state;
    const char *name;
} dak_supervised_process;

/*
 * This is the actual CPL3 INT 0x80 stack image. The processor pushes
 * RIP, CS, RFLAGS, RSP and SS in that order. The official Reaper
 * DakDabi64ProcessFrameV1 instead stores RIP, RFLAGS, RSP, CS, SS.
 * Convert explicitly before validating; never cast one layout to the other.
 */
typedef struct dakos_dabi64_hardware_frame {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rbp;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t user_rip;
    uint64_t user_cs;
    uint64_t user_rflags;
    uint64_t user_rsp;
    uint64_t user_ss;
} dakos_dabi64_hardware_frame;

_Static_assert(sizeof(dakos_dabi64_hardware_frame) == 160u,
               "DABI64 INT 0x80 frame must be 160 bytes");
_Static_assert(offsetof(dakos_dabi64_hardware_frame, rax) == 112u,
               "DABI64 syscall RAX offset mismatch");
_Static_assert(offsetof(dakos_dabi64_hardware_frame, user_rip) == 120u,
               "DABI64 syscall RIP offset mismatch");
_Static_assert(offsetof(dakos_dabi64_hardware_frame, user_cs) == 128u,
               "DABI64 hardware CS offset mismatch");
_Static_assert(offsetof(dakos_dabi64_hardware_frame, user_rflags) == 136u,
               "DABI64 hardware RFLAGS offset mismatch");
_Static_assert(offsetof(dakos_dabi64_hardware_frame, user_rsp) == 144u,
               "DABI64 hardware RSP offset mismatch");
_Static_assert(offsetof(dakos_dabi64_hardware_frame, user_ss) == 152u,
               "DABI64 hardware SS offset mismatch");

static dak_x86_address_space process_space;
static dak_supervised_process current_process;
static uint8_t process_kernel_stack[32768u] __attribute__((aligned(16)));
static uint64_t process_hhdm_offset;
static int process_space_ready;
static DakPlatformProvidersV1 process_platform_providers;
static DakPlatformAuthorityV1 process_platform_authority;
static DakDabi64PlatformSystemContextV1 process_platform_context;
static _Alignas(16) int64_t process_platform_result_storage[DAK_DABI64_PLATFORM_RESULT_I64_COUNT];
static int process_platform_result_allocated;

static void *platform_result_allocate(void *context, uint64_t size, uint64_t alignment)
{
    (void)context;
    if (size != (uint64_t)sizeof(process_platform_result_storage) ||
        alignment == 0u || alignment > 16u ||
        (alignment & (alignment - 1u)) != 0u ||
        process_platform_result_allocated != 0) {
        return NULL;
    }
    process_platform_result_allocated = 1;
    memset(process_platform_result_storage, 0, sizeof(process_platform_result_storage));
    return process_platform_result_storage;
}

static void platform_result_release(void *context, void *allocation)
{
    (void)context;
    if (allocation == process_platform_result_storage &&
        process_platform_result_allocated != 0) {
        memset(process_platform_result_storage, 0, sizeof(process_platform_result_storage));
        process_platform_result_allocated = 0;
    }
}

static void platform_result_log(
    void *context, uint32_t level, const char *message, uint64_t length
)
{
    (void)context;
    (void)level;
    (void)message;
    (void)length;
}

static int initialize_process_platform_authority(
    dak_capability_ledger *ledger,
    dak_capability_principal kernel_authority,
    dakos_frame_allocator *frames
)
{
    const dak_capability_principal caller = {
        UINT64_C(0x100000000) | current_process.pid,
        current_process.generation
    };
    dak_capability_grant grant = {0};
    dak_capability_handle handle = {0};

    if (ledger == NULL || frames == NULL ||
        caller.id == 0u || caller.generation == 0u) {
        return 0;
    }

    memset(&process_platform_providers, 0, sizeof(process_platform_providers));
    process_platform_providers.abi_version = DAK_PLATFORM_ABI_VERSION;
    process_platform_providers.struct_size = (uint32_t)sizeof(process_platform_providers);
    process_platform_providers.generation = 1u;
    process_platform_providers.memory = frames;

    memset(&process_platform_authority, 0, sizeof(process_platform_authority));
    process_platform_authority.abi_version = DAK_PLATFORM_ABI_VERSION;
    process_platform_authority.struct_size = (uint32_t)sizeof(process_platform_authority);
    process_platform_authority.ledger = ledger;
    process_platform_authority.caller = caller;
    process_platform_authority.monotonic_now = 1u;
    process_platform_authority.binding_count = 1u;

    grant.resource_type = DAK_RESOURCE_PLATFORM_INFO;
    grant.object_id = DAK_PLATFORM_OBJECT_MEMORY;
    grant.object_generation = DAK_PLATFORM_PROVIDER_OBJECT_GENERATION;
    grant.rights = DAK_CAP_READ | DAK_CAP_OBSERVE;
    grant.range_begin = 0u;
    grant.range_end = sizeof(DakPlatformSnapshotV1);
    grant.byte_quota = (uint64_t)sizeof(DakPlatformSnapshotV1) * 8u;
    grant.operation_quota = 8u;
    grant.expires_at = UINT64_MAX;

    if (dak_capability_issue_root(
            ledger, kernel_authority, caller, &grant,
            process_platform_authority.monotonic_now, &handle
        ) != DAK_CAPABILITY_OK) {
        return 0;
    }

    process_platform_authority.bindings[0].domain = DAK_PLATFORM_DOMAIN_MEMORY;
    process_platform_authority.bindings[0].active = 1u;
    process_platform_authority.bindings[0].handle = handle;

    memset(&process_platform_context, 0, sizeof(process_platform_context));
    process_platform_context.platform_call.abi_version = DAK_DABI64_PLATFORM_MODULE_ABI;
    process_platform_context.platform_call.struct_size =
        (uint32_t)sizeof(process_platform_context.platform_call);
    process_platform_context.platform_call.authority = &process_platform_authority;
    process_platform_context.platform_call.providers = &process_platform_providers;
    process_platform_context.allocation_context = NULL;
    process_platform_context.allocate = platform_result_allocate;
    process_platform_context.release = platform_result_release;
    process_platform_context.log = platform_result_log;
    process_platform_result_allocated = 0;
    return dak_platform_authority_validate(&process_platform_authority) ==
        DAK_PLATFORM_OK;
}

extern void dakos_x86_enter_user(uint64_t user_rip, uint64_t user_rsp);

static void serial_putc(char value)
{
    const uint16_t port = UINT16_C(0x3f8);
    for (uint32_t spin = 0u; spin < 1000000u; ++spin) {
        uint8_t status;
        __asm__ volatile ("inb %1, %0" : "=a"(status) : "Nd"((uint16_t)(port + 5u)));
        if ((status & 0x20u) != 0u) {
            __asm__ volatile ("outb %0, %1" : : "a"((uint8_t)value), "Nd"(port));
            return;
        }
    }
}

static void serial_write(const char *text)
{
    if (text == NULL) return;
    while (*text != '\0') {
        if (*text == '\n') serial_putc('\r');
        serial_putc(*text++);
    }
}

static void serial_u64(uint64_t value)
{
    char digits[20];
    size_t count = 0u;
    do {
        digits[count++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && count < sizeof(digits));
    while (count != 0u) serial_putc(digits[--count]);
}

static void halt_forever(void) __attribute__((noreturn));
static void halt_forever(void)
{
    for (;;) __asm__ volatile ("cli; hlt");
}

static int add_u64_checked(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || left > UINT64_MAX - right) return 0;
    *out = left + right;
    return 1;
}

static uint64_t align_down_page(uint64_t address)
{
    return address & ~(uint64_t)(DAK_USER_PAGE_SIZE - 1u);
}

static int align_up_page(uint64_t address, uint64_t *out)
{
    if (out == NULL || address > UINT64_MAX - (DAK_USER_PAGE_SIZE - 1u))
        return 0;
    *out = (address + DAK_USER_PAGE_SIZE - 1u) &
        ~(uint64_t)(DAK_USER_PAGE_SIZE - 1u);
    return 1;
}

static void address_key_from_slot(uint32_t slot, dak_address_path *path)
{
    for (uint32_t index = 0u; index < DAK_ADDRESS_FABRIC_LEVELS; ++index)
        path->index[index] = 0u;
    path->offset = 0u;
    path->index[DAK_ADDRESS_FABRIC_LEVELS - 2u] =
        (uint16_t)(slot / DAK_ADDRESS_FABRIC_FANOUT);
    path->index[DAK_ADDRESS_FABRIC_LEVELS - 1u] =
        (uint16_t)(slot % DAK_ADDRESS_FABRIC_FANOUT);
}

static int map_user_page(
    uint32_t slot,
    uint64_t flags,
    uint64_t *linear_address,
    uint64_t *physical_address
)
{
    dak_address_path key = {{0u}, 0u};
    uint64_t mapped = 0u;
    uint64_t physical = 0u;

    address_key_from_slot(slot, &key);
    if (dak_x86_address_space_map(
            &process_space, &key, flags, &mapped
        ) != DAK_X86_ADDRESS_SPACE_OK) {
        return 0;
    }
    if (mapped != DAK_X86_ADDRESS_SPACE_BASE +
            (uint64_t)slot * DAK_USER_PAGE_SIZE ||
        dak_x86_address_space_resolve(
            &process_space, &key, &mapped, &physical, NULL
        ) != DAK_X86_ADDRESS_SPACE_OK) {
        return 0;
    }
    if (linear_address != NULL) *linear_address = mapped;
    if (physical_address != NULL) *physical_address = physical;
    return 1;
}

static int map_elf_load_segments(
    const uint8_t *file,
    size_t file_size,
    const dakboot_elf_image *image,
    uint32_t *mapped_pages,
    uint64_t *entry_out
)
{
    uint64_t expected_virtual = DAK_X86_ADDRESS_SPACE_BASE;
    uint32_t slot = 0u;
    int entry_executable = 0;

    if (file == NULL || image == NULL || mapped_pages == NULL ||
        entry_out == NULL || image->segment_count == 0u) {
        return 0;
    }

    for (size_t segment_index = 0u;
         segment_index < image->segment_count;
         ++segment_index) {
        const dakboot_elf_segment *segment = &image->segments[segment_index];
        uint64_t segment_end;
        uint64_t aligned_end;
        uint64_t page_count;

        if ((segment->virtual_address & (DAK_USER_PAGE_SIZE - 1u)) != 0u ||
            (segment->file_offset & (DAK_USER_PAGE_SIZE - 1u)) != 0u ||
            segment->virtual_address != expected_virtual ||
            segment->file_size > segment->memory_size ||
            !add_u64_checked(
                segment->virtual_address, segment->memory_size, &segment_end
            ) ||
            !align_up_page(segment_end, &aligned_end) ||
            aligned_end <= segment->virtual_address) {
            return 0;
        }

        page_count = (aligned_end - segment->virtual_address) / DAK_USER_PAGE_SIZE;
        if (page_count > (uint64_t)DAK_USER_MAPPING_LIMIT - slot)
            return 0;

        uint64_t permissions = DAK_ADDRESS_READ | DAK_ADDRESS_USER;
        if ((segment->flags & DAKBOOT_ELF64_PF_W) != 0u)
            permissions |= DAK_ADDRESS_WRITE;
        if ((segment->flags & DAKBOOT_ELF64_PF_X) != 0u)
            permissions |= DAK_ADDRESS_EXEC;
        if ((permissions & (DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)) ==
            (DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)) {
            return 0;
        }

        for (uint64_t page = 0u; page < page_count; ++page) {
            uint64_t page_linear = 0u;
            uint64_t page_physical = 0u;
            uint64_t page_virtual = segment->virtual_address +
                page * DAK_USER_PAGE_SIZE;
            uint64_t page_file_begin = page_virtual;
            uint64_t page_file_end = page_virtual + DAK_USER_PAGE_SIZE;
            uint64_t segment_file_end = segment->virtual_address + segment->file_size;

            if (page_file_begin < segment->virtual_address)
                page_file_begin = segment->virtual_address;
            if (page_file_end > segment_file_end)
                page_file_end = segment_file_end;

            if (!map_user_page(
                    slot, permissions, &page_linear, &page_physical
                ) || page_linear != page_virtual) {
                return 0;
            }

            if (page_file_end > page_file_begin) {
                const uint64_t file_offset = segment->file_offset +
                    (page_file_begin - segment->virtual_address);
                const uint64_t destination_offset = page_file_begin - page_virtual;
                const uint64_t copy_size = page_file_end - page_file_begin;
                uint8_t *destination;
                if (file_offset > (uint64_t)file_size ||
                    copy_size > (uint64_t)file_size - file_offset ||
                    page_physical > (uint64_t)UINTPTR_MAX ||
                    process_hhdm_offset > (uint64_t)UINTPTR_MAX - page_physical ||
                    destination_offset > DAK_USER_PAGE_SIZE ||
                    destination_offset > (uint64_t)UINTPTR_MAX -
                        (process_hhdm_offset + page_physical) ||
                    copy_size > DAK_USER_PAGE_SIZE - destination_offset) {
                    return 0;
                }
                destination = (uint8_t *)(uintptr_t)(
                    process_hhdm_offset + page_physical + destination_offset
                );
                const uint8_t *source = file + (size_t)file_offset;
                for (uint64_t byte = 0u; byte < copy_size; ++byte)
                    destination[byte] = source[byte];
            }

            ++slot;
        }

        if ((segment->flags & DAKBOOT_ELF64_PF_X) != 0u &&
            image->entry >= segment->virtual_address &&
            image->entry < segment_end) {
            entry_executable = 1;
        }
        expected_virtual = aligned_end;
    }

    if (!entry_executable || slot == 0u ||
        image->entry < DAK_X86_ADDRESS_SPACE_BASE ||
        image->entry >= expected_virtual) {
        return 0;
    }
    *mapped_pages = slot;
    *entry_out = image->entry;
    return 1;
}

static int user_page_access_valid(uint64_t address, int require_execute)
{
    uint64_t physical = 0u;
    uint64_t flags = 0u;
    const uint64_t page = align_down_page(address);
    if (duckos_page_table_translate(
            &process_space.hardware, page, &physical, &flags
        ) != DUCKOS_PAGE_TABLE_OK) {
        return 0;
    }
    if ((flags & DUCKOS_PAGE_USER) == 0u) return 0;
    if (require_execute != 0 && process_space.supports_nx != 0u &&
        (flags & DUCKOS_PAGE_NX) != 0u) return 0;
    return 1;
}

static int user_range_valid(uint64_t address, uint64_t bytes)
{
    uint64_t end;
    if (!dakos_kernel_dabi64_user_range_valid(address, bytes))
        return 0;
    if (bytes == 0u) return 1;
    if (!add_u64_checked(address, bytes, &end)) return 0;

    uint64_t page = align_down_page(address);
    const uint64_t last_page = align_down_page(end - 1u);
    for (;;) {
        if (!user_page_access_valid(page, 0)) return 0;
        if (page == last_page) break;
        if (page > UINT64_MAX - DAK_USER_PAGE_SIZE) return 0;
        page += DAK_USER_PAGE_SIZE;
    }
    return 1;
}

static int user_range_writable_valid(uint64_t address, uint64_t bytes)
{
    uint64_t end;
    if (!dakos_kernel_dabi64_user_range_valid(address, bytes)) return 0;
    if (bytes == 0u) return 1;
    if (!add_u64_checked(address, bytes, &end)) return 0;

    uint64_t page = align_down_page(address);
    const uint64_t last_page = align_down_page(end - 1u);
    for (;;) {
        uint64_t physical = 0u;
        uint64_t flags = 0u;
        if (duckos_page_table_translate(
                &process_space.hardware, page, &physical, &flags
            ) != DUCKOS_PAGE_TABLE_OK ||
            (flags & (DUCKOS_PAGE_USER | DUCKOS_PAGE_WRITABLE)) !=
                (DUCKOS_PAGE_USER | DUCKOS_PAGE_WRITABLE)) {
            return 0;
        }
        if (page == last_page) break;
        if (page > UINT64_MAX - DAK_USER_PAGE_SIZE) return 0;
        page += DAK_USER_PAGE_SIZE;
    }
    return 1;
}

/* Copies only through translated, user-accessible pages. No user virtual
   pointer is dereferenced directly from CPL0. */
static int copy_user_bytes(
    uint64_t user_address,
    void *kernel_buffer,
    uint64_t length,
    int write_to_user
)
{
    uint8_t *kernel_bytes = (uint8_t *)kernel_buffer;
    if (kernel_buffer == NULL && length != 0u) return 0;
    if (write_to_user != 0) {
        if (!user_range_writable_valid(user_address, length)) return 0;
    } else if (!user_range_valid(user_address, length)) {
        return 0;
    }

    while (length != 0u) {
        uint64_t physical = 0u;
        uint64_t flags = 0u;
        const uint64_t page_offset = user_address &
            (uint64_t)(DAK_USER_PAGE_SIZE - 1u);
        uint64_t chunk = DAK_USER_PAGE_SIZE - page_offset;
        if (chunk > length) chunk = length;

        if (duckos_page_table_translate(
                &process_space.hardware, user_address, &physical, &flags
            ) != DUCKOS_PAGE_TABLE_OK ||
            (flags & DUCKOS_PAGE_USER) == 0u ||
            (write_to_user != 0 && (flags & DUCKOS_PAGE_WRITABLE) == 0u) ||
            physical > (uint64_t)UINTPTR_MAX ||
            process_hhdm_offset > (uint64_t)UINTPTR_MAX - physical) {
            return 0;
        }

        volatile uint8_t *user_bytes =
            (volatile uint8_t *)(uintptr_t)(process_hhdm_offset + physical);
        for (uint64_t index = 0u; index < chunk; ++index) {
            if (write_to_user != 0) {
                user_bytes[index] = kernel_bytes[index];
            } else {
                kernel_bytes[index] = user_bytes[index];
            }
        }

        user_address += chunk;
        kernel_bytes += (size_t)chunk;
        length -= chunk;
    }
    return 1;
}

static int platform_result_valid(
    const DakDabi64PlatformRequestV1 *request,
    const int64_t result[DAK_DABI64_PLATFORM_RESULT_I64_COUNT]
)
{
    if (request == NULL || result == NULL ||
        result[0] != (int64_t)DAK_PLATFORM_ABI_VERSION ||
        result[1] != (int64_t)DAK_PLATFORM_DOMAIN_MEMORY ||
        result[2] != (int64_t)request->request_id ||
        result[3] <= 0 ||
        (uint64_t)result[3] > DAK_PLATFORM_MAX_SAFE_INTEGER ||
        result[4] != 6 ||
        result[11] != 0) {
        return 0;
    }
    for (uint32_t index = 5u; index <= 10u; ++index) {
        if (result[index] < 0 ||
            (uint64_t)result[index] > DAK_PLATFORM_MAX_SAFE_INTEGER) {
            return 0;
        }
    }
    if (result[5] <= 0 ||
        (uint64_t)result[6] > DAK_PLATFORM_MAX_SAFE_INTEGER -
            (uint64_t)result[7] ||
        (uint64_t)result[5] != (uint64_t)result[6] + (uint64_t)result[7] ||
        (uint64_t)result[5] > DAK_PLATFORM_MAX_SAFE_INTEGER -
            (uint64_t)result[8] ||
        (uint64_t)result[9] != (uint64_t)result[5] + (uint64_t)result[8] ||
        result[10] != (int64_t)DAK_FRAME_PAGE_SIZE) {
        return 0;
    }
    return 1;
}

static int invoke_platform_snapshot(
    const dakos_dabi64_hardware_frame *frame,
    uint64_t *result_bytes
)
{
    DakDabi64PlatformRequestV1 request;
    int64_t response[DAK_DABI64_PLATFORM_RESULT_I64_COUNT] = {0};
    DakSystemHost host;
    DakSystemError error = {0};
    size_t output_size = 0u;
    DakSystemStatus status;

    if (frame == NULL || result_bytes == NULL ||
        (current_process.capabilities & DAK_USER_CAP_PLATFORM_READ) == 0u ||
        current_process.platform_sequence == 0u ||
        current_process.platform_sequence == UINT64_MAX ||
        frame->rdx < DAK_DABI64_PLATFORM_RESULT_BYTES ||
        frame->rdx > DAK_DABI64_PLATFORM_MAX_REQUEST_BYTES ||
        !copy_user_bytes(frame->rdi, &request, sizeof(request), 0) ||
        !user_range_writable_valid(frame->rsi, DAK_DABI64_PLATFORM_RESULT_BYTES)) {
        return 0;
    }

    if (request.abi_version != DAK_DABI64_PLATFORM_MODULE_ABI ||
        request.struct_size != (uint32_t)sizeof(request) ||
        request.domain != (uint32_t)DAK_PLATFORM_DOMAIN_MEMORY ||
        request.reserved != 0u || request.request_id == 0u ||
        request.request_id > UINT32_MAX || request.sequence != 0u) {
        return 0;
    }

    /* Capability sequence is kernel-owned. User memory cannot choose or replay it. */
    request.sequence = current_process.platform_sequence;

    host.abi_version = DAK_SYSTEM_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.granted_capabilities =
        (current_process.capabilities & DAK_USER_CAP_PLATFORM_READ) != 0u
            ? DAK_SYSTEM_CAP_PLATFORM_READ : 0u;
    host.context = &process_platform_context;
    host.dispatch = dak_dabi64_platform_system_dispatch;

    status = dak_system_invoke(
        &host,
        DAK_SYSTEM_PLATFORM_SNAPSHOT_READ,
        &request,
        sizeof(request),
        response,
        sizeof(response),
        &output_size,
        &error
    );
    if (status != DAK_SYSTEM_OK || output_size != sizeof(response)) {
        return 0;
    }

    /* dak_system_invoke returned only after the kernel capability reservation
       was committed. Never reuse its sequence, even if user output validation
       fails after the commit. */
    ++current_process.platform_sequence;
    if (!platform_result_valid(&request, response)) return 0;
    if (!copy_user_bytes(
            frame->rsi, response, (uint64_t)output_size, 1)) {
        return 0;
    }

    *result_bytes = (uint64_t)output_size;
    return 1;
}

DakDabi64ProcessStatus dakos_kernel_dabi64_process_frame_validate(
    const DakDabi64ProcessFrameV1 *frame,
    size_t frame_size,
    uint32_t abi_version
)
{
    if (frame == NULL) return DAK_DABI64_PROCESS_INVALID_ARGUMENT;
    if (abi_version != DAK_DABI64_PROCESS_ABI_VERSION)
        return DAK_DABI64_PROCESS_UNSUPPORTED_ABI;
    if (frame_size != sizeof(*frame))
        return DAK_DABI64_PROCESS_MALFORMED_FRAME;
    if (!dakos_kernel_dabi64_user_range_valid(frame->user_rip, 1u) ||
        !dakos_kernel_dabi64_user_range_valid(frame->user_rsp, 1u)) {
        return DAK_DABI64_PROCESS_INVALID_USER_RANGE;
    }
    if ((frame->user_rsp & UINT64_C(0x07)) != 0u ||
        frame->user_cs != DAK_DABI64_USER_CODE_SELECTOR ||
        frame->user_ss != DAK_DABI64_USER_DATA_SELECTOR) {
        return DAK_DABI64_PROCESS_INVALID_USER_RETURN;
    }
    /* IF remains clear for this first BSP-only smoke process. IOPL, NT and VM
       are never admitted from a user return frame. */
    if ((frame->user_rflags & UINT64_C(0x2)) == 0u ||
        (frame->user_rflags & UINT64_C(0x0000000000027200)) != 0u) {
        return DAK_DABI64_PROCESS_INVALID_USER_RETURN;
    }
    return DAK_DABI64_PROCESS_OK;
}

static int serial_write_user(uint64_t user_address, uint64_t length)
{
    while (length != 0u) {
        uint64_t physical = 0u;
        uint64_t flags = 0u;
        uint64_t direct_address;
        const uint64_t page_offset = user_address &
            (uint64_t)(DAK_USER_PAGE_SIZE - 1u);
        uint64_t chunk = DAK_USER_PAGE_SIZE - page_offset;

        if (chunk > length) chunk = length;
        if (duckos_page_table_translate(
                &process_space.hardware, user_address, &physical, &flags
            ) != DUCKOS_PAGE_TABLE_OK ||
            (flags & DUCKOS_PAGE_USER) == 0u ||
            physical < page_offset) {
            return 0;
        }
        const uint64_t physical_page = physical - page_offset;
        if (physical_page > (uint64_t)UINTPTR_MAX ||
            process_hhdm_offset > (uint64_t)UINTPTR_MAX - physical_page ||
            page_offset > (uint64_t)UINTPTR_MAX -
                (process_hhdm_offset + physical_page)) {
            return 0;
        }
        direct_address = process_hhdm_offset + physical_page + page_offset;
        const volatile uint8_t *source =
            (const volatile uint8_t *)(uintptr_t)direct_address;
        for (uint64_t index = 0u; index < chunk; ++index)
            serial_putc((char)source[index]);

        user_address += chunk;
        length -= chunk;
    }
    return 1;
}

static int validate_hardware_frame(
    const dakos_dabi64_hardware_frame *hardware,
    DakDabi64ProcessFrameV1 *official
)
{
    if (hardware == NULL || official == NULL) return 0;
    official->r15 = hardware->r15;
    official->r14 = hardware->r14;
    official->r13 = hardware->r13;
    official->r12 = hardware->r12;
    official->r11 = hardware->r11;
    official->r10 = hardware->r10;
    official->r9 = hardware->r9;
    official->r8 = hardware->r8;
    official->rdi = hardware->rdi;
    official->rsi = hardware->rsi;
    official->rbp = hardware->rbp;
    official->rdx = hardware->rdx;
    official->rcx = hardware->rcx;
    official->rbx = hardware->rbx;
    official->rax = hardware->rax;
    official->user_rip = hardware->user_rip;
    official->user_rflags = hardware->user_rflags;
    official->user_rsp = hardware->user_rsp;
    official->user_cs = hardware->user_cs;
    official->user_ss = hardware->user_ss;

    if (dakos_kernel_dabi64_process_frame_validate(
            official, sizeof(*official), DAK_DABI64_PROCESS_ABI_VERSION
        ) != DAK_DABI64_PROCESS_OK ||
        !user_page_access_valid(official->user_rip, 1) ||
        official->user_rsp == 0u ||
        !user_page_access_valid(official->user_rsp - 1u, 0)) {
        return 0;
    }
    return 1;
}

static void syscall_denied(const char *reason) __attribute__((noreturn));
static void syscall_denied(const char *reason)
{
    serial_write("DAK_DABI64_DENIED reason=");
    serial_write(reason);
    serial_write("\n");
    current_process.state = DAK_SUPERVISED_PROCESS_FAILED;
    halt_forever();
}

void dakos_dabi64_syscall_dispatch(dakos_dabi64_hardware_frame *frame)
{
    DakDabi64ProcessFrameV1 official;
    const DakSystemOperationInfo *operation_info;
    DakSystemOperation operation;

    if (frame == NULL ||
        current_process.state != DAK_SUPERVISED_PROCESS_RUNNING ||
        !validate_hardware_frame(frame, &official)) {
        syscall_denied("invalid-process-frame");
    }

    if (frame->rax > UINT16_MAX) {
        frame->rax = (uint64_t)(int64_t)-38;
        return;
    }
    operation = (DakSystemOperation)frame->rax;
    operation_info = dak_system_operation_find(operation);
    if (operation_info == NULL) {
        frame->rax = (uint64_t)(int64_t)-38;
        return;
    }

    /* Capability requirements are read from the canonical Reaper System
       catalogue. Grants are kernel-owned state, never supplied by user code. */
    if ((current_process.capabilities &
         operation_info->required_capabilities) !=
        operation_info->required_capabilities) {
        frame->rax = (uint64_t)(int64_t)-13;
        return;
    }

    switch (operation) {
    case DAK_SYSTEM_CONSOLE_WRITE:
        if (frame->rdi != 1u) {
            frame->rax = (uint64_t)(int64_t)-9;
            return;
        }
        if (frame->rdx > DAK_DABI64_MAX_WRITE) {
            frame->rax = (uint64_t)(int64_t)-7;
            return;
        }
        if (!user_range_valid(frame->rsi, frame->rdx) ||
            !serial_write_user(frame->rsi, frame->rdx)) {
            frame->rax = (uint64_t)(int64_t)-14;
            return;
        }
        frame->rax = frame->rdx;
        return;

    case DAK_SYSTEM_PROCESS_EXIT:
        current_process.exit_status = (int64_t)frame->rdi;
        current_process.state = DAK_SUPERVISED_PROCESS_EXITED;
        serial_write("DAK_PROCESS_SUPERVISOR pid=");
        serial_u64(current_process.pid);
        serial_write(" state=exited generation=");
        serial_u64(current_process.generation);
        serial_write("\nDAK_USER_PROCESS_EXIT status=");
        serial_u64((uint64_t)current_process.exit_status);
        if (current_process.exit_status == 0) {
            serial_write("\nDAK_STAGE1_SMOKE_OK\n");
        } else {
            serial_write("\nDAK_STAGE1_SMOKE_FAIL\n");
        }
        halt_forever();

    default:
        /* Other registered operations remain unavailable until their kernel
           service adapter is present; registration alone never dispatches. */
        frame->rax = (uint64_t)(int64_t)-38;
        return;
    }
}

dak_user_process_status dak_user_process_run_smoke(
    const void *elf_image,
    size_t elf_size,
    duckos_page_table_space *kernel_space,
    dakos_frame_allocator *frames,
    uint64_t hhdm_offset,
    dak_capability_ledger *capability_ledger,
    dak_capability_principal kernel_authority
)
{
    dakboot_elf_image image = {0};
    uint32_t code_pages = 0u;
    uint64_t entry = 0u;
    uint64_t stack_linear = 0u;
    uint64_t stack_physical = 0u;
    uint64_t user_stack_top;
    uint8_t *stack_memory;
    dak_user_stack_layout_v1 stack_layout = {0};
    static const char *const initial_argv[] = {"dabi64-smoke"};
    static const char *const initial_envp[] = {"DAK_OS=DAK", "DAK_ABI=DABI64/1"};

    if (elf_image == NULL || elf_size == 0u || kernel_space == NULL ||
        frames == NULL || capability_ledger == NULL ||
        kernel_authority.id == 0u || kernel_authority.generation == 0u ||
        process_space_ready != 0) {
        return DAK_USER_PROCESS_INVALID_ARGUMENT;
    }
    current_process.pid = UINT64_C(1);
    current_process.generation = UINT64_C(1);
    current_process.name = "dak-init";
    current_process.state = DAK_SUPERVISED_PROCESS_READY;
    /* This is the final executable admission point; VFS open is not enough. */
    if (!dak_vfs_bav_admit_execute_bytes(
            elf_image, elf_size, current_process.pid)) {
        return DAK_USER_PROCESS_SECURITY_DENIED;
    }
    if (dakboot_elf64_inspect_dabi64(elf_image, elf_size, &image) != DAKBOOT_ELF_OK) {
        return DAK_USER_PROCESS_BAD_ELF;
    }
    if (dak_x86_address_space_init(
            &process_space, kernel_space, frames, hhdm_offset,
            DAK_USER_MAPPING_LIMIT
        ) != DAK_X86_ADDRESS_SPACE_OK) {
        return DAK_USER_PROCESS_OUT_OF_MEMORY;
    }
    process_space_ready = 1;
    process_hhdm_offset = hhdm_offset;

    if (!map_elf_load_segments(
            (const uint8_t *)elf_image, elf_size, &image, &code_pages, &entry
        )) {
        return DAK_USER_PROCESS_UNSUPPORTED_IMAGE;
    }

    if (!map_user_page(
            code_pages,
            DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER,
            &stack_linear,
            &stack_physical
        )) {
        return DAK_USER_PROCESS_OUT_OF_MEMORY;
    }
    (void)stack_physical;
    if (stack_physical > (uint64_t)UINTPTR_MAX ||
        hhdm_offset > (uint64_t)UINTPTR_MAX - stack_physical ||
        DAK_USER_PAGE_SIZE - 1u >
            (uint64_t)UINTPTR_MAX - (hhdm_offset + stack_physical)) {
        return DAK_USER_PROCESS_MAPPING_FAILED;
    }
    stack_memory = (uint8_t *)(uintptr_t)(hhdm_offset + stack_physical);
    if (dak_user_stack_build_v1(
            stack_memory,
            DAK_USER_PAGE_SIZE,
            stack_linear,
            initial_argv,
            sizeof(initial_argv) / sizeof(initial_argv[0]),
            initial_envp,
            sizeof(initial_envp) / sizeof(initial_envp[0]),
            &stack_layout
        ) != DAK_USER_STACK_OK) {
        return DAK_USER_PROCESS_MAPPING_FAILED;
    }
    user_stack_top = stack_layout.stack_pointer;

    if (!dakos_x86_gdt_set_rsp0(
            (uintptr_t)(process_kernel_stack + sizeof(process_kernel_stack))
        )) {
        return DAK_USER_PROCESS_ABI_FAILED;
    }

    current_process.capabilities =
        DAK_SYSTEM_CAP_CONSOLE_WRITE | DAK_SYSTEM_CAP_PROCESS_CONTROL;
    current_process.exit_status = 0;
    current_process.state = DAK_SUPERVISED_PROCESS_READY;
    serial_write("DAK_USER_STACK_READY argc=");
    serial_u64(stack_layout.argument_count);
    serial_write(" envc=");
    serial_u64(stack_layout.environment_count);
    serial_write("\n");
    if (!initialize_process_platform_authority(
            capability_ledger, kernel_authority, frames)) {
        return DAK_USER_PROCESS_CAPABILITY_FAILED;
    }

    if (!duckos_x86_paging_activate_space(&process_space.hardware))
        return DAK_USER_PROCESS_MAPPING_FAILED;
    current_process.state = DAK_SUPERVISED_PROCESS_RUNNING;

    serial_write("DAK_PROCESS_BOOTSTRAP pid=1 generation=1 caps=console.write,process.exit,system.platform.read state=running\n");
    serial_write("DAK_USER_PROCESS_START pid=1 entry=");
    serial_u64(entry);
    serial_write(" stack=");
    serial_u64(user_stack_top);
    serial_write("\nDABI64_DISPATCHER vector=0x80 dpl=3 state=ready\n");

    extern void dakos_x86_enter_user(uint64_t user_rip, uint64_t user_rsp);
    dakos_x86_enter_user(entry, user_stack_top);

    current_process.state = DAK_SUPERVISED_PROCESS_FAILED;
    return DAK_USER_PROCESS_ENTRY_RETURNED;
}
