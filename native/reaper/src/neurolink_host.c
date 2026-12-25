#include "dak/reaper/neurolink_host.h"

#include <stdint.h>
#include <string.h>

static int matrix_elements(
    size_t rows,
    size_t columns,
    size_t capacity,
    size_t *elements_out
) {
    size_t elements;
    if (rows == 0U || columns == 0U ||
        rows > DAK_NEURO_MAX_ELEMENTS / columns) {
        return 0;
    }
    elements = rows * columns;
    if (elements > capacity || elements > DAK_NEURO_MAX_ELEMENTS) {
        return 0;
    }
    *elements_out = elements;
    return 1;
}

static int vector_elements(
    size_t length,
    size_t capacity,
    size_t *elements_out
) {
    if (length == 0U || length > capacity ||
        length > DAK_NEURO_MAX_ELEMENTS) {
        return 0;
    }
    *elements_out = length;
    return 1;
}

static int add_elements(size_t *total, size_t value) {
    if (value > DAK_NEURO_MAX_ELEMENTS - *total) {
        return 0;
    }
    *total += value;
    return 1;
}

static void report_initialize(
    DakNeuroLinkExecutionReport *report,
    uint32_t operation
) {
    memset(report, 0, sizeof(*report));
    report->abi_version = DAK_NEUROLINK_HOST_ABI;
    report->structure_size = (uint32_t)sizeof(*report);
    report->operation = operation;
    report->admission_status = (uint32_t)DAK_NEURO_JOB_INVALID_ARGUMENT;
    report->tensor_status = (uint32_t)DAK_NEURO_INVALID_ARGUMENT;
}

static DakNeuroStatus execute_matrix_operation(
    const DakNeuroLinkTensorCall *call
) {
    const DakNeuroConstMatrixF32 a = {
        call->input_a, call->a_rows, call->a_columns, call->a_capacity
    };
    const DakNeuroConstMatrixF32 b = {
        call->input_b, call->b_rows, call->b_columns, call->b_capacity
    };
    const DakNeuroConstMatrixF32 c = {
        call->input_c, call->c_rows, call->c_columns, call->c_capacity
    };
    DakNeuroMatrixF32 output = {
        call->output, call->output_rows, call->output_columns,
        call->output_capacity
    };

    switch (call->operation) {
        case DAK_NEUROLINK_OP_MATMUL_F32:
            return dak_neuro_matmul_f32(&a, &b, &output);
        case DAK_NEUROLINK_OP_SOFTMAX_F32:
            return dak_neuro_softmax_f32(&a, &output);
        case DAK_NEUROLINK_OP_LAYER_NORM_F32:
            return dak_neuro_layer_norm_f32(&a, &output, call->epsilon);
        case DAK_NEUROLINK_OP_ATTENTION_F32:
            return dak_neuro_attention_f32(&a, &b, &c, &output);
        default:
            return DAK_NEURO_INVALID_ARGUMENT;
    }
}

static DakNeuroStatus execute_vector_operation(
    const DakNeuroLinkTensorCall *call
) {
    const DakNeuroConstVectorF32 a = {
        call->input_a, call->a_length, call->a_capacity
    };
    const DakNeuroConstVectorF32 b = {
        call->input_b, call->b_length, call->b_capacity
    };
    DakNeuroVectorF32 output = {
        call->output, call->output_length, call->output_capacity
    };

    switch (call->operation) {
        case DAK_NEUROLINK_OP_CONV1D_VALID_F32:
            return dak_neuro_conv1d_valid_f32(&a, &b, call->stride, &output);
        case DAK_NEUROLINK_OP_MAX_POOL1D_F32:
            return dak_neuro_max_pool1d_f32(
                &a, call->window, call->stride, &output
            );
        default:
            return DAK_NEURO_INVALID_ARGUMENT;
    }
}

DakNeuroLinkHostStatus dak_neurolink_execute_tensor(
    const DakNeuroLinkTensorCall *call,
    DakNeuroLinkExecutionReport *report
) {
    DakNeuroJobRequest admission_request;
    DakNeuroJobAdmission admission;
    DakNeuroJobStatus admission_status;
    DakNeuroStatus tensor_status;
    size_t aggregate_elements = 0U;
    size_t a_elements = 0U;
    size_t b_elements = 0U;
    size_t c_elements = 0U;
    size_t output_elements = 0U;
    uint64_t memory_budget_bytes;

    if (call == NULL || report == NULL) {
        return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
    }
    report_initialize(report, call->operation);

    if (call->abi_version != DAK_NEUROLINK_HOST_ABI ||
        call->structure_size != (uint32_t)sizeof(DakNeuroLinkTensorCall)) {
        return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
    }
    if (call->operation < (uint32_t)DAK_NEUROLINK_OP_MATMUL_F32 ||
        call->operation > (uint32_t)DAK_NEUROLINK_OP_MAX_POOL1D_F32) {
        return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
    }

    admission_request = call->admission;
    if (admission_request.job_kind != (uint32_t)DAK_NEURO_JOB_INFER) {
        return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
    }
    if (admission_request.backend_preference == (uint32_t)DAK_NEURO_BACKEND_GPU) {
        return DAK_NEUROLINK_HOST_BACKEND_UNAVAILABLE;
    }
    /* This executor is the CPU reference implementation. AUTO resolves to CPU
     * here; verified accelerator selection belongs to another host provider. */
    admission_request.backend_preference = (uint32_t)DAK_NEURO_BACKEND_CPU;

    admission_status = dak_neuro_job_admit(&admission_request, &admission);
    report->admission_status = (uint32_t)admission_status;
    if (admission_status != DAK_NEURO_JOB_OK) {
        return DAK_NEUROLINK_HOST_ADMISSION_DENIED;
    }
    if (admission.selected_backend != (uint32_t)DAK_NEURO_BACKEND_SELECTED_CPU) {
        return DAK_NEUROLINK_HOST_BACKEND_UNAVAILABLE;
    }

    if (call->operation <= (uint32_t)DAK_NEUROLINK_OP_ATTENTION_F32) {
        if (!matrix_elements(call->a_rows, call->a_columns,
                             call->a_capacity, &a_elements) ||
            !matrix_elements(call->output_rows, call->output_columns,
                             call->output_capacity, &output_elements)) {
            return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
        }
        if (call->operation == (uint32_t)DAK_NEUROLINK_OP_MATMUL_F32 ||
            call->operation == (uint32_t)DAK_NEUROLINK_OP_ATTENTION_F32) {
            if (!matrix_elements(call->b_rows, call->b_columns,
                                 call->b_capacity, &b_elements)) {
                return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
            }
        }
        if (call->operation == (uint32_t)DAK_NEUROLINK_OP_ATTENTION_F32) {
            if (!matrix_elements(call->c_rows, call->c_columns,
                                 call->c_capacity, &c_elements)) {
                return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
            }
        }
    } else {
        if (!vector_elements(call->a_length, call->a_capacity, &a_elements) ||
            !vector_elements(call->output_length, call->output_capacity,
                             &output_elements)) {
            return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
        }
        if (call->operation == (uint32_t)DAK_NEUROLINK_OP_CONV1D_VALID_F32) {
            if (!vector_elements(call->b_length, call->b_capacity, &b_elements)) {
                return DAK_NEUROLINK_HOST_INVALID_ARGUMENT;
            }
        }
    }

    if (!add_elements(&aggregate_elements, a_elements) ||
        !add_elements(&aggregate_elements, b_elements) ||
        !add_elements(&aggregate_elements, c_elements) ||
        !add_elements(&aggregate_elements, output_elements)) {
        return DAK_NEUROLINK_HOST_RESOURCE_LIMIT;
    }
    if (admission_request.memory_budget_mib == 0U ||
        (uint64_t)admission_request.memory_budget_mib > UINT64_MAX / 1048576U) {
        return DAK_NEUROLINK_HOST_RESOURCE_LIMIT;
    }
    memory_budget_bytes =
        (uint64_t)admission_request.memory_budget_mib * 1048576U;
    if ((uint64_t)aggregate_elements > memory_budget_bytes / (uint64_t)sizeof(float) ||
        admission.tensor_elements < (uint64_t)aggregate_elements) {
        return DAK_NEUROLINK_HOST_RESOURCE_LIMIT;
    }

    if (call->operation <= (uint32_t)DAK_NEUROLINK_OP_ATTENTION_F32) {
        tensor_status = execute_matrix_operation(call);
    } else {
        tensor_status = execute_vector_operation(call);
    }
    report->selected_backend = (uint32_t)DAK_NEURO_BACKEND_SELECTED_CPU;
    report->aggregate_elements = (uint64_t)aggregate_elements;
    report->tensor_status = (uint32_t)tensor_status;
    if (tensor_status != DAK_NEURO_OK) {
        return DAK_NEUROLINK_HOST_TENSOR_FAILED;
    }
    return DAK_NEUROLINK_HOST_OK;
}

const char *dak_neurolink_host_status_name(DakNeuroLinkHostStatus status) {
    switch (status) {
        case DAK_NEUROLINK_HOST_OK: return "ok";
        case DAK_NEUROLINK_HOST_INVALID_ARGUMENT: return "invalid_argument";
        case DAK_NEUROLINK_HOST_ADMISSION_DENIED: return "admission_denied";
        case DAK_NEUROLINK_HOST_BACKEND_UNAVAILABLE: return "backend_unavailable";
        case DAK_NEUROLINK_HOST_RESOURCE_LIMIT: return "resource_limit";
        case DAK_NEUROLINK_HOST_TENSOR_FAILED: return "tensor_failed";
        default: return "unknown";
    }
}
