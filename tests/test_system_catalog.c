#ifdef NDEBUG
#undef NDEBUG
#endif

#include "dak/reaper/system.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const DakSystemOperationInfo *console_write;
    const DakSystemOperationInfo *process_exit;

    assert(dak_system_operation_count() == 47u);
    assert(dak_system_operation_at(dak_system_operation_count()) == NULL);

    console_write = dak_system_operation_find(DAK_SYSTEM_CONSOLE_WRITE);
    assert(console_write != NULL);
    assert(console_write->domain == DAK_SYSTEM_DOMAIN_CONSOLE);
    assert(console_write->required_capabilities == DAK_SYSTEM_CAP_CONSOLE_WRITE);
    assert(strcmp(console_write->name, "console.write") == 0);
    assert(strcmp(console_write->effect, "console.write") == 0);

    process_exit = dak_system_operation_find(DAK_SYSTEM_PROCESS_EXIT);
    assert(process_exit != NULL);
    assert(process_exit->required_capabilities == DAK_SYSTEM_CAP_PROCESS_CONTROL);
    assert(strcmp(process_exit->name, "process.exit") == 0);

    assert((DAK_SYSTEM_CAP_KNOWN_MASK & DAK_SYSTEM_CAP_CONSOLE_WRITE) != 0u);
    assert(dak_system_operation_find((DakSystemOperation)0x7fffu) == NULL);

    puts("DAK System operation catalogue tests passed");
    return 0;
}
