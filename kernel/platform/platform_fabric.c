#include "platform_fabric.h"

#include <string.h>

#define OP(id_, name_, resource_, rights_) \
    { (id_), (name_), (uint32_t)(resource_), (uint64_t)(rights_) }

static const dak_platform_operation_info OPERATIONS[] = {
    OP(DAK_PLATFORM_CLOCK_MONOTONIC, "clock.monotonic", DAK_RESOURCE_CLOCK, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_RTC_READ, "clock.rtc.read", DAK_RESOURCE_CLOCK, DAK_CAP_READ),
    OP(DAK_PLATFORM_PROCESS_CREATE, "process.create", DAK_RESOURCE_PROCESS, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_PROCESS_EXIT, "process.exit", DAK_RESOURCE_PROCESS, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_PROCESS_WAIT, "process.wait", DAK_RESOURCE_PROCESS, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_THREAD_CREATE, "thread.create", DAK_RESOURCE_THREAD, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_THREAD_JOIN, "thread.join", DAK_RESOURCE_THREAD, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_THREAD_SET_PRIORITY, "thread.set_priority", DAK_RESOURCE_THREAD, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_SCHEDULER_YIELD, "scheduler.yield", DAK_RESOURCE_CPU_SET, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_TASK_SUBMIT, "scheduler.submit", DAK_RESOURCE_CPU_SET, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_TASK_CANCEL, "scheduler.cancel", DAK_RESOURCE_CPU_SET, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_VM_MAP, "memory.map", DAK_RESOURCE_MEMORY, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_VM_UNMAP, "memory.unmap", DAK_RESOURCE_MEMORY, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_VM_PROTECT, "memory.protect", DAK_RESOURCE_MEMORY, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_FILE_OPEN, "filesystem.open", DAK_RESOURCE_STORAGE, DAK_CAP_READ),
    OP(DAK_PLATFORM_FILE_READ, "filesystem.read", DAK_RESOURCE_STORAGE, DAK_CAP_READ),
    OP(DAK_PLATFORM_FILE_WRITE, "filesystem.write", DAK_RESOURCE_STORAGE, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_FILE_CLOSE, "filesystem.close", DAK_RESOURCE_STORAGE, DAK_CAP_READ),
    OP(DAK_PLATFORM_FILESYSTEM_MOUNT, "filesystem.mount", DAK_RESOURCE_STORAGE, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_FILESYSTEM_SYNC, "filesystem.sync", DAK_RESOURCE_STORAGE, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_SOCKET_OPEN, "network.socket_open", DAK_RESOURCE_NETWORK, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_SOCKET_CONNECT, "network.connect", DAK_RESOURCE_NETWORK, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_SOCKET_SEND, "network.send", DAK_RESOURCE_NETWORK, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_SOCKET_RECEIVE, "network.receive", DAK_RESOURCE_NETWORK, DAK_CAP_READ),
    OP(DAK_PLATFORM_SOCKET_CLOSE, "network.close", DAK_RESOURCE_NETWORK, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_IPC_CREATE, "ipc.create", DAK_RESOURCE_IPC_ENDPOINT, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_IPC_SEND, "ipc.send", DAK_RESOURCE_IPC_ENDPOINT, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_IPC_RECEIVE, "ipc.receive", DAK_RESOURCE_IPC_ENDPOINT, DAK_CAP_READ),
    OP(DAK_PLATFORM_IPC_CLOSE, "ipc.close", DAK_RESOURCE_IPC_ENDPOINT, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_SERVICE_REGISTER, "service.register", DAK_RESOURCE_SERVICE, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_SERVICE_START, "service.start", DAK_RESOURCE_SERVICE, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_SERVICE_STOP, "service.stop", DAK_RESOURCE_SERVICE, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_CONFIG_READ, "system.config_read", DAK_RESOURCE_CONFIG, DAK_CAP_READ),
    OP(DAK_PLATFORM_CONFIG_WRITE, "system.config_write", DAK_RESOURCE_CONFIG, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_DEVICE_ENUMERATE, "device.enumerate", DAK_RESOURCE_DEVICE, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_DEVICE_OPEN, "device.open", DAK_RESOURCE_DEVICE, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_DRIVER_BIND, "driver.bind", DAK_RESOURCE_DEVICE, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_MMIO_READ, "device.mmio_read", DAK_RESOURCE_MMIO, DAK_CAP_READ),
    OP(DAK_PLATFORM_MMIO_WRITE, "device.mmio_write", DAK_RESOURCE_MMIO, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_DMA_MAP, "device.dma_map", DAK_RESOURCE_DMA, DAK_CAP_WRITE | DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_DMA_UNMAP, "device.dma_unmap", DAK_RESOURCE_DMA, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_IRQ_BIND, "interrupt.bind", DAK_RESOURCE_IRQ, DAK_CAP_INTERRUPT | DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_IRQ_ACK, "interrupt.ack", DAK_RESOURCE_IRQ, DAK_CAP_INTERRUPT),
    OP(DAK_PLATFORM_GPU_BUFFER_CREATE, "gpu.buffer_create", DAK_RESOURCE_GRAPHICS, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_GPU_BUFFER_DESTROY, "gpu.buffer_destroy", DAK_RESOURCE_GRAPHICS, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_GPU_SUBMIT, "gpu.submit", DAK_RESOURCE_GRAPHICS, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_SHADER_COMPILE, "gpu.shader_compile", DAK_RESOURCE_GRAPHICS, DAK_CAP_EXECUTE),
    OP(DAK_PLATFORM_AUDIO_STREAM_OPEN, "audio.stream_open", DAK_RESOURCE_AUDIO, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_AUDIO_SUBMIT, "audio.submit", DAK_RESOURCE_AUDIO, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_AUDIO_STREAM_CLOSE, "audio.stream_close", DAK_RESOURCE_AUDIO, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_VIDEO_DECODE, "video.decode", DAK_RESOURCE_VIDEO, DAK_CAP_SUBMIT),
    OP(DAK_PLATFORM_CRYPTO_HASH, "crypto.hash", DAK_RESOURCE_CRYPTO, DAK_CAP_EXECUTE),
    OP(DAK_PLATFORM_SIGNATURE_VERIFY, "crypto.signature_verify", DAK_RESOURCE_CRYPTO, DAK_CAP_EXECUTE),
    OP(DAK_PLATFORM_SECURE_BOOT_VERIFY, "boot.signature_verify", DAK_RESOURCE_FIRMWARE, DAK_CAP_READ | DAK_CAP_EXECUTE),
    OP(DAK_PLATFORM_LIBRARY_LOAD, "runtime.library_load", DAK_RESOURCE_MODULE, DAK_CAP_EXECUTE),
    OP(DAK_PLATFORM_SYMBOL_RESOLVE, "runtime.symbol_resolve", DAK_RESOURCE_MODULE, DAK_CAP_READ),
    OP(DAK_PLATFORM_DEBUG_SYMBOLIZE, "debug.symbolize", DAK_RESOURCE_DEBUG, DAK_CAP_READ),
    OP(DAK_PLATFORM_STACK_TRACE, "debug.stack_trace", DAK_RESOURCE_DEBUG, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_LOG_APPEND, "system.log_append", DAK_RESOURCE_EVENT_STREAM, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_TELEMETRY_EMIT, "runtime.telemetry_emit", DAK_RESOURCE_TELEMETRY, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_PROFILE_MARK, "runtime.profile_mark", DAK_RESOURCE_TELEMETRY, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_POWER_QUERY, "power.query", DAK_RESOURCE_POWER, DAK_CAP_OBSERVE),
    OP(DAK_PLATFORM_POWER_REQUEST, "power.request", DAK_RESOURCE_POWER, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_SENSOR_READ, "device.sensor_read", DAK_RESOURCE_SENSOR, DAK_CAP_READ),
    OP(DAK_PLATFORM_BIOMETRIC_AUTH, "security.biometric_auth", DAK_RESOURCE_BIOMETRIC, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_SMARTCARD_READ, "security.smartcard_read", DAK_RESOURCE_SMARTCARD, DAK_CAP_READ),
    OP(DAK_PLATFORM_VM_CREATE, "virtualization.vm_create", DAK_RESOURCE_VIRTUAL_MACHINE, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_VM_START, "virtualization.vm_start", DAK_RESOURCE_VIRTUAL_MACHINE, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_CONTAINER_NAMESPACE_CREATE, "container.namespace_create", DAK_RESOURCE_CONTAINER, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_PACKAGE_INSTALL, "package.install", DAK_RESOURCE_PACKAGE, DAK_CAP_MANAGE | DAK_CAP_WRITE),
    OP(DAK_PLATFORM_PACKAGE_UPDATE, "package.update", DAK_RESOURCE_PACKAGE, DAK_CAP_MANAGE | DAK_CAP_WRITE),
    OP(DAK_PLATFORM_BACKUP_CREATE, "storage.backup_create", DAK_RESOURCE_BACKUP, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_BACKUP_RESTORE, "storage.backup_restore", DAK_RESOURCE_BACKUP, DAK_CAP_MANAGE | DAK_CAP_WRITE),
    OP(DAK_PLATFORM_CLIPBOARD_READ, "desktop.clipboard_read", DAK_RESOURCE_CLIPBOARD, DAK_CAP_READ),
    OP(DAK_PLATFORM_CLIPBOARD_WRITE, "desktop.clipboard_write", DAK_RESOURCE_CLIPBOARD, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_DRAG_DROP_READ, "desktop.drag_drop_read", DAK_RESOURCE_INPUT, DAK_CAP_READ),
    OP(DAK_PLATFORM_NOTIFICATION_POST, "desktop.notification_post", DAK_RESOURCE_NOTIFICATION, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_ACCESSIBILITY_QUERY, "desktop.accessibility_query", DAK_RESOURCE_ACCESSIBILITY, DAK_CAP_READ),
    OP(DAK_PLATFORM_DISPLAY_ENUMERATE, "display.enumerate", DAK_RESOURCE_DISPLAY, DAK_CAP_READ),
    OP(DAK_PLATFORM_DISPLAY_MODE_SET, "display.mode_set", DAK_RESOURCE_DISPLAY, DAK_CAP_CONTROL),
    OP(DAK_PLATFORM_WINDOW_CREATE, "desktop.window_create", DAK_RESOURCE_DISPLAY, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_WINDOW_DESTROY, "desktop.window_destroy", DAK_RESOURCE_DISPLAY, DAK_CAP_MANAGE),
    OP(DAK_PLATFORM_INPUT_POLL, "desktop.input_poll", DAK_RESOURCE_INPUT, DAK_CAP_READ),
    OP(DAK_PLATFORM_TRAY_REGISTER, "desktop.tray_register", DAK_RESOURCE_DISPLAY, DAK_CAP_WRITE),
    OP(DAK_PLATFORM_FONT_GLYPH, "desktop.font_glyph", DAK_RESOURCE_FONT, DAK_CAP_READ),
    OP(DAK_PLATFORM_DPI_QUERY, "display.dpi_query", DAK_RESOURCE_DISPLAY, DAK_CAP_READ),
    OP(DAK_PLATFORM_UTF8_NORMALIZE, "text.utf8_normalize", DAK_RESOURCE_MEMORY, DAK_CAP_READ)
};

static void saturating_add(uint64_t *value, uint64_t amount) {
    if (value == NULL) return;
    if (UINT64_MAX - *value < amount) *value = UINT64_MAX;
    else *value += amount;
}

static const dak_platform_operation_info *find_operation(uint32_t operation) {
    for (size_t index = 0u; index < sizeof OPERATIONS / sizeof OPERATIONS[0]; ++index) {
        if ((uint32_t)OPERATIONS[index].operation == operation) return &OPERATIONS[index];
    }
    return NULL;
}

static dak_platform_status ledger_status(dak_capability_status status) {
    if (status == DAK_CAPABILITY_ACCESS_DENIED || status == DAK_CAPABILITY_EXPIRED ||
        status == DAK_CAPABILITY_STALE_HANDLE || status == DAK_CAPABILITY_EPOCH_MISMATCH) {
        return DAK_PLATFORM_CAPABILITY_DENIED;
    }
    if (status == DAK_CAPABILITY_RESOURCE_MISMATCH || status == DAK_CAPABILITY_SCOPE_MISMATCH) {
        return DAK_PLATFORM_RESOURCE_MISMATCH;
    }
    if (status == DAK_CAPABILITY_QUOTA_EXCEEDED) return DAK_PLATFORM_QUOTA_EXCEEDED;
    if (status == DAK_CAPABILITY_SEQUENCE_MISMATCH) return DAK_PLATFORM_STALE_SEQUENCE;
    return status == DAK_CAPABILITY_OK ? DAK_PLATFORM_OK : DAK_PLATFORM_LEDGER_FAILURE;
}

static dak_platform_status finish(
    dak_platform_fabric *fabric, dak_platform_status status, int denied) {
    if (fabric != NULL) {
        if (denied != 0) saturating_add(&fabric->metrics.calls_denied, 1u);
        if (status != DAK_PLATFORM_OK) saturating_add(&fabric->metrics.calls_failed, 1u);
    }
    return status;
}

dak_platform_status dak_platform_fabric_init(
    dak_platform_fabric *fabric,
    dak_capability_ledger *ledger,
    dak_platform_provider_fn provider,
    void *provider_context,
    uint32_t max_transfer_bytes) {
    if (fabric == NULL || ledger == NULL || provider == NULL ||
        max_transfer_bytes == 0u || max_transfer_bytes > DAK_PLATFORM_MAX_TRANSFER_BYTES) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    memset(fabric, 0, sizeof *fabric);
    fabric->abi_version = DAK_PLATFORM_FABRIC_ABI;
    fabric->struct_size = (uint32_t)sizeof *fabric;
    fabric->magic = DAK_PLATFORM_FABRIC_MAGIC;
    fabric->max_transfer_bytes = max_transfer_bytes;
    fabric->ledger = ledger;
    fabric->provider = provider;
    fabric->provider_context = provider_context;
    fabric->initialized = 1u;
    return DAK_PLATFORM_OK;
}

dak_platform_status dak_platform_invoke(
    dak_platform_fabric *fabric,
    const dak_platform_request *request,
    dak_platform_response *response) {
    const dak_platform_operation_info *info;
    dak_capability_ticket ticket;
    dak_platform_host_request host_request;
    dak_platform_host_response host_response;
    dak_capability_status cap_status;
    dak_platform_status status;
    int32_t provider_status;

    if (fabric == NULL || request == NULL || response == NULL) return DAK_PLATFORM_INVALID_ARGUMENT;
    memset(response, 0, sizeof *response);
    if (fabric->initialized == 0u || fabric->magic != DAK_PLATFORM_FABRIC_MAGIC ||
        fabric->abi_version != DAK_PLATFORM_FABRIC_ABI ||
        fabric->struct_size != (uint32_t)sizeof *fabric) {
        return finish(fabric, DAK_PLATFORM_ABI_MISMATCH, 0);
    }
    if (fabric->provider == NULL || fabric->ledger == NULL) {
        return finish(fabric, DAK_PLATFORM_PROVIDER_UNAVAILABLE, 0);
    }
    saturating_add(&fabric->metrics.calls_total, 1u);
    if (request->reserved != 0u ||
        request->input_size > fabric->max_transfer_bytes ||
        request->output_capacity > fabric->max_transfer_bytes ||
        request->range_bytes > fabric->max_transfer_bytes ||
        request->input_size > request->range_bytes ||
        request->output_capacity > request->range_bytes ||
        (request->input_size != 0u && request->input == NULL) ||
        (request->output_capacity != 0u && request->output == NULL)) {
        return finish(fabric, DAK_PLATFORM_TRANSFER_LIMIT, 0);
    }
    info = find_operation(request->operation);
    if (info == NULL) return finish(fabric, DAK_PLATFORM_UNKNOWN_OPERATION, 0);
    if (request->resource_type != info->resource_type || request->object_id == 0u ||
        request->object_generation == 0u) {
        return finish(fabric, DAK_PLATFORM_RESOURCE_MISMATCH, 0);
    }

    cap_status = dak_capability_reserve(
        fabric->ledger, request->capability, request->caller, info->required_rights,
        info->resource_type, request->object_id, request->object_generation,
        request->range_begin, request->range_bytes, request->sequence, request->now, &ticket);
    status = ledger_status(cap_status);
    if (status != DAK_PLATFORM_OK) {
        return finish(fabric, status, status == DAK_PLATFORM_CAPABILITY_DENIED);
    }

    memset(&host_request, 0, sizeof host_request);
    host_request.operation = info->operation;
    host_request.flags = request->flags;
    host_request.object_id = request->object_id;
    host_request.object_generation = request->object_generation;
    host_request.range_begin = request->range_begin;
    host_request.arg0 = request->arg0;
    host_request.arg1 = request->arg1;
    host_request.input = request->input;
    host_request.input_size = request->input_size;
    host_request.output = request->output;
    host_request.output_capacity = request->output_capacity;
    memset(&host_response, 0, sizeof host_response);

    provider_status = fabric->provider(fabric->provider_context, &host_request, &host_response);
    if (provider_status != 0) {
        cap_status = dak_capability_abort(fabric->ledger, ticket, request->caller);
        status = cap_status == DAK_CAPABILITY_OK ? DAK_PLATFORM_PROVIDER_FAILURE : DAK_PLATFORM_LEDGER_FAILURE;
        return finish(fabric, status, 0);
    }
    if (host_response.output_size > request->output_capacity ||
        host_response.bytes_used > request->range_bytes) {
        (void)dak_capability_abort(fabric->ledger, ticket, request->caller);
        return finish(fabric, DAK_PLATFORM_PROVIDER_CONTRACT_VIOLATION, 0);
    }

    cap_status = dak_capability_commit(fabric->ledger, ticket, request->caller,
                                       host_response.bytes_used);
    if (cap_status != DAK_CAPABILITY_OK) {
        return finish(fabric, DAK_PLATFORM_LEDGER_FAILURE, 0);
    }
    response->result = host_response.result;
    response->bytes_committed = host_response.bytes_used;
    response->output_size = host_response.output_size;
    response->flags = host_response.flags;
    saturating_add(&fabric->metrics.bytes_committed, host_response.bytes_used);
    return DAK_PLATFORM_OK;
}

size_t dak_platform_operation_count(void) {
    return sizeof OPERATIONS / sizeof OPERATIONS[0];
}

const dak_platform_operation_info *dak_platform_operation_at(size_t index) {
    if (index >= dak_platform_operation_count()) return NULL;
    return &OPERATIONS[index];
}

const dak_platform_operation_info *dak_platform_operation_find(uint32_t operation) {
    return find_operation(operation);
}

const char *dak_platform_status_name(dak_platform_status status) {
    static const char *const names[] = {
        "ok", "invalid-argument", "abi-mismatch", "unknown-operation",
        "capability-denied", "resource-mismatch", "transfer-limit",
        "provider-unavailable", "provider-failure", "provider-contract-violation",
        "ledger-failure", "quota-exceeded", "stale-sequence"
    };
    if (status > DAK_PLATFORM_OK || status < DAK_PLATFORM_STALE_SEQUENCE) return "unknown-status";
    return names[(unsigned int)(0 - (int)status)];
}
