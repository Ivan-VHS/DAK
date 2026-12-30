#include "nvme_controller.h"

#include <assert.h>
#include <stdio.h>

#define CAP_TO(v) ((uint64_t)(v) << 24u)
#define CAP_DSTRD(v) ((uint64_t)(v) << 32u)
#define CAP_MPSMAX(v) ((uint64_t)(v) << 52u)
#define CAP_NVM (UINT64_C(1) << 37u)
#define CAP_CRWMS (UINT64_C(1) << 59u)
#define CSTS_RDY 1u
#define CSTS_CFS 2u

struct fake {
    uint64_t cap, asq, acq, now, ready_at;
    uint32_t version, cc, csts, aqa, crto;
    uint32_t delay;
    int fail_at, pending, target_ready;
    unsigned writes;
};

static uint64_t make_cap(void) {
    return UINT64_C(63) | CAP_TO(1u) | CAP_DSTRD(2u) | CAP_NVM |
        CAP_CRWMS | CAP_MPSMAX(4u);
}
static void update(struct fake *f) {
    if (f->pending && f->now >= f->ready_at) {
        if (f->target_ready) f->csts |= CSTS_RDY;
        else f->csts &= ~CSTS_RDY;
        f->pending = 0;
    }
}
static int read32(void *p, uint32_t off, uint32_t *v) {
    struct fake *f = p;
    if ((int)off == f->fail_at || v == NULL) return -1;
    update(f);
    switch (off) {
        case DAK_NVME_REG_VS: *v = f->version; return 0;
        case DAK_NVME_REG_CC: *v = f->cc; return 0;
        case DAK_NVME_REG_CSTS: *v = f->csts; return 0;
        case DAK_NVME_REG_AQA: *v = f->aqa; return 0;
        case DAK_NVME_REG_CRTO: *v = f->crto; return 0;
        default: return -1;
    }
}
static int read64(void *p, uint32_t off, uint64_t *v) {
    struct fake *f = p;
    if (off != DAK_NVME_REG_CAP || (int)off == f->fail_at || v == NULL) return -1;
    *v = f->cap; return 0;
}
static int write32(void *p, uint32_t off, uint32_t v) {
    struct fake *f = p;
    if ((int)off == f->fail_at) return -1;
    ++f->writes;
    if (off == DAK_NVME_REG_AQA) { f->aqa = v; return 0; }
    if (off == DAK_NVME_REG_CC) {
        f->cc = v; f->pending = 1; f->target_ready = (v & 1u) != 0u;
        f->ready_at = f->now + f->delay; return 0;
    }
    return -1;
}
static int write64(void *p, uint32_t off, uint64_t v) {
    struct fake *f = p;
    if ((int)off == f->fail_at) return -1;
    ++f->writes;
    if (off == DAK_NVME_REG_ASQ) f->asq = v;
    else if (off == DAK_NVME_REG_ACQ) f->acq = v;
    else return -1;
    return 0;
}
static uint64_t now_ms(void *p) { return ((struct fake *)p)->now; }
static void relax_cpu(void *p) { ++((struct fake *)p)->now; }
static dak_nvme_register_ops ops_for(struct fake *f) {
    dak_nvme_register_ops o = {f, read32, read64, write32, write64, now_ms, relax_cpu};
    return o;
}
static struct fake fake_init(void) {
    struct fake f = {0};
    f.cap = make_cap(); f.version = UINT32_C(0x00020400);
    f.crto = 1u; f.delay = 2u; f.fail_at = -1;
    return f;
}
static dak_nvme_start_config config_init(void) {
    dak_nvme_start_config c = {0};
    c.page_size_bytes = 4096u; c.admin_queue_depth = 16u; c.dma_address_bits = 48u;
    c.submission_queue.device_address = UINT64_C(0x10000);
    c.submission_queue.bytes = 4096u;
    c.completion_queue.device_address = UINT64_C(0x20000);
    c.completion_queue.bytes = 4096u;
    return c;
}

static void test_capability_decode(void) {
    dak_nvme_capabilities c;
    assert(dak_nvme_decode_capabilities(make_cap(), UINT32_C(0x00020400), &c) == DAK_NVME_OK);
    assert(c.version_major == 2u && c.version_minor == 4u && c.version_tertiary == 0u);
    assert(c.max_queue_entries == 64u && c.doorbell_stride_bytes == 16u);
    assert(c.min_page_size_bytes == 4096u && c.max_page_size_bytes == 65536u);
    assert(c.controller_ready_modes_supported == 1u && c.ready_timeout_ms == 500u);
    assert(dak_nvme_decode_capabilities((make_cap() & ~(UINT64_C(3) << 59u)) |
        (UINT64_C(2) << 59u), UINT32_C(0x00020400), &c) == DAK_NVME_INVALID_CAPABILITIES);
    assert(dak_nvme_decode_capabilities((make_cap() & ~UINT64_C(0xffff)) | UINT64_C(0xffff),
        UINT32_C(0x00020400), &c) == DAK_NVME_OK && c.max_queue_entries == 65536u);
    assert(dak_nvme_decode_capabilities((make_cap() & ~(UINT64_C(0xff) << 24u)) | CAP_TO(255u),
        UINT32_C(0x00020400), &c) == DAK_NVME_OK && c.ready_timeout_ms == 127500u);
}

static void test_start_and_crto(void) {
    struct fake f = fake_init();
    dak_nvme_register_ops o = ops_for(&f);
    dak_nvme_start_config c = config_init();
    dak_nvme_start_result r;
    f.crto = 4u; f.delay = 600u;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_OK);
    assert((f.cc & 1u) != 0u && (f.csts & CSTS_RDY) != 0u);
    assert(f.aqa == ((15u << 16u) | 15u));
    assert(f.asq == c.submission_queue.device_address && f.acq == c.completion_queue.device_address);
    assert(r.capabilities.controller_ready_with_media_timeout_ms == 2000u);
    assert(r.admin_queue_depth == 16u && r.page_size_bytes == 4096u);
}

static void test_fail_closed_before_writes(void) {
    struct fake f = fake_init();
    dak_nvme_register_ops o = ops_for(&f);
    dak_nvme_start_config c = config_init();
    dak_nvme_start_result r;
    c.submission_queue.device_address++;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_INVALID_QUEUE_MEMORY);
    assert(f.writes == 0u);
    c = config_init(); c.completion_queue.device_address = c.submission_queue.device_address + 2048u;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_INVALID_QUEUE_MEMORY);
    assert(f.writes == 0u);
    c = config_init(); c.dma_address_bits = 16u;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_INVALID_QUEUE_MEMORY);
    assert(f.writes == 0u);
    c = config_init();
    assert(dak_nvme_controller_start(&o, 0x38u, &c, &r) == DAK_NVME_MMIO_WINDOW_TOO_SMALL);
    assert(f.writes == 0u);
}

static void test_legacy_timeout_errors_and_doorbells(void) {
    struct fake f = fake_init();
    dak_nvme_register_ops o = ops_for(&f);
    dak_nvme_start_config c = config_init();
    dak_nvme_start_result r;
    dak_nvme_capabilities caps;
    uint32_t sq = 0u, cq = 0u;
    f.cap &= ~(UINT64_C(3) << 59u); f.version = UINT32_C(0x00010400);
    assert(dak_nvme_controller_start(&o, DAK_NVME_REGISTER_WINDOW_MIN, &c, &r) == DAK_NVME_OK);
    assert(r.capabilities.controller_ready_modes_supported == 0u);

    f = fake_init(); o = ops_for(&f); f.delay = 501u;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_READY_TIMEOUT);
    f = fake_init(); o = ops_for(&f); f.csts = CSTS_CFS;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_CONTROLLER_FATAL);
    f = fake_init(); o = ops_for(&f); f.fail_at = (int)DAK_NVME_REG_AQA;
    assert(dak_nvme_controller_start(&o, 0x2000u, &c, &r) == DAK_NVME_REGISTER_IO_FAILED);

    assert(dak_nvme_decode_capabilities(make_cap(), UINT32_C(0x00020400), &caps) == DAK_NVME_OK);
    assert(dak_nvme_doorbell_offsets(&caps, 3u, 0x1100u, &sq, &cq) == DAK_NVME_OK);
    assert(sq == 0x1060u && cq == 0x1070u);
    assert(dak_nvme_doorbell_offsets(&caps, UINT16_MAX, 0x1100u, &sq, &cq) ==
           DAK_NVME_DOORBELL_OUT_OF_RANGE);
}

int main(void) {
    test_capability_decode();
    test_start_and_crto();
    test_fail_closed_before_writes();
    test_legacy_timeout_errors_and_doorbells();
    puts("Duck NVMe controller contracts: ok");
    return 0;
}