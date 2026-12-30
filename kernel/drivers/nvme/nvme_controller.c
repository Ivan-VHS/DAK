#include "nvme_controller.h"

#define CAP_MQES_MASK UINT64_C(0xffff)
#define CAP_CQR (UINT64_C(1) << 16u)
#define CAP_TO_MASK (UINT64_C(0xff) << 24u)
#define CAP_DSTRD_MASK (UINT64_C(0xf) << 32u)
#define CAP_CSS_NVM (UINT64_C(1) << 37u)
#define CAP_MPSMIN_MASK (UINT64_C(0xf) << 48u)
#define CAP_MPSMAX_MASK (UINT64_C(0xf) << 52u)
#define CAP_CRMS_MASK (UINT64_C(3) << 59u)
#define CAP_CRMS_CRWMS (UINT64_C(1) << 59u)

#define CC_EN (UINT32_C(1) << 0u)
#define CC_MPS_SHIFT 7u
#define CC_IOSQES_SHIFT 16u
#define CC_IOCQES_SHIFT 20u
#define CSTS_RDY (UINT32_C(1) << 0u)
#define CSTS_CFS (UINT32_C(1) << 1u)

static uint32_t field_u32(uint64_t value, unsigned shift, uint64_t mask) {
    return (uint32_t)((value & mask) >> shift);
}

static void clear_bytes(void *memory, size_t length) {
    uint8_t *bytes = (uint8_t *)memory;
    for (size_t i = 0u; i < length; ++i) bytes[i] = 0u;
}

static int is_power_of_two(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static uint32_t log2_power_of_two(uint32_t value) {
    uint32_t shift = 0u;
    while (value > 1u) { value >>= 1u; ++shift; }
    return shift;
}

static int address_range_fits(uint64_t start, size_t bytes, uint8_t bits) {
    uint64_t maximum;
    if (bytes == 0u || bits == 0u || bits > 64u) return 0;
    maximum = bits == 64u ? UINT64_MAX : (UINT64_C(1) << bits) - 1u;
    return start <= maximum && (uint64_t)(bytes - 1u) <= maximum - start;
}

static int ranges_overlap(uint64_t a, size_t a_bytes, uint64_t b, size_t b_bytes) {
    if (a_bytes == 0u || b_bytes == 0u) return 0;
    if (a <= b) return b - a <= (uint64_t)(a_bytes - 1u);
    return a - b <= (uint64_t)(b_bytes - 1u);
}

static dak_nvme_status read32(const dak_nvme_register_ops *ops,
                              uint32_t offset, uint32_t *value) {
    return ops->read32(ops->context, offset, value) == 0
        ? DAK_NVME_OK : DAK_NVME_REGISTER_IO_FAILED;
}

static dak_nvme_status write32(const dak_nvme_register_ops *ops,
                               uint32_t offset, uint32_t value) {
    return ops->write32(ops->context, offset, value) == 0
        ? DAK_NVME_OK : DAK_NVME_REGISTER_IO_FAILED;
}

static dak_nvme_status wait_ready(const dak_nvme_register_ops *ops,
                                  uint32_t timeout_ms, int ready) {
    const uint64_t start = ops->now_ms(ops->context);
    for (uint32_t poll = 0u; poll < DAK_NVME_MAX_READY_POLLS; ++poll) {
        uint32_t csts = 0u;
        const dak_nvme_status status = read32(ops, DAK_NVME_REG_CSTS, &csts);
        if (status != DAK_NVME_OK) return status;
        if ((csts & CSTS_CFS) != 0u) return DAK_NVME_CONTROLLER_FATAL;
        if (((csts & CSTS_RDY) != 0u) == (ready != 0)) return DAK_NVME_OK;
        {
            const uint64_t now = ops->now_ms(ops->context);
            if (now < start || now - start >= timeout_ms) return DAK_NVME_READY_TIMEOUT;
        }
        ops->relax(ops->context);
    }
    return DAK_NVME_READY_TIMEOUT;
}

static dak_nvme_status validate_queues(const dak_nvme_start_config *config,
                                       const dak_nvme_capabilities *caps) {
    const size_t sq_required = (size_t)config->admin_queue_depth * DAK_NVME_ADMIN_SQ_ENTRY_BYTES;
    const size_t cq_required = (size_t)config->admin_queue_depth * DAK_NVME_ADMIN_CQ_ENTRY_BYTES;
    const uint32_t shift = log2_power_of_two(config->page_size_bytes);

    if (config->admin_queue_depth < DAK_NVME_ADMIN_QUEUE_MIN_DEPTH ||
        config->admin_queue_depth > DAK_NVME_ADMIN_QUEUE_MAX_DEPTH ||
        config->admin_queue_depth > caps->max_queue_entries ||
        config->dma_address_bits == 0u || config->dma_address_bits > 64u ||
        !is_power_of_two(config->page_size_bytes) ||
        config->page_size_bytes < caps->min_page_size_bytes ||
        config->page_size_bytes > caps->max_page_size_bytes ||
        shift < 12u || shift - 12u > 15u) return DAK_NVME_INVALID_QUEUE_MEMORY;

    if (config->submission_queue.device_address == 0u ||
        config->completion_queue.device_address == 0u ||
        config->submission_queue.bytes < sq_required ||
        config->completion_queue.bytes < cq_required ||
        config->submission_queue.device_address % config->page_size_bytes != 0u ||
        config->completion_queue.device_address % config->page_size_bytes != 0u ||
        !address_range_fits(config->submission_queue.device_address,
                            config->submission_queue.bytes, config->dma_address_bits) ||
        !address_range_fits(config->completion_queue.device_address,
                            config->completion_queue.bytes, config->dma_address_bits) ||
        ranges_overlap(config->submission_queue.device_address,
                       config->submission_queue.bytes,
                       config->completion_queue.device_address,
                       config->completion_queue.bytes)) return DAK_NVME_INVALID_QUEUE_MEMORY;
    return DAK_NVME_OK;
}

dak_nvme_status dak_nvme_decode_capabilities(uint64_t cap, uint32_t version,
                                              dak_nvme_capabilities *out) {
    dak_nvme_capabilities value;
    const uint32_t min_page_exp = field_u32(cap, 48u, CAP_MPSMIN_MASK);
    const uint32_t max_page_exp = field_u32(cap, 52u, CAP_MPSMAX_MASK);
    const uint32_t dstrd = field_u32(cap, 32u, CAP_DSTRD_MASK);
    const uint32_t timeout = field_u32(cap, 24u, CAP_TO_MASK);
    if (out == NULL) return DAK_NVME_INVALID_ARGUMENT;
    clear_bytes(&value, sizeof(value));

    value.max_queue_entries = field_u32(cap, 0u, CAP_MQES_MASK) + 1u;
    value.contiguous_io_queues_required = (uint8_t)((cap & CAP_CQR) != 0u);
    value.nvm_command_set_supported = (uint8_t)((cap & CAP_CSS_NVM) != 0u);
    value.controller_ready_modes_supported = (uint8_t)field_u32(cap, 59u, CAP_CRMS_MASK);
    if (value.max_queue_entries < DAK_NVME_ADMIN_QUEUE_MIN_DEPTH ||
        min_page_exp > max_page_exp ||
        (value.controller_ready_modes_supported != 0u && (cap & CAP_CRMS_CRWMS) == 0u)) {
        return DAK_NVME_INVALID_CAPABILITIES;
    }

    value.ready_timeout_units_500ms = (uint8_t)timeout;
    value.ready_timeout_ms = timeout == 0u ? 500u : timeout * 500u;
    value.controller_ready_with_media_timeout_ms = value.ready_timeout_ms;
    value.doorbell_stride_exponent = (uint8_t)dstrd;
    value.doorbell_stride_bytes = UINT32_C(1) << (2u + dstrd);
    value.min_page_size_exponent = (uint8_t)min_page_exp;
    value.max_page_size_exponent = (uint8_t)max_page_exp;
    value.min_page_size_bytes = UINT32_C(1) << (12u + min_page_exp);
    value.max_page_size_bytes = UINT32_C(1) << (12u + max_page_exp);
    value.version_tertiary = (uint8_t)(version & 0xffu);
    value.version_minor = (uint8_t)((version >> 8u) & 0xffu);
    value.version_major = (uint16_t)(version >> 16u);
    *out = value;
    return DAK_NVME_OK;
}

dak_nvme_status dak_nvme_controller_start(const dak_nvme_register_ops *ops,
                                           size_t mmio_length,
                                           const dak_nvme_start_config *config,
                                           dak_nvme_start_result *out) {
    uint64_t cap = 0u;
    uint32_t version = 0u, csts = 0u, crto = 0u;
    uint32_t cc, page_exp, depth_minus_one;
    dak_nvme_start_result result;
    dak_nvme_status status;

    if (out != NULL) clear_bytes(out, sizeof(*out));
    if (ops == NULL || config == NULL || out == NULL || ops->read32 == NULL ||
        ops->read64 == NULL || ops->write32 == NULL || ops->write64 == NULL ||
        ops->now_ms == NULL || ops->relax == NULL) return DAK_NVME_INVALID_ARGUMENT;
    if (mmio_length < DAK_NVME_REGISTER_WINDOW_MIN) return DAK_NVME_MMIO_WINDOW_TOO_SMALL;
    clear_bytes(&result, sizeof(result));
    if (ops->read64(ops->context, DAK_NVME_REG_CAP, &cap) != 0 ||
        ops->read32(ops->context, DAK_NVME_REG_VS, &version) != 0) return DAK_NVME_REGISTER_IO_FAILED;
    status = dak_nvme_decode_capabilities(cap, version, &result.capabilities);
    if (status != DAK_NVME_OK) return status;
    if (result.capabilities.nvm_command_set_supported == 0u) return DAK_NVME_UNSUPPORTED_COMMAND_SET;
    status = validate_queues(config, &result.capabilities);
    if (status != DAK_NVME_OK) return status;

    if (result.capabilities.controller_ready_modes_supported != 0u) {
        if (mmio_length < DAK_NVME_CRTO_REGISTER_END) return DAK_NVME_MMIO_WINDOW_TOO_SMALL;
        status = read32(ops, DAK_NVME_REG_CRTO, &crto);
        if (status != DAK_NVME_OK) return status;
        crto &= UINT32_C(0xffff);
        result.capabilities.controller_ready_with_media_timeout_ms = crto == 0u ? 500u : crto * 500u;
    }

    status = read32(ops, DAK_NVME_REG_CC, &result.controller_configuration);
    if (status != DAK_NVME_OK) return status;
    status = read32(ops, DAK_NVME_REG_CSTS, &csts);
    if (status != DAK_NVME_OK) return status;
    if ((csts & CSTS_CFS) != 0u) return DAK_NVME_CONTROLLER_FATAL;
    if ((result.controller_configuration & CC_EN) != 0u || (csts & CSTS_RDY) != 0u) {
        status = write32(ops, DAK_NVME_REG_CC, result.controller_configuration & ~CC_EN);
        if (status != DAK_NVME_OK) return status;
        status = wait_ready(ops, result.capabilities.ready_timeout_ms, 0);
        if (status != DAK_NVME_OK) return status;
    }

    page_exp = log2_power_of_two(config->page_size_bytes) - 12u;
    depth_minus_one = (uint32_t)config->admin_queue_depth - 1u;
    result.admin_queue_attributes = depth_minus_one | (depth_minus_one << 16u);
    status = write32(ops, DAK_NVME_REG_AQA, result.admin_queue_attributes);
    if (status != DAK_NVME_OK) return status;
    if (ops->write64(ops->context, DAK_NVME_REG_ASQ, config->submission_queue.device_address) != 0 ||
        ops->write64(ops->context, DAK_NVME_REG_ACQ, config->completion_queue.device_address) != 0) {
        return DAK_NVME_REGISTER_IO_FAILED;
    }
    cc = CC_EN | (page_exp << CC_MPS_SHIFT) | (6u << CC_IOSQES_SHIFT) | (4u << CC_IOCQES_SHIFT);
    status = write32(ops, DAK_NVME_REG_CC, cc);
    if (status != DAK_NVME_OK) return status;
    status = wait_ready(ops, result.capabilities.controller_ready_with_media_timeout_ms, 1);
    if (status != DAK_NVME_OK) return status;

    result.controller_configuration = cc;
    result.admin_queue_depth = config->admin_queue_depth;
    result.page_size_bytes = config->page_size_bytes;
    result.submission_queue_address = config->submission_queue.device_address;
    result.completion_queue_address = config->completion_queue.device_address;
    *out = result;
    return DAK_NVME_OK;
}

dak_nvme_status dak_nvme_doorbell_offsets(const dak_nvme_capabilities *caps,
                                            uint16_t queue_id, size_t mmio_length,
                                            uint32_t *sq, uint32_t *cq) {
    uint64_t sq_offset, cq_offset, stride;
    if (caps == NULL || sq == NULL || cq == NULL || caps->doorbell_stride_bytes < 4u ||
        (caps->doorbell_stride_bytes & 3u) != 0u) return DAK_NVME_INVALID_ARGUMENT;
    stride = caps->doorbell_stride_bytes;
    sq_offset = DAK_NVME_REG_DOORBELL + (uint64_t)queue_id * 2u * stride;
    cq_offset = sq_offset + stride;
    if (sq_offset > UINT32_MAX || cq_offset > UINT32_MAX ||
        sq_offset + 4u > mmio_length || cq_offset + 4u > mmio_length) {
        return DAK_NVME_DOORBELL_OUT_OF_RANGE;
    }
    *sq = (uint32_t)sq_offset;
    *cq = (uint32_t)cq_offset;
    return DAK_NVME_OK;
}