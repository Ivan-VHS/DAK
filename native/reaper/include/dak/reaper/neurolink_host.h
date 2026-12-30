#ifndef DAK_REAPER_NEUROLINK_HOST_H
#define DAK_REAPER_NEUROLINK_HOST_H

#include <stddef.h>
#include <stdint.h>

#include "dak/reaper/neuro_job.h"
#include "dak/reaper/neuro_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NEUROLINK_HOST_ABI 1U

typedef enum {
    DAK_NEUROLINK_OP_MATMUL_F32 = 1,
    DAK_NEUROLINK_OP_SOFTMAX_F32,
    DAK_NEUROLINK_OP_LAYER_NORM_F32,
    DAK_NEUROLINK_OP_ATTENTION_F32,
    DAK_NEUROLINK_OP_CONV1D_VALID_F32,
    DAK_NEUROLINK_OP_MAX_POOL1D_F32
} DakNeuroLinkOperation;

typedef enum {
    DAK_NEUROLINK_HOST_OK = 0,
    DAK_NEUROLINK_HOST_INVALID_ARGUMENT,
    DAK_NEUROLINK_HOST_ADMISSION_DENIED,
    DAK_NEUROLINK_HOST_BACKEND_UNAVAILABLE,
    DAK_NEUROLINK_HOST_RESOURCE_LIMIT,
    DAK_NEUROLINK_HOST_TENSOR_FAILED
} DakNeuroLinkHostStatus;

/*
 * Caller-owned buffers only: this call allocates no memory and performs no I/O.
 * Matrix operations use rows/columns; 1D operations use lengths.
 *
 * The embedded admission request must be constructed by the trusted DAK service.
 * Its capability mask, approval flags and artifact-verification flags must come
 * from the capability broker and trusted artifact verifier, never from app input.
 * For this primitive ABI, dimensions[0] is the aggregate F32 element envelope
 * (all input buffers plus the output buffer), rank is 1 and batch_size is 1.
 */
typedef struct {
    uint32_t abi_version;
    uint32_t structure_size;
    DakNeuroJobRequest admission;
    uint32_t operation;

    const float *input_a;
    size_t a_rows;
    size_t a_columns;
    size_t a_length;
    size_t a_capacity;

    const float *input_b;
    size_t b_rows;
    size_t b_columns;
    size_t b_length;
    size_t b_capacity;

    const float *input_c;
    size_t c_rows;
    size_t c_columns;
    size_t c_capacity;

    float *output;
    size_t output_rows;
    size_t output_columns;
    size_t output_length;
    size_t output_capacity;

    size_t stride;
    size_t window;
    float epsilon;
} DakNeuroLinkTensorCall;

typedef struct {
    uint32_t abi_version;
    uint32_t structure_size;
    uint32_t selected_backend;
    uint32_t operation;
    uint64_t aggregate_elements;
    uint32_t admission_status;
    uint32_t tensor_status;
} DakNeuroLinkExecutionReport;

DakNeuroLinkHostStatus dak_neurolink_execute_tensor(
    const DakNeuroLinkTensorCall *call,
    DakNeuroLinkExecutionReport *report
);

const char *dak_neurolink_host_status_name(DakNeuroLinkHostStatus status);

#ifdef __cplusplus
}
#endif

#endif
