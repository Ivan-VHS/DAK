#include "syscall_policy.h"
#include <stddef.h>
#define DAK_SYS_WRITE 1u
#define DAK_SYS_READ 2u
#define DAK_SYS_OPEN 3u
#define DAK_SYS_CLOSE 4u
#define DAK_SYS_YIELD 5u
#define DAK_SYS_PROCESS_SPAWN 6u
#define DAK_SYS_PROCESS_WAIT 7u
#define DAK_SYS_IPC_SEND 8u
#define DAK_SYS_IPC_RECEIVE 9u
#define DAK_SYS_SOCKET_CREATE 10u
#define DAK_SYS_SOCKET_CONNECT 11u
#define DAK_SYS_CLOCK_GETTIME 12u
#define DAK_SYS_MEMORY_MAP 13u
static const dak_syscall_descriptor SYSCALLS[] = {
    {DAK_SYS_WRITE, "io.write", DAK_SYSCALL_MATURITY_IMPLEMENTED, DAK_SYSCALL_ARGUMENTS_TRANSFER},
    {DAK_SYS_READ, "io.read", DAK_SYSCALL_MATURITY_IMPLEMENTED, DAK_SYSCALL_ARGUMENTS_TRANSFER},
    {DAK_SYS_OPEN, "fs.open", DAK_SYSCALL_MATURITY_IMPLEMENTED, DAK_SYSCALL_ARGUMENTS_PATH},
    {DAK_SYS_CLOSE, "fs.close", DAK_SYSCALL_MATURITY_IMPLEMENTED, DAK_SYSCALL_ARGUMENTS_DESCRIPTOR},
    {DAK_SYS_YIELD, "scheduler.yield", DAK_SYSCALL_MATURITY_IMPLEMENTED, DAK_SYSCALL_ARGUMENTS_NONE},
    {DAK_SYS_PROCESS_SPAWN, "process.spawn", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_NONE},
    {DAK_SYS_PROCESS_WAIT, "process.wait", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_DESCRIPTOR},
    {DAK_SYS_IPC_SEND, "ipc.send", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_TRANSFER},
    {DAK_SYS_IPC_RECEIVE, "ipc.receive", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_TRANSFER},
    {DAK_SYS_SOCKET_CREATE, "net.socket", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_NONE},
    {DAK_SYS_SOCKET_CONNECT, "net.connect", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_TRANSFER},
    {DAK_SYS_CLOCK_GETTIME, "clock.gettime", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_NONE},
    {DAK_SYS_MEMORY_MAP, "memory.map", DAK_SYSCALL_MATURITY_PLANNED, DAK_SYSCALL_ARGUMENTS_NONE}
};
const dak_syscall_descriptor *dak_syscall_lookup(uint64_t number) {
    size_t index;
    for (index = 0u; index < sizeof SYSCALLS / sizeof SYSCALLS[0]; ++index)
        if (SYSCALLS[index].number == number) return &SYSCALLS[index];
    return NULL;
}
static int user_range_valid(uint64_t address, uint64_t length, uint64_t user_limit) {
    if (length == 0u) return 1;
    return address != 0u && address < user_limit &&
           length <= user_limit - address;
}
dak_syscall_policy_status dak_syscall_validate_arguments(
    uint64_t number, uint64_t arg0, uint64_t arg1, uint64_t arg2,
    uint64_t user_limit, uint64_t maximum_transfer, uint64_t maximum_path_length) {
    const dak_syscall_descriptor *descriptor = dak_syscall_lookup(number);
    if (descriptor == NULL) return DAK_SYSCALL_POLICY_UNKNOWN_SYSCALL;
    if (descriptor->maturity != DAK_SYSCALL_MATURITY_IMPLEMENTED)
        return DAK_SYSCALL_POLICY_NOT_IMPLEMENTED;
    if (user_limit == 0u || maximum_transfer == 0u || maximum_path_length == 0u)
        return DAK_SYSCALL_POLICY_INVALID_ARGUMENT;
    switch (descriptor->argument_rule) {
        case DAK_SYSCALL_ARGUMENTS_TRANSFER:
            if (arg2 > maximum_transfer || !user_range_valid(arg1, arg2, user_limit))
                return DAK_SYSCALL_POLICY_INVALID_ARGUMENT;
            return DAK_SYSCALL_POLICY_OK;
        case DAK_SYSCALL_ARGUMENTS_PATH:
            if (arg1 == 0u || arg1 > maximum_path_length ||
                !user_range_valid(arg0, arg1, user_limit))
                return DAK_SYSCALL_POLICY_INVALID_ARGUMENT;
            return DAK_SYSCALL_POLICY_OK;
        case DAK_SYSCALL_ARGUMENTS_DESCRIPTOR:
            /* Negative descriptor values retain the kernel's EBADF path. */
            return DAK_SYSCALL_POLICY_OK;
        case DAK_SYSCALL_ARGUMENTS_NONE:
            return DAK_SYSCALL_POLICY_OK;
        default:
            return DAK_SYSCALL_POLICY_INVALID_ARGUMENT;
    }
}
const char *dak_syscall_policy_status_name(dak_syscall_policy_status status) {
    switch (status) {
        case DAK_SYSCALL_POLICY_OK: return "ok";
        case DAK_SYSCALL_POLICY_INVALID_ARGUMENT: return "invalid argument";
        case DAK_SYSCALL_POLICY_UNKNOWN_SYSCALL: return "unknown syscall";
        case DAK_SYSCALL_POLICY_NOT_IMPLEMENTED: return "not implemented";
        default: return "unknown syscall policy status";
    }
}
