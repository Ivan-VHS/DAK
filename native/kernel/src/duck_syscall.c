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
        !duck_syscall_user_range_valid(frame->user_stack_pointer, 1u))
        return DUCK_SYSCALL_INVALID_USER_CONTEXT;
    if (frame->number >= DUCK_SYSCALL_MAX) return DUCK_SYSCALL_NOT_REGISTERED;
    entry = &table->entries[frame->number];
    if (entry->handler == NULL) return DUCK_SYSCALL_NOT_REGISTERED;
    if ((entry->required_capabilities & caller_capabilities) != entry->required_capabilities)
        return DUCK_SYSCALL_PERMISSION_DENIED;
    *result = (uint64_t)entry->handler(entry->context, caller_id, frame->arguments);
    return DUCK_SYSCALL_OK;
}
