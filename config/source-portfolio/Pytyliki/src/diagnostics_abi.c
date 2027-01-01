#include "interop.h"
#include "metric_geometry.h"

#include <math.h>
#include <string.h>
#include <math.h>

typedef struct {
    int32_t code;
    uint32_t severity;
    const char *message;
} diagnostic_entry;

static const diagnostic_entry DIAGNOSTICS[] = {
    {PYTYLIKI_DIAG_INVALID_ARGUMENT, PYTYLIKI_DIAG_SEVERITY_ERROR,
     "Invalid argument"},
    {PYTYLIKI_DIAG_UNSUPPORTED_ABI, PYTYLIKI_DIAG_SEVERITY_ERROR,
     "Unsupported ABI version"},
    {PYTYLIKI_DIAG_BUFFER_TOO_SMALL, PYTYLIKI_DIAG_SEVERITY_ERROR,
     "Output buffer is too small"},
    {PYTYLIKI_DIAG_NOT_FOUND, PYTYLIKI_DIAG_SEVERITY_WARNING,
     "Requested item was not found"},
    {PYTYLIKI_DIAG_INTERNAL, PYTYLIKI_DIAG_SEVERITY_FATAL,
     "Internal diagnostic"}
};


static void write_diagnostic(
    pytyliki_diagnostic_v1 *out,
    int32_t code,
    uint32_t severity,
    uint64_t detail,
    const char *message
) {
    size_t length = strlen(message) + 1u;
    memset(out, 0, sizeof(*out));
    out->struct_size = PYTYLIKI_DIAGNOSTIC_V1_SIZE;
    out->abi_version = PYTYLIKI_DIAGNOSTICS_ABI_VERSION;
    out->code = code;
    out->severity = severity;
    out->source_offset = PYTYLIKI_DIAGNOSTIC_NO_SOURCE;
    out->source_length = 0u;
    out->detail = detail;
    out->message_size = (uint32_t)length;
    memcpy(out->message, message, length);
}

int32_t PYTYLIKI_FFI_CALL pytyliki_v1_diagnostic_init(
    uint32_t out_size,
    pytyliki_diagnostic_v1 *out
) {
    if (out == NULL) return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (out_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    write_diagnostic(out, PYTYLIKI_DIAG_OK, PYTYLIKI_DIAG_SEVERITY_INFO,
                     0u, "ok");
    return PYTYLIKI_ABI_OK;
}

int32_t PYTYLIKI_FFI_CALL pytyliki_v1_distance_f64_ex(
    const double *left,
    const double *right,
    uint64_t count,
    double *out,
    uint32_t diagnostic_buffer_size,
    pytyliki_diagnostic_v1 *diagnostic
) {
    double distance = 0.0;
    uint64_t index;

    if (diagnostic == NULL || out == NULL)
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (diagnostic_buffer_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    if (diagnostic->struct_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    if (diagnostic->struct_size > PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (diagnostic->abi_version != PYTYLIKI_DIAGNOSTICS_ABI_VERSION)
        return PYTYLIKI_ABI_UNSUPPORTED_ABI;

    if (left == NULL || right == NULL) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_INVALID_ARGUMENT,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, 0u,
                         "input buffers must not be null");
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (count == 0u) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_INVALID_ARGUMENT,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, 0u,
                         "count must be nonzero");
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (count > UINT64_C(4096)) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_LIMIT_EXCEEDED,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, UINT64_C(4096),
                         "count exceeds the supported limit");
        return PYTYLIKI_ABI_LIMIT_EXCEEDED;
    }

    for (index = 0u; index < count; ++index) {
        double difference;
        if (!isfinite(left[index]) || !isfinite(right[index])) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NON_FINITE_INPUT,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, index,
                             "input contains a non-finite value");
            return PYTYLIKI_ABI_NON_FINITE_INPUT;
        }
        difference = left[index] - right[index];
        if (!isfinite(difference)) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NUMERIC_OVERFLOW,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, index,
                             "distance calculation overflowed");
            return PYTYLIKI_ABI_NUMERIC_OVERFLOW;
        }
        distance = hypot(distance, difference);
        if (!isfinite(distance)) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NUMERIC_OVERFLOW,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, index,
                             "distance calculation overflowed");
            return PYTYLIKI_ABI_NUMERIC_OVERFLOW;
        }
    }

    *out = distance;
    write_diagnostic(diagnostic, PYTYLIKI_DIAG_OK, PYTYLIKI_DIAG_SEVERITY_INFO,
                     count, "ok");
    return PYTYLIKI_ABI_OK;
}

static const diagnostic_entry *find_diagnostic(int32_t code) {
    size_t index;
    for (index = 0u; index < sizeof(DIAGNOSTICS) / sizeof(DIAGNOSTICS[0]); ++index) {
        if (DIAGNOSTICS[index].code == code) {
            return &DIAGNOSTICS[index];
        }
    }
    return NULL;
}

uint32_t PYTYLIKI_FFI_CALL pytyliki_diagnostics_abi_version(void) {
    return PYTYLIKI_DIAGNOSTICS_ABI_VERSION;
}


static void write_diagnostic(pytyliki_diagnostic_v1 *out, int32_t code,
                             uint32_t severity, uint64_t detail,
                             const char *message) {
    const size_t message_length = strlen(message) + 1u;
    memset(out, 0, sizeof(*out));
    out->struct_size = PYTYLIKI_DIAGNOSTIC_V1_SIZE;
    out->abi_version = PYTYLIKI_DIAGNOSTICS_ABI_VERSION;
    out->code = code;
    out->severity = severity;
    out->source_offset = PYTYLIKI_DIAGNOSTIC_NO_SOURCE;
    out->detail = detail;
    out->message_size = (uint32_t)message_length;
    memcpy(out->message, message, message_length);
}

int32_t PYTYLIKI_FFI_CALL pytyliki_v1_diagnostic_init(
    uint32_t out_size, pytyliki_diagnostic_v1 *out) {
    if (out == NULL) return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (out_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    write_diagnostic(out, PYTYLIKI_DIAG_OK, PYTYLIKI_DIAG_SEVERITY_INFO,
                     0u, "ok");
    return PYTYLIKI_ABI_OK;
}

int32_t PYTYLIKI_FFI_CALL pytyliki_v1_distance_f64_ex(
    const double *left, const double *right, uint64_t count, double *out,
    uint32_t diagnostic_buffer_size, pytyliki_diagnostic_v1 *diagnostic) {
    double distance = 0.0;
    if (diagnostic == NULL) return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (diagnostic_buffer_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    if (diagnostic->struct_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    if (diagnostic->struct_size > PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (diagnostic->abi_version != PYTYLIKI_DIAGNOSTICS_ABI_VERSION)
        return PYTYLIKI_ABI_UNSUPPORTED_ABI;
    if (out == NULL || left == NULL || right == NULL) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_INVALID_ARGUMENT,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, 0u,
                         "non-null input and output pointers are required");
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (count == 0u) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_INVALID_ARGUMENT,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, 0u,
                         "nonzero count is required");
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (count > UINT64_C(4096)) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_LIMIT_EXCEEDED,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, UINT64_C(4096),
                         "count exceeds the 4096 element limit");
        return PYTYLIKI_ABI_LIMIT_EXCEEDED;
    }
    for (uint64_t index = 0u; index < count; ++index) {
        if (!isfinite(left[index]) || !isfinite(right[index])) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NON_FINITE_INPUT,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, index,
                             "non-finite vector element");
            return PYTYLIKI_ABI_NON_FINITE_INPUT;
        }
        const double difference = left[index] - right[index];
        if (!isfinite(difference)) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NUMERIC_OVERFLOW,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, index,
                             "distance computation overflowed");
            return PYTYLIKI_ABI_NUMERIC_OVERFLOW;
        }
        distance = hypot(distance, difference);
        if (!isfinite(distance)) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NUMERIC_OVERFLOW,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, index,
                             "distance computation overflowed");
            return PYTYLIKI_ABI_NUMERIC_OVERFLOW;
        }
    }
    *out = distance;
    write_diagnostic(diagnostic, PYTYLIKI_DIAG_OK,
                     PYTYLIKI_DIAG_SEVERITY_INFO, count, "ok");
    return PYTYLIKI_ABI_OK;
}

PYTYLIKI_FFI_API int32_t PYTYLIKI_FFI_CALL pytyliki_v1_diagnostic_describe(
    int32_t diagnostic_code,
    uint32_t requested_abi_version,
    uint32_t out_size,
    pytyliki_diagnostic_v1 *out
) {
    const diagnostic_entry *entry;
    size_t message_length;

    if (out == NULL) {
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (requested_abi_version != PYTYLIKI_DIAGNOSTICS_ABI_VERSION) {
        return PYTYLIKI_ABI_UNSUPPORTED_ABI;
    }
    if (out_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE) {
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    }

    entry = find_diagnostic(diagnostic_code);
    if (entry == NULL) {
        return PYTYLIKI_ABI_NOT_FOUND;
    }

    message_length = strlen(entry->message) + 1u;
    if (message_length > PYTYLIKI_DIAGNOSTIC_MESSAGE_CAP) {
        return PYTYLIKI_ABI_NOT_FOUND;
    }

    memset(out, 0, sizeof(*out));
    out->struct_size = PYTYLIKI_DIAGNOSTIC_V1_SIZE;
    out->abi_version = PYTYLIKI_DIAGNOSTICS_ABI_VERSION;
    out->code = entry->code;
    out->severity = entry->severity;
    out->source_offset = 0u;
    out->source_length = 0u;
    out->message_size = (uint32_t)message_length;
    memcpy(out->message, entry->message, message_length);
    return PYTYLIKI_ABI_OK;
}

static void write_diagnostic(
    pytyliki_diagnostic_v1 *out,
    int32_t code,
    uint32_t severity,
    uint64_t detail,
    const char *message
) {
    size_t length = strlen(message) + 1u;
    memset(out, 0, sizeof(*out));
    out->struct_size = PYTYLIKI_DIAGNOSTIC_V1_SIZE;
    out->abi_version = PYTYLIKI_DIAGNOSTICS_ABI_VERSION;
    out->code = code;
    out->severity = severity;
    out->source_offset = PYTYLIKI_DIAGNOSTIC_NO_SOURCE;
    out->source_length = 0u;
    out->detail = detail;
    out->message_size = (uint32_t)length;
    memcpy(out->message, message, length);
}

int32_t PYTYLIKI_FFI_CALL pytyliki_v1_diagnostic_init(
    uint32_t out_size,
    pytyliki_diagnostic_v1 *out
) {
    if (out == NULL) return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (out_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;

    write_diagnostic(
        out,
        PYTYLIKI_DIAG_OK,
        PYTYLIKI_DIAG_SEVERITY_INFO,
        0u,
        "ok"
    );
    return PYTYLIKI_ABI_OK;
}

int32_t PYTYLIKI_FFI_CALL pytyliki_v1_distance_f64_ex(
    const double *left,
    const double *right,
    uint64_t count,
    double *out,
    uint32_t diagnostic_buffer_size,
    pytyliki_diagnostic_v1 *diagnostic
) {
    double result = 0.0;
    size_t index;
    int metric_status;

    if (diagnostic == NULL) return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (diagnostic_buffer_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    if (diagnostic->struct_size < PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    if (diagnostic->struct_size > PYTYLIKI_DIAGNOSTIC_V1_SIZE)
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    if (diagnostic->abi_version != PYTYLIKI_DIAGNOSTICS_ABI_VERSION)
        return PYTYLIKI_ABI_UNSUPPORTED_ABI;

    if (left == NULL || right == NULL || out == NULL) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_INVALID_ARGUMENT,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, 0u,
                         "invalid input pointer");
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (count == 0u) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_INVALID_ARGUMENT,
                         PYTYLIKI_DIAG_SEVERITY_ERROR, 0u,
                         "nonzero count is required");
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    }
    if (count > (uint64_t)PL_METRIC_MAX_DIMENSION) {
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_LIMIT_EXCEEDED,
                         PYTYLIKI_DIAG_SEVERITY_ERROR,
                         (uint64_t)PL_METRIC_MAX_DIMENSION,
                         "dimension limit exceeded");
        return PYTYLIKI_ABI_LIMIT_EXCEEDED;
    }

    for (index = 0u; index < (size_t)count; ++index) {
        if (!isfinite(left[index]) || !isfinite(right[index])) {
            write_diagnostic(diagnostic, PYTYLIKI_DIAG_NON_FINITE_INPUT,
                             PYTYLIKI_DIAG_SEVERITY_ERROR, (uint64_t)index,
                             "input contains a non-finite value");
            return PYTYLIKI_ABI_NON_FINITE_INPUT;
        }
    }

    metric_status = pl_metric_distance(left, right, (size_t)count, &result);
    if (metric_status != 0) {
        int difference_overflow = 0;
        for (index = 0u; index < (size_t)count; ++index) {
            const long double difference =
                (long double)left[index] - (long double)right[index];
            if (!isfinite(difference) || fabsl(difference) > (long double)DBL_MAX) {
                difference_overflow = 1;
                break;
            }
        }
        write_diagnostic(diagnostic, PYTYLIKI_DIAG_NUMERIC_OVERFLOW,
                         PYTYLIKI_DIAG_SEVERITY_ERROR,
                         difference_overflow ? (uint64_t)index : count,
                         "distance result exceeds the finite numeric range");
        return PYTYLIKI_ABI_NUMERIC_OVERFLOW;
    }

    *out = result;
    write_diagnostic(diagnostic, PYTYLIKI_DIAG_OK,
                     PYTYLIKI_DIAG_SEVERITY_INFO, count, "ok");
    return PYTYLIKI_ABI_OK;
}
