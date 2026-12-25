#include "dak/reaper/neuro_job.h"

#include <limits.h>
#include <string.h>

static int text_is_terminated(const char *value, size_t capacity) {
    return value != NULL && memchr(value, '\0', capacity) != NULL && value[0] != '\0';
}

static int digest_is_nonzero(const uint8_t digest[32]) {
    uint8_t aggregate = 0U;
    size_t index;

    for (index = 0U; index < 32U; ++index) {
        aggregate = (uint8_t)(aggregate | digest[index]);
    }
    return aggregate != 0U;
}

static int digest_is_distinct(const uint8_t left[32], const uint8_t right[32]) {
    return memcmp(left, right, 32U) != 0;
}

static int checked_tensor_elements(
    const DakNeuroJobRequest *request,
    uint64_t *elements_out
) {
    uint64_t elements = 1U;
    uint32_t index;

    if (request->rank == 0U || request->rank > DAK_NEURO_JOB_MAX_RANK) {
        return 0;
    }

    for (index = 0U; index < request->rank; ++index) {
        const uint32_t dimension = request->dimensions[index];
        if (dimension == 0U || elements > DAK_NEURO_JOB_MAX_ELEMENTS / dimension) {
            return 0;
        }
        elements *= (uint64_t)dimension;
    }

    if (request->batch_size == 0U ||
        request->batch_size > DAK_NEURO_JOB_MAX_BATCH ||
        elements > DAK_NEURO_JOB_MAX_ELEMENTS / request->batch_size) {
        return 0;
    }
    elements *= (uint64_t)request->batch_size;
    *elements_out = elements;
    return 1;
}

static DakNeuroJobStatus validate_training(const DakNeuroJobRequest *request) {
    const uint32_t required_flags =
        DAK_NEURO_FLAG_MODEL_BOUND |
        DAK_NEURO_FLAG_PROVENANCE_VERIFIED |
        DAK_NEURO_FLAG_RIGHTS_VERIFIED |
        DAK_NEURO_FLAG_CONSENT_VERIFIED |
        DAK_NEURO_FLAG_OPERATOR_APPROVED |
        DAK_NEURO_FLAG_TRAIN_TEST_SPLITS_DISTINCT |
        DAK_NEURO_FLAG_TEST_SPLIT_HELD_OUT;

    if ((request->flags & required_flags) != required_flags) {
        return DAK_NEURO_JOB_TRAINING_GOVERNANCE_DENIED;
    }
    if (request->privacy_mode != DAK_NEURO_PRIVACY_LOCAL_ONLY ||
        (request->flags & DAK_NEURO_FLAG_EXTERNAL_TRANSFER) != 0U) {
        return DAK_NEURO_JOB_PRIVACY_DENIED;
    }
    if (!digest_is_nonzero(request->dataset_sha256) ||
        !digest_is_nonzero(request->train_split_sha256) ||
        !digest_is_nonzero(request->validation_split_sha256) ||
        !digest_is_nonzero(request->test_split_sha256) ||
        !digest_is_distinct(request->train_split_sha256, request->validation_split_sha256) ||
        !digest_is_distinct(request->train_split_sha256, request->test_split_sha256) ||
        !digest_is_distinct(request->validation_split_sha256, request->test_split_sha256)) {
        return DAK_NEURO_JOB_TRAINING_GOVERNANCE_DENIED;
    }
    if (request->epochs == 0U || request->epochs > DAK_NEURO_JOB_MAX_EPOCHS ||
        request->train_batch_size == 0U ||
        request->train_batch_size > DAK_NEURO_JOB_MAX_TRAIN_BATCH) {
        return DAK_NEURO_JOB_RESOURCE_LIMIT;
    }
    return DAK_NEURO_JOB_OK;
}

DakNeuroJobStatus dak_neuro_job_admit(
    const DakNeuroJobRequest *request,
    DakNeuroJobAdmission *admission
) {
    const uint32_t cpu_capabilities =
        DAK_NEURO_CAP_COMPUTE_TENSOR | DAK_NEURO_CAP_MEMORY_REGION;
    const uint32_t gpu_capabilities =
        cpu_capabilities | DAK_NEURO_CAP_DEVICE_ACCELERATOR | DAK_NEURO_CAP_DEVICE_DMA;
    uint32_t required_capabilities = cpu_capabilities;
    uint32_t selected_backend = DAK_NEURO_BACKEND_NONE;
    uint64_t tensor_elements = 0U;
    uint64_t memory_bytes = 0U;
    DakNeuroJobStatus status;

    if (request == NULL || admission == NULL) {
        return DAK_NEURO_JOB_INVALID_ARGUMENT;
    }
    if (request->abi_version != DAK_NEURO_JOB_ABI ||
        request->structure_size != (uint32_t)sizeof(DakNeuroJobRequest)) {
        return DAK_NEURO_JOB_UNSUPPORTED_ABI;
    }
    if (!text_is_terminated(request->request_id, sizeof(request->request_id)) ||
        !text_is_terminated(request->model_id, sizeof(request->model_id))) {
        return DAK_NEURO_JOB_INVALID_IDENTITY;
    }
    if ((request->flags & DAK_NEURO_FLAG_MODEL_BOUND) == 0U ||
        (request->flags & DAK_NEURO_FLAG_PROVENANCE_VERIFIED) == 0U ||
        (request->flags & DAK_NEURO_FLAG_RIGHTS_VERIFIED) == 0U) {
        return DAK_NEURO_JOB_INVALID_IDENTITY;
    }
    if (!digest_is_nonzero(request->model_sha256) ||
        !digest_is_nonzero(request->input_sha256)) {
        return DAK_NEURO_JOB_INVALID_DIGEST;
    }
    if (!checked_tensor_elements(request, &tensor_elements)) {
        return DAK_NEURO_JOB_INVALID_SHAPE;
    }
    if (request->deadline_ms == 0U ||
        request->deadline_ms > DAK_NEURO_JOB_MAX_DEADLINE_MS ||
        request->memory_budget_mib == 0U ||
        request->memory_budget_mib > DAK_NEURO_JOB_MAX_MEMORY_MIB) {
        return DAK_NEURO_JOB_RESOURCE_LIMIT;
    }
    if (request->privacy_mode != DAK_NEURO_PRIVACY_LOCAL_ONLY &&
        request->privacy_mode != DAK_NEURO_PRIVACY_REMOTE_ALLOWED) {
        return DAK_NEURO_JOB_PRIVACY_DENIED;
    }
    if ((request->flags & DAK_NEURO_FLAG_EXTERNAL_TRANSFER) != 0U &&
        request->privacy_mode != DAK_NEURO_PRIVACY_REMOTE_ALLOWED) {
        return DAK_NEURO_JOB_PRIVACY_DENIED;
    }
    if ((request->flags & DAK_NEURO_FLAG_EXTERNAL_TRANSFER) != 0U &&
        ((request->flags & DAK_NEURO_FLAG_OPERATOR_APPROVED) == 0U ||
         (request->flags & DAK_NEURO_FLAG_RIGHTS_VERIFIED) == 0U)) {
        return DAK_NEURO_JOB_PRIVACY_DENIED;
    }
    if (request->job_kind != DAK_NEURO_JOB_INFER &&
        request->job_kind != DAK_NEURO_JOB_TRAIN) {
        return DAK_NEURO_JOB_INVALID_ARGUMENT;
    }
    if (request->job_kind == DAK_NEURO_JOB_TRAIN) {
        status = validate_training(request);
        if (status != DAK_NEURO_JOB_OK) {
            return status;
        }
    }

    if ((uint64_t)request->memory_budget_mib > UINT64_MAX / 1048576U) {
        return DAK_NEURO_JOB_RESOURCE_LIMIT;
    }
    memory_bytes = (uint64_t)request->memory_budget_mib * 1048576U;

    if (request->backend_preference == DAK_NEURO_BACKEND_CPU) {
        selected_backend = DAK_NEURO_BACKEND_SELECTED_CPU;
    } else if (request->backend_preference == DAK_NEURO_BACKEND_GPU) {
        if ((request->available_capabilities & gpu_capabilities) == gpu_capabilities) {
            selected_backend = DAK_NEURO_BACKEND_SELECTED_GPU;
            required_capabilities = gpu_capabilities;
        } else if ((request->flags & DAK_NEURO_FLAG_ALLOW_CPU_FALLBACK) != 0U) {
            selected_backend = DAK_NEURO_BACKEND_SELECTED_CPU;
        } else {
            return DAK_NEURO_JOB_CAPABILITY_DENIED;
        }
    } else if (request->backend_preference == DAK_NEURO_BACKEND_AUTO) {
        if ((request->available_capabilities & gpu_capabilities) == gpu_capabilities) {
            selected_backend = DAK_NEURO_BACKEND_SELECTED_GPU;
            required_capabilities = gpu_capabilities;
        } else {
            selected_backend = DAK_NEURO_BACKEND_SELECTED_CPU;
        }
    } else {
        return DAK_NEURO_JOB_INVALID_ARGUMENT;
    }

    if ((request->available_capabilities & required_capabilities) != required_capabilities) {
        return DAK_NEURO_JOB_CAPABILITY_DENIED;
    }
    if (tensor_elements > (memory_bytes / (uint64_t)sizeof(float))) {
        return DAK_NEURO_JOB_RESOURCE_LIMIT;
    }

    admission->abi_version = DAK_NEURO_JOB_ABI;
    admission->structure_size = (uint32_t)sizeof(DakNeuroJobAdmission);
    admission->selected_backend = selected_backend;
    admission->required_capabilities = required_capabilities;
    admission->tensor_elements = tensor_elements;
    admission->estimated_minimum_memory_bytes = tensor_elements * (uint64_t)sizeof(float);
    admission->job_kind = request->job_kind;
    admission->reserved = 0U;
    return DAK_NEURO_JOB_OK;
}

const char *dak_neuro_job_status_name(DakNeuroJobStatus status) {
    switch (status) {
        case DAK_NEURO_JOB_OK: return "ok";
        case DAK_NEURO_JOB_INVALID_ARGUMENT: return "invalid_argument";
        case DAK_NEURO_JOB_UNSUPPORTED_ABI: return "unsupported_abi";
        case DAK_NEURO_JOB_INVALID_IDENTITY: return "invalid_identity";
        case DAK_NEURO_JOB_INVALID_DIGEST: return "invalid_digest";
        case DAK_NEURO_JOB_INVALID_SHAPE: return "invalid_shape";
        case DAK_NEURO_JOB_RESOURCE_LIMIT: return "resource_limit";
        case DAK_NEURO_JOB_CAPABILITY_DENIED: return "capability_denied";
        case DAK_NEURO_JOB_PRIVACY_DENIED: return "privacy_denied";
        case DAK_NEURO_JOB_TRAINING_GOVERNANCE_DENIED: return "training_governance_denied";
        default: return "unknown";
    }
}
