#include "dak/reaper/system.h"

#include <string.h>

#define OP(id, group, label, caps, effect_name) \
    { id, group, label, caps, effect_name }

static const DakSystemOperationInfo OPERATIONS[] = {
    OP(DAK_SYSTEM_PROCESS_SPAWN, DAK_SYSTEM_DOMAIN_PROCESS, "process.spawn", DAK_SYSTEM_CAP_PROCESS_CONTROL, "process.spawn"),
    OP(DAK_SYSTEM_PROCESS_WAIT, DAK_SYSTEM_DOMAIN_PROCESS, "process.wait", DAK_SYSTEM_CAP_PROCESS_INSPECT, "process.wait"),
    OP(DAK_SYSTEM_PROCESS_SIGNAL, DAK_SYSTEM_DOMAIN_PROCESS, "process.signal", DAK_SYSTEM_CAP_PROCESS_CONTROL, "process.signal"),
    OP(DAK_SYSTEM_PROCESS_EXIT, DAK_SYSTEM_DOMAIN_PROCESS, "process.exit", DAK_SYSTEM_CAP_PROCESS_CONTROL, "process.exit"),
    OP(DAK_SYSTEM_PROCESS_CURRENT_ID, DAK_SYSTEM_DOMAIN_PROCESS, "process.current_id", DAK_SYSTEM_CAP_PROCESS_INSPECT, "process.inspect"),
    OP(DAK_SYSTEM_PROCESS_PARENT_ID, DAK_SYSTEM_DOMAIN_PROCESS, "process.parent_id", DAK_SYSTEM_CAP_PROCESS_INSPECT, "process.inspect"),

    OP(DAK_SYSTEM_THREAD_SPAWN, DAK_SYSTEM_DOMAIN_THREAD, "thread.spawn", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.spawn"),
    OP(DAK_SYSTEM_THREAD_JOIN, DAK_SYSTEM_DOMAIN_THREAD, "thread.join", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.join"),
    OP(DAK_SYSTEM_THREAD_DETACH, DAK_SYSTEM_DOMAIN_THREAD, "thread.detach", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.detach"),
    OP(DAK_SYSTEM_THREAD_YIELD, DAK_SYSTEM_DOMAIN_THREAD, "thread.yield", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.schedule"),
    OP(DAK_SYSTEM_THREAD_SLEEP, DAK_SYSTEM_DOMAIN_THREAD, "thread.sleep", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.schedule"),
    OP(DAK_SYSTEM_THREAD_SET_PRIORITY, DAK_SYSTEM_DOMAIN_THREAD, "thread.set_priority", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.priority"),

    OP(DAK_SYSTEM_SYNC_MUTEX_CREATE, DAK_SYSTEM_DOMAIN_SYNC, "sync.mutex_create", DAK_SYSTEM_CAP_SYNC, "sync.create"),
    OP(DAK_SYSTEM_SYNC_MUTEX_LOCK, DAK_SYSTEM_DOMAIN_SYNC, "sync.mutex_lock", DAK_SYSTEM_CAP_SYNC, "sync.block"),
    OP(DAK_SYSTEM_SYNC_MUTEX_UNLOCK, DAK_SYSTEM_DOMAIN_SYNC, "sync.mutex_unlock", DAK_SYSTEM_CAP_SYNC, "sync.mutate"),
    OP(DAK_SYSTEM_SYNC_SEMAPHORE_POST, DAK_SYSTEM_DOMAIN_SYNC, "sync.semaphore_post", DAK_SYSTEM_CAP_SYNC, "sync.signal"),
    OP(DAK_SYSTEM_SYNC_SEMAPHORE_WAIT, DAK_SYSTEM_DOMAIN_SYNC, "sync.semaphore_wait", DAK_SYSTEM_CAP_SYNC, "sync.block"),
    OP(DAK_SYSTEM_SYNC_EVENT_SIGNAL, DAK_SYSTEM_DOMAIN_SYNC, "sync.event_signal", DAK_SYSTEM_CAP_SYNC, "sync.signal"),

    OP(DAK_SYSTEM_FS_OPEN, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.open", DAK_SYSTEM_CAP_FS_HANDLE, "fs.open"),
    OP(DAK_SYSTEM_FS_READ, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.read", DAK_SYSTEM_CAP_FS_READ, "fs.read"),
    OP(DAK_SYSTEM_FS_WRITE, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.write", DAK_SYSTEM_CAP_FS_WRITE, "fs.write"),
    OP(DAK_SYSTEM_FS_SEEK, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.seek", DAK_SYSTEM_CAP_FS_HANDLE, "fs.seek"),
    OP(DAK_SYSTEM_FS_STAT, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.stat", DAK_SYSTEM_CAP_FS_HANDLE, "fs.metadata"),
    OP(DAK_SYSTEM_FS_CLOSE, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.close", DAK_SYSTEM_CAP_FS_HANDLE, "fs.close"),

    OP(DAK_SYSTEM_CLOCK_MONOTONIC_NS, DAK_SYSTEM_DOMAIN_CLOCK, "clock.monotonic_ns", DAK_SYSTEM_CAP_CLOCK, "clock.read"),
    OP(DAK_SYSTEM_CLOCK_REALTIME_NS, DAK_SYSTEM_DOMAIN_CLOCK, "clock.realtime_ns", DAK_SYSTEM_CAP_CLOCK, "clock.read"),
    OP(DAK_SYSTEM_TIMER_CREATE, DAK_SYSTEM_DOMAIN_CLOCK, "timer.create", DAK_SYSTEM_CAP_CLOCK, "timer.create"),
    OP(DAK_SYSTEM_TIMER_WAIT, DAK_SYSTEM_DOMAIN_CLOCK, "timer.wait", DAK_SYSTEM_CAP_CLOCK, "timer.wait"),
    OP(DAK_SYSTEM_SLEEP_UNTIL, DAK_SYSTEM_DOMAIN_CLOCK, "clock.sleep_until", DAK_SYSTEM_CAP_CLOCK, "clock.block"),
    OP(DAK_SYSTEM_DEADLINE_AFTER, DAK_SYSTEM_DOMAIN_CLOCK, "clock.deadline_after", DAK_SYSTEM_CAP_CLOCK, "clock.calculate"),

    OP(DAK_SYSTEM_NET_SOCKET_OPEN, DAK_SYSTEM_DOMAIN_NETWORK, "net.socket_open", DAK_SYSTEM_CAP_NETWORK, "net.open"),
    OP(DAK_SYSTEM_NET_CONNECT, DAK_SYSTEM_DOMAIN_NETWORK, "net.connect", DAK_SYSTEM_CAP_NETWORK, "net.connect"),
    OP(DAK_SYSTEM_NET_SEND, DAK_SYSTEM_DOMAIN_NETWORK, "net.send", DAK_SYSTEM_CAP_NETWORK, "net.write"),
    OP(DAK_SYSTEM_NET_RECEIVE, DAK_SYSTEM_DOMAIN_NETWORK, "net.receive", DAK_SYSTEM_CAP_NETWORK, "net.read"),
    OP(DAK_SYSTEM_NET_SHUTDOWN, DAK_SYSTEM_DOMAIN_NETWORK, "net.shutdown", DAK_SYSTEM_CAP_NETWORK, "net.close"),
    OP(DAK_SYSTEM_NET_RESOLVE, DAK_SYSTEM_DOMAIN_NETWORK, "net.resolve", DAK_SYSTEM_CAP_NETWORK, "net.resolve"),

    OP(DAK_SYSTEM_CRYPTO_RANDOM_FILL, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.random_fill", DAK_SYSTEM_CAP_CRYPTO, "crypto.entropy"),
    OP(DAK_SYSTEM_CRYPTO_SHA256, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.sha256", DAK_SYSTEM_CAP_CRYPTO, "crypto.hash"),
    OP(DAK_SYSTEM_CRYPTO_HMAC_SHA256, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.hmac_sha256", DAK_SYSTEM_CAP_CRYPTO, "crypto.authenticate"),
    OP(DAK_SYSTEM_CRYPTO_CONSTANT_TIME_EQUAL, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.constant_time_equal", DAK_SYSTEM_CAP_CRYPTO, "crypto.compare"),
    OP(DAK_SYSTEM_CRYPTO_ZEROIZE, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.zeroize", DAK_SYSTEM_CAP_CRYPTO, "crypto.erase"),
    OP(DAK_SYSTEM_CRYPTO_KEY_IMPORT, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.key_import", DAK_SYSTEM_CAP_CRYPTO, "crypto.key_import"),

    OP(DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.output.enumerate", DAK_SYSTEM_CAP_DESKTOP_DISPLAY_READ, "desktop.display.read"),
    OP(DAK_SYSTEM_DESKTOP_SURFACE_CREATE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.surface.create", DAK_SYSTEM_CAP_DESKTOP_SURFACE_PRESENT, "desktop.surface.create"),
    OP(DAK_SYSTEM_DESKTOP_SURFACE_COMMIT, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.surface.commit", DAK_SYSTEM_CAP_DESKTOP_SURFACE_PRESENT, "desktop.surface.present"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_CREATE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.create", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE, "desktop.window.create"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_CONFIGURE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.configure", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL, "desktop.window.configure"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_DESTROY, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.destroy", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL, "desktop.window.destroy"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_FOCUS, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.focus", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL, "desktop.window.focus"),
    OP(DAK_SYSTEM_DESKTOP_INPUT_READ, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.input.read", DAK_SYSTEM_CAP_DESKTOP_INPUT_READ, "desktop.input.read"),
    OP(DAK_SYSTEM_DESKTOP_SESSION_SWITCH, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.session.switch", DAK_SYSTEM_CAP_DESKTOP_SESSION_CONTROL, "desktop.session.switch"),
    OP(DAK_SYSTEM_DESKTOP_NOTIFICATION_POST, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.notification.post", DAK_SYSTEM_CAP_DESKTOP_NOTIFICATION_POST, "desktop.notification.post"),

    OP(DAK_SYSTEM_PLATFORM_SNAPSHOT_READ, DAK_SYSTEM_DOMAIN_PLATFORM, "platform.snapshot.read", DAK_SYSTEM_CAP_PLATFORM_READ, "platform.snapshot.read")
};

#undef OP

static void set_error(DakSystemError *error, DakSystemStatus status,
                      DakSystemOperation operation, const char *message) {
    size_t index = 0u;
    if (error == NULL) return;
    error->status = status;
    error->operation = operation;
    if (message == NULL) message = "";
    while (index + 1u < sizeof(error->message) && message[index] != '\0') {
        error->message[index] = message[index];
        ++index;
    }
    error->message[index] = '\0';
}

size_t dak_system_operation_count(void) {
    return sizeof(OPERATIONS) / sizeof(OPERATIONS[0]);
}

const DakSystemOperationInfo *dak_system_operation_at(size_t index) {
    return index < dak_system_operation_count() ? &OPERATIONS[index] : NULL;
}

const DakSystemOperationInfo *dak_system_operation_find(
    DakSystemOperation operation
) {
    size_t index;
    for (index = 0U; index < dak_system_operation_count(); ++index) {
        if (OPERATIONS[index].operation == operation) return &OPERATIONS[index];
    }
    return NULL;
}

DakSystemStatus dak_system_host_validate(
    const DakSystemHost *host,
    DakSystemError *error
) {
    if (host == NULL) {
        set_error(error, DAK_SYSTEM_INVALID_ARGUMENT, DAK_SYSTEM_OP_INVALID,
                  "host is null");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    if (host->abi_version != DAK_SYSTEM_ABI_VERSION ||
        host->struct_size < (uint32_t)sizeof(DakSystemHost)) {
        set_error(error, DAK_SYSTEM_UNSUPPORTED_ABI, DAK_SYSTEM_OP_INVALID,
                  "host ABI version or structure size is unsupported");
        return DAK_SYSTEM_UNSUPPORTED_ABI;
    }
    if (host->dispatch == NULL) {
        set_error(error, DAK_SYSTEM_ADAPTER_UNAVAILABLE, DAK_SYSTEM_OP_INVALID,
                  "no trusted native host adapter is attached");
        return DAK_SYSTEM_ADAPTER_UNAVAILABLE;
    }
    if ((host->granted_capabilities & ~DAK_SYSTEM_CAP_KNOWN_MASK) != 0U) {
        set_error(error, DAK_SYSTEM_INVALID_ARGUMENT, DAK_SYSTEM_OP_INVALID,
                  "host capability mask contains unknown bits");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    set_error(error, DAK_SYSTEM_OK, DAK_SYSTEM_OP_INVALID, "ok");
    return DAK_SYSTEM_OK;
}

DakSystemStatus dak_system_invoke(
    const DakSystemHost *host,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size,
    DakSystemError *error
) {
    const DakSystemOperationInfo *info;
    DakSystemStatus status;
    size_t produced = 0U;
    int host_status;

    if (output_size == NULL) {
        set_error(error, DAK_SYSTEM_INVALID_ARGUMENT, operation,
                  "output_size is required");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    *output_size = 0U;

    status = dak_system_host_validate(host, error);
    if (status != DAK_SYSTEM_OK) {
        if (error != NULL) error->operation = operation;
        return status;
    }

    info = dak_system_operation_find(operation);
    if (info == NULL) {
        set_error(error, DAK_SYSTEM_UNKNOWN_OPERATION, operation,
                  "operation is not registered in system ABI v1");
        return DAK_SYSTEM_UNKNOWN_OPERATION;
    }
    if ((host->granted_capabilities & info->required_capabilities) !=
        info->required_capabilities) {
        set_error(error, DAK_SYSTEM_ACCESS_DENIED, operation,
                  "host did not grant the operation capability");
        return DAK_SYSTEM_ACCESS_DENIED;
    }
    if ((input_size > 0U && input == NULL) ||
        (output_capacity > 0U && output == NULL)) {
        set_error(error, DAK_SYSTEM_INVALID_ARGUMENT, operation,
                  "non-empty buffers require valid pointers");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    if (input_size > DAK_SYSTEM_MAX_IO_BYTES ||
        output_capacity > DAK_SYSTEM_MAX_IO_BYTES) {
        set_error(error, DAK_SYSTEM_IO_LIMIT, operation,
                  "system ABI buffers exceed the one MiB limit");
        return DAK_SYSTEM_IO_LIMIT;
    }

    host_status = host->dispatch(host->context, operation, input, input_size,
                                 output, output_capacity, &produced);
    if (host_status != 0) {
        set_error(error, DAK_SYSTEM_HOST_FAILURE, operation,
                  "host adapter reported an operation failure");
        return DAK_SYSTEM_HOST_FAILURE;
    }
    if (produced > output_capacity) {
        set_error(error, DAK_SYSTEM_HOST_CONTRACT_VIOLATION, operation,
                  "host adapter returned a size larger than output capacity");
        return DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
    }

    *output_size = produced;
    set_error(error, DAK_SYSTEM_OK, operation, "ok");
    return DAK_SYSTEM_OK;
}

const char *dak_system_status_name(DakSystemStatus status) {
    switch (status) {
        case DAK_SYSTEM_OK: return "ok";
        case DAK_SYSTEM_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_SYSTEM_UNSUPPORTED_ABI: return "unsupported-abi";
        case DAK_SYSTEM_UNKNOWN_OPERATION: return "unknown-operation";
        case DAK_SYSTEM_ACCESS_DENIED: return "access-denied";
        case DAK_SYSTEM_IO_LIMIT: return "io-limit";
        case DAK_SYSTEM_HOST_FAILURE: return "host-failure";
        case DAK_SYSTEM_HOST_CONTRACT_VIOLATION: return "host-contract-violation";
        case DAK_SYSTEM_DOMAIN_MISMATCH: return "domain-mismatch";
        case DAK_SYSTEM_ADAPTER_UNAVAILABLE: return "adapter-unavailable";
    }
    return "unknown-status";
}
