#ifndef DAK_NVME_CONTROLLER_H
#define DAK_NVME_CONTROLLER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NVME_REG_CAP       0x00u
#define DAK_NVME_REG_VS        0x08u
#define DAK_NVME_REG_CC        0x14u
#define DAK_NVME_REG_CSTS      0x1cu
#define DAK_NVME_REG_AQA       0x24u
#define DAK_NVME_REG_ASQ       0x28u
#define DAK_NVME_REG_ACQ       0x30u
#define DAK_NVME_REG_CRTO      0x68u
#define DAK_NVME_CRTO_REGISTER_END 0x6cu
#define DAK_NVME_REG_DOORBELL  0x1000u
#define DAK_NVME_REGISTER_WINDOW_MIN 0x38u

#define DAK_NVME_ADMIN_QUEUE_MIN_DEPTH 2u
#define DAK_NVME_ADMIN_QUEUE_MAX_DEPTH 4096u
#define DAK_NVME_ADMIN_SQ_ENTRY_BYTES 64u
#define DAK_NVME_ADMIN_CQ_ENTRY_BYTES 16u
#define DAK_NVME_PAGE_MIN_BYTES 4096u
#define DAK_NVME_MAX_READY_POLLS 1000000u

typedef enum dak_nvme_status {
    DAK_NVME_OK = 0,
    DAK_NVME_INVALID_ARGUMENT = -1,
    DAK_NVME_MMIO_WINDOW_TOO_SMALL = -2,
    DAK_NVME_REGISTER_IO_FAILED = -3,
    DAK_NVME_UNSUPPORTED_COMMAND_SET = -4,
    DAK_NVME_INVALID_CAPABILITIES = -5,
    DAK_NVME_INVALID_QUEUE_MEMORY = -6,
    DAK_NVME_READY_TIMEOUT = -7,
    DAK_NVME_CONTROLLER_FATAL = -8,
    DAK_NVME_DOORBELL_OUT_OF_RANGE = -9
} dak_nvme_status;

typedef struct dak_nvme_capabilities {
    uint16_t version_major;
    uint8_t version_minor;
    uint8_t version_tertiary;
    uint32_t max_queue_entries;
    uint8_t contiguous_io_queues_required;
    uint8_t nvm_command_set_supported;
    uint8_t controller_ready_modes_supported;
    uint8_t ready_timeout_units_500ms;
    uint8_t doorbell_stride_exponent;
    uint8_t min_page_size_exponent;
    uint8_t max_page_size_exponent;
    uint32_t ready_timeout_ms;
    uint32_t controller_ready_with_media_timeout_ms;
    uint32_t doorbell_stride_bytes;
    uint32_t min_page_size_bytes;
    uint32_t max_page_size_bytes;
} dak_nvme_capabilities;

typedef struct dak_nvme_queue_memory {
    uint64_t device_address;
    size_t bytes;
} dak_nvme_queue_memory;

typedef struct dak_nvme_start_config {
    uint32_t page_size_bytes;
    uint16_t admin_queue_depth;
    uint8_t dma_address_bits;
    dak_nvme_queue_memory submission_queue;
    dak_nvme_queue_memory completion_queue;
} dak_nvme_start_config;

typedef struct dak_nvme_register_ops {
    void *context;
    int (*read32)(void *context, uint32_t offset, uint32_t *value);
    int (*read64)(void *context, uint32_t offset, uint64_t *value);
    int (*write32)(void *context, uint32_t offset, uint32_t value);
    int (*write64)(void *context, uint32_t offset, uint64_t value);
    uint64_t (*now_ms)(void *context);
    void (*relax)(void *context);
} dak_nvme_register_ops;

typedef struct dak_nvme_start_result {
    dak_nvme_capabilities capabilities;
    uint32_t controller_configuration;
    uint32_t admin_queue_attributes;
    uint16_t admin_queue_depth;
    uint32_t page_size_bytes;
    uint64_t submission_queue_address;
    uint64_t completion_queue_address;
} dak_nvme_start_result;

/* Decode immutable CAP/VS snapshots. No MMIO writes are performed. */
dak_nvme_status dak_nvme_decode_capabilities(
    uint64_t cap_register,
    uint32_t version_register,
    dak_nvme_capabilities *out_capabilities
);

/*
 * Configure the controller's admin queues and wait for CSTS.RDY.
 * Queue addresses must be DMA/IOVA addresses for physically contiguous,
 * page-aligned buffers allocated by the caller through the platform DMA API.
 * This routine does not issue Admin commands or expose namespaces. MMIO
 * callbacks must provide correctly ordered, device-memory register access.
 * For NVMe 2.x CRMS controllers, the ready-with-media CRTO field is used;
 * controller-ready-independent-of-media mode is intentionally not selected.
 */
dak_nvme_status dak_nvme_controller_start(
    const dak_nvme_register_ops *ops,
    size_t mapped_mmio_length,
    const dak_nvme_start_config *config,
    dak_nvme_start_result *out_result
);

/* Compute the SQ/CQ doorbell offsets for an I/O queue ID. */
dak_nvme_status dak_nvme_doorbell_offsets(
    const dak_nvme_capabilities *capabilities,
    uint16_t queue_id,
    size_t mapped_mmio_length,
    uint32_t *out_submission_offset,
    uint32_t *out_completion_offset
);

#ifdef __cplusplus
}
#endif

#endif
