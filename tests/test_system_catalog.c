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

    assert(dak_system_operation_count() == 68u);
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

    assert(dak_system_operation_find(DAK_SYSTEM_FS_SYNC) != NULL);
    assert(dak_system_operation_find(DAK_SYSTEM_FS_SYNC_DIRECTORY) != NULL);
    assert(dak_system_operation_find(DAK_SYSTEM_FS_ATOMIC_REPLACE) != NULL);
    assert(dak_system_operation_find(DAK_SYSTEM_GPU_DEVICE_ENUMERATE) != NULL);
    assert(dak_system_operation_find(DAK_SYSTEM_GPU_COMMAND_SUBMIT) != NULL);
    assert(dak_system_operation_find(DAK_SYSTEM_AUDIO_DEVICE_ENUMERATE) != NULL);
    assert(dak_system_operation_find(DAK_SYSTEM_AUDIO_STREAM_SUBMIT) != NULL);

    assert(DAK_SYSTEM_CAP_GPU_INFO == (UINT64_C(1) << 17));
    assert(DAK_SYSTEM_CAP_GPU_RESOURCE == (UINT64_C(1) << 18));
    assert(DAK_SYSTEM_CAP_GPU_SUBMIT == (UINT64_C(1) << 19));
    assert(DAK_SYSTEM_CAP_AUDIO_DEVICE == (UINT64_C(1) << 20));
    assert(DAK_SYSTEM_CAP_CONSOLE_WRITE == (UINT64_C(1) << 21));
    assert((DAK_SYSTEM_CAP_KNOWN_MASK & DAK_SYSTEM_CAP_CONSOLE_WRITE) != 0u);
    assert(dak_system_operation_find((DakSystemOperation)0x7fffu) == NULL);

    puts("DAK System operation catalogue tests passed");
    return 0;
}
