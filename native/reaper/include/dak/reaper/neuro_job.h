#ifndef DAK_REAPER_NEURO_JOB_H
#define DAK_REAPER_NEURO_JOB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NEURO_JOB_ABI 1U
#define DAK_NEURO_JOB_ID_CAPACITY 64U
#define DAK_NEURO_JOB_MAX_RANK 8U
#define DAK_NEURO_JOB_MAX_ELEMENTS ((uint64_t)1048576U)
#define DAK_NEURO_JOB_MAX_BATCH 16U
#define DAK_NEURO_JOB_MAX_DEADLINE_MS 600000U
#define DAK_NEURO_JOB_MAX_MEMORY_MIB 65536U
#define DAK_NEURO_JOB_MAX_EPOCHS 1000U
#define DAK_NEURO_JOB_MAX_TRAIN_BATCH 512U

typedef enum {
    DAK_NEURO_JOB_OK = 0,
    DAK_NEURO_JOB_INVALID_ARGUMENT,
    DAK_NEURO_JOB_UNSUPPORTED_ABI,
    DAK_NEURO_JOB_INVALID_IDENTITY,
    DAK_NEURO_JOB_INVALID_DIGEST,
    DAK_NEURO_JOB_INVALID_SHAPE,
    DAK_NEURO_JOB_RESOURCE_LIMIT,
    DAK_NEURO_JOB_CAPABILITY_DENIED,
    DAK_NEURO_JOB_PRIVACY_DENIED,
    DAK_NEURO_JOB_TRAINING_GOVERNANCE_DENIED
} DakNeuroJobStatus;

typedef enum {
    DAK_NEURO_JOB_INFER = 1,
    DAK_NEURO_JOB_TRAIN = 2
} DakNeuroJobKind;

typedef enum {
    DAK_NEURO_BACKEND_AUTO = 0,
    DAK_NEURO_BACKEND_CPU = 1,
    DAK_NEURO_BACKEND_GPU = 2
} DakNeuroBackendPreference;

typedef enum {
    DAK_NEURO_BACKEND_NONE = 0,
    DAK_NEURO_BACKEND_SELECTED_CPU = 1,
    DAK_NEURO_BACKEND_SELECTED_GPU = 2
} DakNeuroSelectedBackend;

typedef enum {
    DAK_NEURO_PRIVACY_LOCAL_ONLY = 0,
    DAK_NEURO_PRIVACY_REMOTE_ALLOWED = 1
} DakNeuroPrivacyMode;

enum {
    DAK_NEURO_CAP_COMPUTE_TENSOR = 1U << 0,
    DAK_NEURO_CAP_MEMORY_REGION = 1U << 1,
    DAK_NEURO_CAP_DEVICE_ACCELERATOR = 1U << 2,
    DAK_NEURO_CAP_DEVICE_DMA = 1U << 3
};

enum {
    DAK_NEURO_FLAG_MODEL_BOUND = 1U << 0,
    DAK_NEURO_FLAG_PROVENANCE_VERIFIED = 1U << 1,
    DAK_NEURO_FLAG_RIGHTS_VERIFIED = 1U << 2,
    DAK_NEURO_FLAG_CONSENT_VERIFIED = 1U << 3,
    DAK_NEURO_FLAG_OPERATOR_APPROVED = 1U << 4,
    DAK_NEURO_FLAG_TRAIN_TEST_SPLITS_DISTINCT = 1U << 5,
    DAK_NEURO_FLAG_TEST_SPLIT_HELD_OUT = 1U << 6,
    DAK_NEURO_FLAG_EXTERNAL_TRANSFER = 1U << 7,
    DAK_NEURO_FLAG_ALLOW_CPU_FALLBACK = 1U << 8,
    DAK_NEURO_FLAG_GPU_PROFILE_VERIFIED = 1U << 9
};

typedef struct {
    uint32_t abi_version;
    uint32_t structure_size;
    char request_id[DAK_NEURO_JOB_ID_CAPACITY];
    char model_id[DAK_NEURO_JOB_ID_CAPACITY];
    uint8_t model_sha256[32];
    uint8_t input_sha256[32];
    uint8_t dataset_sha256[32];
    uint8_t train_split_sha256[32];
    uint8_t validation_split_sha256[32];
    uint8_t test_split_sha256[32];
    uint32_t job_kind;
    uint32_t backend_preference;
    uint32_t privacy_mode;
    uint32_t rank;
    uint32_t dimensions[DAK_NEURO_JOB_MAX_RANK];
    uint32_t batch_size;
    uint32_t deadline_ms;
    uint32_t memory_budget_mib;
    /* Populated by the trusted DAK service from the capability broker.
     * Never copy these bits directly from an untrusted application request. */
    uint32_t available_capabilities;
    /* Evidence flags are also service-populated after source verification. */
    uint32_t flags;
    uint32_t epochs;
    uint32_t train_batch_size;
} DakNeuroJobRequest;

typedef struct {
    uint32_t abi_version;
    uint32_t structure_size;
    uint32_t selected_backend;
    uint32_t required_capabilities;
    uint64_t tensor_elements;
    uint64_t estimated_minimum_memory_bytes;
    uint32_t job_kind;
    uint32_t reserved;
} DakNeuroJobAdmission;

DakNeuroJobStatus dak_neuro_job_admit(
    const DakNeuroJobRequest *request,
    DakNeuroJobAdmission *admission
);

const char *dak_neuro_job_status_name(DakNeuroJobStatus status);

#ifdef __cplusplus
}
#endif

#endif
