#include "dak/reaper/system.h"

#include <string.h>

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
