#include "duck_syscall.h"

static void clear_bytes(void *pointer, size_t length)
{
    uint8_t *bytes = (uint8_t *)pointer;
    size_t index;
    for (index = 0u; index < length; ++index) bytes[index] = 0u;
}

void duck_syscall_table_init(duck_syscall_table *table)
{
    if (table != NULL) clear_bytes(table, sizeof(*table));
}

duck_syscall_status duck_syscall_register(
    duck_syscall_table *table, uint64_t number,
    uint64_t required_capabilities, duck_syscall_handler handler, void *context
)
{
    if (table == NULL || number >= DUCK_SYSCALL_MAX || handler == NULL)
        return DUCK_SYSCALL_INVALID_ARGUMENT;
    if (table->entries[number].handler != NULL) return DUCK_SYSCALL_INVALID_ARGUMENT;
    table->entries[number].handler = handler;
    table->entries[number].context = context;
    table->entries[number].required_capabilities = required_capabilities;
    return DUCK_SYSCALL_OK;
}

int duck_syscall_user_range_valid(uint64_t address, uint64_t length)
{
    if (length == 0u) return address != 0u && address <= DUCK_SYSCALL_USER_TOP;
    if (address == 0u || address > DUCK_SYSCALL_USER_TOP ||
        length - 1u > DUCK_SYSCALL_USER_TOP - address) return 0;
    return 1;
}

duck_syscall_status duck_syscall_dispatch(
    const duck_syscall_table *table,
    const duck_syscall_frame *frame,
    uint64_t caller_id,
    uint64_t caller_capabilities,
    uint64_t *result
)
{
    const duck_syscall_entry *entry;
    if (result != NULL) *result = 0u;
    if (table == NULL || frame == NULL || result == NULL || caller_id == 0u)
        return DUCK_SYSCALL_INVALID_ARGUMENT;
    if (!duck_syscall_user_range_valid(frame->instruction_pointer, 1u) ||
        !duck_syscall_user_range_valid(frame->user_stack_pointer, 1u) ||
        (frame->flags & ((UINT64_C(3) << 12u) |
                         (UINT64_C(1) << 14u) |
                         (UINT64_C(1) << 16u) |
                         (UINT64_C(1) << 17u) |
                         (UINT64_C(1) << 18u) |
                         (UINT64_C(1) << 19u) |
                         (UINT64_C(1) << 20u))) != 0u ||
        (frame->flags & UINT64_C(2)) == 0u)
        return DUCK_SYSCALL_INVALID_USER_CONTEXT;
    if (frame->number >= DUCK_SYSCALL_MAX) return DUCK_SYSCALL_NOT_REGISTERED;
    entry = &table->entries[frame->number];
    if (entry->handler == NULL) return DUCK_SYSCALL_NOT_REGISTERED;
    if ((entry->required_capabilities & caller_capabilities) != entry->required_capabilities)
        return DUCK_SYSCALL_PERMISSION_DENIED;
    *result = (uint64_t)entry->handler(entry->context, caller_id, frame->arguments);
    return DUCK_SYSCALL_OK;
}


static uint64_t sanitize_user_rflags(uint64_t flags)
{
    const uint64_t allowed =
        (UINT64_C(1) << 0u) | (UINT64_C(1) << 2u) |
        (UINT64_C(1) << 4u) | (UINT64_C(1) << 6u) |
        (UINT64_C(1) << 7u) | (UINT64_C(1) << 11u) |
        (UINT64_C(1) << 21u);
    return (flags & allowed) | (UINT64_C(1) << 1u) | (UINT64_C(1) << 9u);
}

uint64_t duck_syscall_arch_dispatch(
    duck_syscall_arch_frame *arch,
    duck_syscall_context *context,
    uint64_t user_stack_pointer
)
{
    duck_syscall_frame frame;
    uint64_t result = 0u;
    duck_syscall_status status;
    if (arch == NULL)
        return (uint64_t)(int64_t)-DUCK_SYSCALL_INVALID_ARGUMENT;

    /* The assembly stub restores this saved word into R11 for SYSRETQ. */
    arch->r11 = sanitize_user_rflags(arch->r11);
    if (context == NULL || context->table == NULL)
        return (uint64_t)(int64_t)-DUCK_SYSCALL_INVALID_ARGUMENT;

    frame.number = arch->rax;
    frame.arguments[0] = arch->rdi;
    frame.arguments[1] = arch->rsi;
    frame.arguments[2] = arch->rdx;
    frame.arguments[3] = arch->r10;
    frame.arguments[4] = arch->r8;
    frame.arguments[5] = arch->r9;
    frame.instruction_pointer = arch->rcx;
    frame.user_stack_pointer = user_stack_pointer;
    frame.flags = arch->r11;
    status = duck_syscall_dispatch(
        context->table, &frame, context->caller_id,
        context->caller_capabilities, &result
    );
    if (status != DUCK_SYSCALL_OK)
        return (uint64_t)(int64_t)-((int64_t)status);
    return result;
}

duck_syscall_status duck_syscall_cpu_enable(
    const duck_syscall_msr_ops *ops,
    uint16_t kernel_code_selector,
    uint16_t user_star_base_selector,
    uint64_t entry_point,
    uint64_t kernel_gs_base,
    uint64_t user_gs_base,
    uint64_t sfmask
)
{
    uint64_t efer = 0u;
    uint64_t star;
    if (ops == NULL || ops->read == NULL || ops->write == NULL ||
        kernel_code_selector == 0u || (kernel_code_selector & 7u) != 0u ||
        (user_star_base_selector & 7u) != 3u ||
        user_star_base_selector > UINT16_C(0xffe0) ||
        entry_point < UINT64_C(0xffff800000000000) ||
        kernel_gs_base < UINT64_C(0xffff800000000000) ||
        (user_gs_base != 0u && !duck_syscall_user_range_valid(user_gs_base, 1u)) ||
        (sfmask & DUCK_SYSCALL_DEFAULT_SFMASK) != DUCK_SYSCALL_DEFAULT_SFMASK)
        return DUCK_SYSCALL_INVALID_ARGUMENT;

    /* STAR high selector is the SYSRET base: SS=base+8, CS=base+16. */
    star = ((uint64_t)user_star_base_selector << 48u) |
        ((uint64_t)kernel_code_selector << 32u);
    if (!ops->read(ops->context, DUCK_SYSCALL_MSR_EFER, &efer))
        return DUCK_SYSCALL_INVALID_ARGUMENT;
    if (!ops->write(ops->context, DUCK_SYSCALL_MSR_STAR, star) ||
        !ops->write(ops->context, DUCK_SYSCALL_MSR_LSTAR, entry_point) ||
        !ops->write(ops->context, DUCK_SYSCALL_MSR_SFMASK, sfmask) ||
        !ops->write(ops->context, DUCK_SYSCALL_MSR_GS_BASE, user_gs_base) ||
        !ops->write(ops->context, DUCK_SYSCALL_MSR_KERNEL_GS_BASE, kernel_gs_base) ||
        !ops->write(ops->context, DUCK_SYSCALL_MSR_EFER, efer | DUCK_SYSCALL_EFER_SCE))
        return DUCK_SYSCALL_INVALID_ARGUMENT;
    return DUCK_SYSCALL_OK;
}
