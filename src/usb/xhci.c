#include "dak/usb/xhci.h"

#include <string.h>

#define XHCI_CAP_CAPLENGTH 0x00U
#define XHCI_CAP_HCSPARAMS1 0x04U
#define XHCI_CAP_HCSPARAMS2 0x08U
#define XHCI_CAP_HCCPARAMS1 0x10U
#define XHCI_CAP_DBOFF 0x14U
#define XHCI_CAP_RTSOFF 0x18U

#define XHCI_USBCMD 0x00U
#define XHCI_USBSTS 0x04U
#define XHCI_PAGESIZE 0x08U
#define XHCI_CRCR 0x18U
#define XHCI_DCBAAP 0x30U
#define XHCI_CONFIG 0x38U
#define XHCI_PORTSC_BASE 0x400U
#define XHCI_PORTSC_STRIDE 0x10U

#define XHCI_USBCMD_RUN (1U << 0)
#define XHCI_USBCMD_HCRST (1U << 1)
#define XHCI_USBCMD_INTE (1U << 2)
#define XHCI_USBSTS_HCH (1U << 0)
#define XHCI_USBSTS_CNR (1U << 11)
#define XHCI_USBSTS_W1C_MASK ((1U << 2) | (1U << 3) | (1U << 4) | (1U << 10))
#define XHCI_HCC_AC64 (1U << 0)

#define XHCI_IMAN_IP (1U << 0)
#define XHCI_IMAN_IE (1U << 1)
#define XHCI_ERDP_EHB (1U << 3)

#define XHCI_PORT_CCS (1U << 0)
#define XHCI_PORT_PED (1U << 1)
#define XHCI_PORT_PR (1U << 4)
#define XHCI_PORT_PP (1U << 9)
#define XHCI_PORT_CSC (1U << 17)
#define XHCI_PORT_PEC (1U << 18)
#define XHCI_PORT_WRC (1U << 19)
#define XHCI_PORT_OCC (1U << 20)
#define XHCI_PORT_PRC (1U << 21)
#define XHCI_PORT_PLC (1U << 22)
#define XHCI_PORT_CEC (1U << 23)
#define XHCI_PORT_CHANGE_MASK (XHCI_PORT_CSC | XHCI_PORT_PEC | XHCI_PORT_WRC | \
                               XHCI_PORT_OCC | XHCI_PORT_PRC | XHCI_PORT_PLC | \
                               XHCI_PORT_CEC)

#define XHCI_TRB_TYPE_LINK 6U
#define XHCI_TRB_TYPE_COMMAND_COMPLETION 33U
#define XHCI_TRB_CYCLE (1U << 0)
#define XHCI_TRB_TOGGLE_CYCLE (1U << 1)

_Static_assert(sizeof(dak_xhci_trb) == DAK_XHCI_TRB_BYTES, "xHCI TRB must be 16 bytes");
_Static_assert(sizeof(dak_xhci_erst_entry) == 16U, "ERST entry must be 16 bytes");

static uint32_t read32(volatile uint8_t *base, uint32_t offset)
{
    volatile uint32_t *reg = (volatile uint32_t *)(void *)(base + offset);
    return *reg;
}

static void write32(volatile uint8_t *base, uint32_t offset, uint32_t value)
{
    volatile uint32_t *reg = (volatile uint32_t *)(void *)(base + offset);
    *reg = value;
}

static void write64(volatile uint8_t *base, uint32_t offset, uint64_t value)
{
    volatile uint64_t *reg = (volatile uint64_t *)(void *)(base + offset);
    *reg = value;
}

static void mmio_barrier(void)
{
    atomic_thread_fence(memory_order_seq_cst);
}

static int range_valid(size_t total, uint32_t offset, size_t length)
{
    return (size_t)offset <= total && length <= total - (size_t)offset;
}

static void relax_once(dak_xhci_controller *controller)
{
    if (controller->ops.relax != NULL)
        controller->ops.relax(controller->ops.context);
    else
        atomic_signal_fence(memory_order_seq_cst);
}

static int wait_register(
    dak_xhci_controller *controller, uint32_t offset,
    uint32_t mask, uint32_t expected, uint64_t iterations)
{
    for (uint64_t i = 0U; i < iterations; ++i) {
        if ((read32(controller->mmio, offset) & mask) == expected) return 1;
        relax_once(controller);
    }
    return 0;
}

static void release_block(dak_xhci_controller *controller, dak_xhci_dma_block *block)
{
    if (block->virtual_address != NULL && controller->ops.dma_release != NULL)
        controller->ops.dma_release(controller->ops.context, block);
    memset(block, 0, sizeof(*block));
}

static dak_xhci_status allocate_block(
    dak_xhci_controller *controller, size_t length,
    size_t alignment, dak_xhci_dma_block *block)
{
    memset(block, 0, sizeof(*block));
    if (!controller->ops.dma_allocate(
            controller->ops.context, length, alignment,
            controller->address_bits, block))
        return DAK_XHCI_DMA_FAILURE;
    if (block->virtual_address == NULL || block->length < length ||
        block->device_address > UINT64_MAX - (uint64_t)length ||
        (block->device_address & (uint64_t)(alignment - 1U)) != 0U ||
        (controller->address_bits == 32U &&
         block->device_address + (uint64_t)length > UINT64_C(0x100000000))) {
        release_block(controller, block);
        return DAK_XHCI_DMA_FAILURE;
    }
    memset(block->virtual_address, 0, length);
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_ring_init(
    dak_xhci_ring *ring, dak_xhci_trb *trbs,
    uint64_t dma_address, uint16_t capacity, int command_ring)
{
    if (ring == NULL || trbs == NULL || capacity < 4U ||
        capacity > DAK_XHCI_RING_MAX_TRBS ||
        (dma_address & 0x3fU) != 0U)
        return DAK_XHCI_INVALID_ARGUMENT;

    memset(ring, 0, sizeof(*ring));
    memset(trbs, 0, (size_t)capacity * sizeof(*trbs));
    ring->trbs = trbs;
    ring->dma_address = dma_address;
    ring->capacity = capacity;
    ring->producer_cycle = 1U;
    ring->consumer_cycle = 1U;
    ring->has_link_trb = command_ring != 0 ? 1U : 0U;
    if (ring->has_link_trb != 0U) {
        dak_xhci_trb *link = &trbs[capacity - 1U];
        link->parameter = dma_address;
        link->status = 0U;
        link->control = (XHCI_TRB_TYPE_LINK << 10U) |
                        XHCI_TRB_TOGGLE_CYCLE | XHCI_TRB_CYCLE;
    }
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_ring_push(
    dak_xhci_ring *ring, uint64_t parameter,
    uint32_t status, uint32_t control, uint64_t *trb_dma_address)
{
    uint16_t usable;
    dak_xhci_trb *trb;
    if (ring == NULL || ring->trbs == NULL || ring->capacity < 4U ||
        ring->enqueue_index >= ring->capacity)
        return DAK_XHCI_INVALID_ARGUMENT;
    usable = ring->has_link_trb != 0U
        ? (uint16_t)(ring->capacity - 1U) : ring->capacity;
    if (ring->used >= usable) return DAK_XHCI_RING_FULL;

    if (ring->has_link_trb != 0U && ring->enqueue_index == usable) {
        ring->enqueue_index = 0U;
        ring->producer_cycle ^= 1U;
        ring->trbs[usable].control =
            (XHCI_TRB_TYPE_LINK << 10U) | XHCI_TRB_TOGGLE_CYCLE |
            (ring->producer_cycle != 0U ? XHCI_TRB_CYCLE : 0U);
    }
    trb = &ring->trbs[ring->enqueue_index];
    trb->parameter = parameter;
    trb->status = status;
    trb->control = (control & ~XHCI_TRB_CYCLE) |
                   (ring->producer_cycle != 0U ? XHCI_TRB_CYCLE : 0U);
    if (trb_dma_address != NULL)
        *trb_dma_address = ring->dma_address +
            (uint64_t)ring->enqueue_index * DAK_XHCI_TRB_BYTES;
    atomic_thread_fence(memory_order_release);

    ++ring->enqueue_index;
    if (ring->enqueue_index == usable && ring->has_link_trb == 0U) {
        ring->enqueue_index = 0U;
        ring->producer_cycle ^= 1U;
    }
    ++ring->used;
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_event_ring_pop(
    dak_xhci_ring *ring, dak_xhci_trb *event_out)
{
    dak_xhci_trb event;
    uint32_t cycle;
    if (ring == NULL || event_out == NULL || ring->trbs == NULL ||
        ring->capacity < 2U || ring->has_link_trb != 0U ||
        ring->dequeue_index >= ring->capacity)
        return DAK_XHCI_INVALID_ARGUMENT;
    atomic_thread_fence(memory_order_acquire);
    event = ring->trbs[ring->dequeue_index];
    cycle = event.control & XHCI_TRB_CYCLE;
    if (cycle != (uint32_t)ring->consumer_cycle)
        return DAK_XHCI_RING_EMPTY;

    *event_out = event;
    ++ring->dequeue_index;
    if (ring->dequeue_index == ring->capacity) {
        ring->dequeue_index = 0U;
        ring->consumer_cycle ^= 1U;
    }
    return DAK_XHCI_OK;
}

static void xhci_release_all(dak_xhci_controller *c)
{
    for (uint32_t i = 0U; i < DAK_XHCI_MAX_SCRATCHPADS; ++i)
        release_block(c, &c->scratchpad_blocks[i]);
    release_block(c, &c->scratchpad_array_block);
    release_block(c, &c->erst_block);
    release_block(c, &c->event_block);
    release_block(c, &c->command_block);
    release_block(c, &c->dcbaa_block);
    c->dcbaa = NULL;
}

static dak_xhci_status xhci_allocate_structures(dak_xhci_controller *c)
{
    dak_xhci_status status;
    uint32_t slots = c->max_slots;

    status = allocate_block(c, ((size_t)slots + 1U) * sizeof(uint64_t),
                            64U, &c->dcbaa_block);
    if (status != DAK_XHCI_OK) return status;
    status = allocate_block(c, DAK_XHCI_RING_MAX_TRBS * sizeof(dak_xhci_trb),
                            64U, &c->command_block);
    if (status != DAK_XHCI_OK) return status;
    status = allocate_block(c, DAK_XHCI_RING_MAX_TRBS * sizeof(dak_xhci_trb),
                            64U, &c->event_block);
    if (status != DAK_XHCI_OK) return status;
    status = allocate_block(c, sizeof(dak_xhci_erst_entry), 64U, &c->erst_block);
    if (status != DAK_XHCI_OK) return status;

    c->dcbaa = (uint64_t *)c->dcbaa_block.virtual_address;
    if (dak_xhci_ring_init(&c->command_ring,
            (dak_xhci_trb *)c->command_block.virtual_address,
            c->command_block.device_address, DAK_XHCI_RING_MAX_TRBS, 1) != DAK_XHCI_OK)
        return DAK_XHCI_DMA_FAILURE;
    if (dak_xhci_ring_init(&c->event_ring,
            (dak_xhci_trb *)c->event_block.virtual_address,
            c->event_block.device_address, DAK_XHCI_RING_MAX_TRBS, 0) != DAK_XHCI_OK)
        return DAK_XHCI_DMA_FAILURE;

    if (c->scratchpad_count != 0U) {
        status = allocate_block(c, (size_t)c->scratchpad_count * sizeof(uint64_t),
                                64U, &c->scratchpad_array_block);
        if (status != DAK_XHCI_OK) return status;
        uint64_t *array = (uint64_t *)c->scratchpad_array_block.virtual_address;
        for (uint32_t i = 0U; i < c->scratchpad_count; ++i) {
            status = allocate_block(c, 4096U, 4096U, &c->scratchpad_blocks[i]);
            if (status != DAK_XHCI_OK) return status;
            array[i] = c->scratchpad_blocks[i].device_address;
        }
        c->dcbaa[0] = c->scratchpad_array_block.device_address;
    }

    dak_xhci_erst_entry *erst =
        (dak_xhci_erst_entry *)c->erst_block.virtual_address;
    erst->ring_segment_address = c->event_block.device_address;
    erst->ring_segment_size = DAK_XHCI_RING_MAX_TRBS;
    erst->reserved = 0U;
    return DAK_XHCI_OK;
}

static void xhci_write_event_dequeue(dak_xhci_controller *c)
{
    uint32_t intr = c->runtime_offset + 0x20U;
    uint64_t address = c->event_ring.dma_address +
        (uint64_t)c->event_ring.dequeue_index * DAK_XHCI_TRB_BYTES;
    write64(c->mmio, intr + 0x18U, address | XHCI_ERDP_EHB);
    write32(c->mmio, intr + 0x00U, XHCI_IMAN_IP | XHCI_IMAN_IE);
}

dak_xhci_status dak_xhci_controller_init(
    dak_xhci_controller *c, volatile void *mmio,
    size_t mmio_length, const dak_xhci_ops *ops,
    uint64_t timeout_iterations)
{
    uint32_t hcs1, hcs2, hcc, dboff, rtsoff;
    uint8_t cap_length;
    dak_xhci_status status;

    if (c == NULL || mmio == NULL || ops == NULL ||
        ops->dma_allocate == NULL || ops->dma_release == NULL ||
        timeout_iterations == 0U)
        return DAK_XHCI_INVALID_ARGUMENT;

    memset(c, 0, sizeof(*c));
    c->mmio = (volatile uint8_t *)mmio;
    c->mmio_length = mmio_length;
    c->ops = *ops;
    c->command_timeout_iterations = timeout_iterations;

    if (!range_valid(mmio_length, XHCI_CAP_RTSOFF, 4U))
        return DAK_XHCI_INVALID_REGISTER_WINDOW;
    cap_length = c->mmio[XHCI_CAP_CAPLENGTH];
    if (cap_length < 0x20U || !range_valid(mmio_length, cap_length, 0x40U))
        return DAK_XHCI_INVALID_REGISTER_WINDOW;

    c->capability_length = cap_length;
    c->operational_offset = cap_length;
    hcs1 = read32(c->mmio, XHCI_CAP_HCSPARAMS1);
    hcs2 = read32(c->mmio, XHCI_CAP_HCSPARAMS2);
    hcc = read32(c->mmio, XHCI_CAP_HCCPARAMS1);
    dboff = read32(c->mmio, XHCI_CAP_DBOFF) & ~0x3U;
    rtsoff = read32(c->mmio, XHCI_CAP_RTSOFF) & ~0x1fU;

    c->interface_version = (uint16_t)(
        (uint16_t)c->mmio[2] | ((uint16_t)c->mmio[3] << 8U));
    c->max_slots = (uint8_t)(hcs1 & 0xffU);
    c->max_ports = (uint8_t)((hcs1 >> 24U) & 0xffU);
    c->scratchpad_count =
        ((hcs2 >> 27U) & 0x1fU) | ((hcs2 >> 16U) & 0x3e0U);
    c->address_bits = (hcc & XHCI_HCC_AC64) != 0U ? 64U : 32U;
    c->doorbell_offset = dboff;
    c->runtime_offset = rtsoff;

    if (c->interface_version < 0x0100U || c->max_slots == 0U ||
        c->max_ports == 0U || c->scratchpad_count > DAK_XHCI_MAX_SCRATCHPADS)
        return c->scratchpad_count > DAK_XHCI_MAX_SCRATCHPADS
            ? DAK_XHCI_UNSUPPORTED_SCRATCHPADS
            : DAK_XHCI_UNSUPPORTED_CONTROLLER;
    if (!range_valid(mmio_length, c->operational_offset, 0x400U) ||
        !range_valid(mmio_length, dboff, ((size_t)c->max_slots + 1U) * 4U) ||
        !range_valid(mmio_length, rtsoff, 0x40U) ||
        !range_valid(mmio_length, c->operational_offset + XHCI_PORTSC_BASE,
                     (size_t)c->max_ports * XHCI_PORTSC_STRIDE))
        return DAK_XHCI_INVALID_REGISTER_WINDOW;

    /* A 4 KiB controller page is mandatory for this implementation. */
    if ((read32(c->mmio, c->operational_offset + XHCI_PAGESIZE) & 1U) == 0U)
        return DAK_XHCI_UNSUPPORTED_CONTROLLER;

    /* Stop the controller before reset; do not issue DMA before bus mastering is qualified. */
    write32(c->mmio, c->operational_offset + XHCI_USBCMD,
            read32(c->mmio, c->operational_offset + XHCI_USBCMD) & ~XHCI_USBCMD_RUN);
    if (!wait_register(c, c->operational_offset + XHCI_USBSTS,
                       XHCI_USBSTS_HCH, XHCI_USBSTS_HCH, timeout_iterations))
        return DAK_XHCI_TIMEOUT;

    write32(c->mmio, c->operational_offset + XHCI_USBCMD,
            read32(c->mmio, c->operational_offset + XHCI_USBCMD) |
            XHCI_USBCMD_HCRST);
    if (!wait_register(c, c->operational_offset + XHCI_USBCMD,
                       XHCI_USBCMD_HCRST, 0U, timeout_iterations) ||
        !wait_register(c, c->operational_offset + XHCI_USBSTS,
                       XHCI_USBSTS_CNR, 0U, timeout_iterations))
        return DAK_XHCI_TIMEOUT;

    status = xhci_allocate_structures(c);
    if (status != DAK_XHCI_OK) {
        xhci_release_all(c);
        return status;
    }

    write64(c->mmio, c->operational_offset + XHCI_DCBAAP,
            c->dcbaa_block.device_address);
    write64(c->mmio, c->operational_offset + XHCI_CRCR,
            c->command_ring.dma_address | 1U);
    write32(c->mmio, c->operational_offset + XHCI_CONFIG, c->max_slots);

    {
        uint32_t intr = c->runtime_offset + 0x20U;
        write32(c->mmio, intr + 0x08U, 1U);
        write64(c->mmio, intr + 0x10U, c->erst_block.device_address);
        write64(c->mmio, intr + 0x18U, c->event_ring.dma_address);
        write32(c->mmio, intr + 0x04U, 0U);
        write32(c->mmio, intr + 0x00U, XHCI_IMAN_IP);
    }

    atomic_store_explicit(&c->software_event_write, 0U, memory_order_relaxed);
    atomic_store_explicit(&c->software_event_read, 0U, memory_order_relaxed);
    mmio_barrier();
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_controller_start(dak_xhci_controller *c)
{
    uint32_t command, intr;
    if (c == NULL || c->mmio == NULL || c->dcbaa == NULL)
        return DAK_XHCI_INVALID_ARGUMENT;
    if (c->running != 0U) return DAK_XHCI_OK;

    if (c->ops.irq_install != NULL) {
        if (c->ops.irq_enable == NULL || c->ops.irq_disable == NULL ||
            c->ops.irq_remove == NULL ||
            !c->ops.irq_install(c->ops.context, dak_xhci_irq_service, c,
                                &c->irq_token))
            return DAK_XHCI_IRQ_FAILURE;
        c->irq_installed = 1U;
    }

    intr = c->runtime_offset + 0x20U;
    write32(c->mmio, intr + 0x00U, XHCI_IMAN_IP | XHCI_IMAN_IE);
    command = read32(c->mmio, c->operational_offset + XHCI_USBCMD);
    command &= ~XHCI_USBCMD_HCRST;
    command |= XHCI_USBCMD_RUN | XHCI_USBCMD_INTE;
    write32(c->mmio, c->operational_offset + XHCI_USBCMD, command);
    mmio_barrier();
    if (!wait_register(c, c->operational_offset + XHCI_USBSTS,
                       XHCI_USBSTS_HCH, 0U, c->command_timeout_iterations)) {
        if (c->irq_installed != 0U) {
            c->ops.irq_disable(c->ops.context, c->irq_token);
            c->ops.irq_remove(c->ops.context, c->irq_token);
            c->irq_installed = 0U;
        }
        return DAK_XHCI_TIMEOUT;
    }
    if (c->irq_installed != 0U &&
        !c->ops.irq_enable(c->ops.context, c->irq_token)) {
        write32(c->mmio, c->operational_offset + XHCI_USBCMD,
                command & ~(XHCI_USBCMD_RUN | XHCI_USBCMD_INTE));
        c->ops.irq_remove(c->ops.context, c->irq_token);
        c->irq_installed = 0U;
        return DAK_XHCI_IRQ_FAILURE;
    }
    c->running = 1U;
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_controller_stop(dak_xhci_controller *c)
{
    if (c == NULL || c->mmio == NULL) return DAK_XHCI_INVALID_ARGUMENT;
    if (c->running != 0U) {
        if (c->irq_installed != 0U)
            c->ops.irq_disable(c->ops.context, c->irq_token);
        write32(c->mmio, c->operational_offset + XHCI_USBCMD,
                read32(c->mmio, c->operational_offset + XHCI_USBCMD) &
                ~(XHCI_USBCMD_RUN | XHCI_USBCMD_INTE));
        if (!wait_register(c, c->operational_offset + XHCI_USBSTS,
                           XHCI_USBSTS_HCH, XHCI_USBSTS_HCH,
                           c->command_timeout_iterations))
            return DAK_XHCI_TIMEOUT;
        c->running = 0U;
    }
    if (c->irq_installed != 0U) {
        c->ops.irq_remove(c->ops.context, c->irq_token);
        c->irq_installed = 0U;
    }
    xhci_release_all(c);
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_command_submit(
    dak_xhci_controller *c, uint64_t parameter,
    uint32_t status, uint32_t command_control,
    uint64_t *command_trb_dma)
{
    dak_xhci_status result;
    if (c == NULL || c->running == 0U) return DAK_XHCI_CONTROLLER_STOPPED;
    result = dak_xhci_ring_push(&c->command_ring, parameter, status,
                                command_control, command_trb_dma);
    if (result != DAK_XHCI_OK) return result;
    mmio_barrier();
    write32(c->mmio, c->doorbell_offset, 0U);
    return DAK_XHCI_OK;
}

static dak_xhci_status event_ring_harvest(dak_xhci_controller *c)
{
    dak_xhci_trb event;
    for (;;) {
        uint32_t write_index, read_index, next;
        dak_xhci_status status;
        write_index = atomic_load_explicit(&c->software_event_write, memory_order_relaxed);
        read_index = atomic_load_explicit(&c->software_event_read, memory_order_acquire);
        next = (write_index + 1U) % DAK_XHCI_EVENT_QUEUE_CAPACITY;
        if (next == read_index) break;
        status = dak_xhci_event_ring_pop(&c->event_ring, &event);
        if (status == DAK_XHCI_RING_EMPTY) break;
        if (status != DAK_XHCI_OK) return status;
        if (((event.control >> 10U) & 0x3fU) == XHCI_TRB_TYPE_COMMAND_COMPLETION &&
            c->command_ring.used != 0U) {
            --c->command_ring.used;
        }
        c->software_events[write_index] = event;
        atomic_store_explicit(&c->software_event_write, next, memory_order_release);
    }
    xhci_write_event_dequeue(c);
    return DAK_XHCI_OK;
}

void dak_xhci_irq_service(void *handler_context)
{
    dak_xhci_controller *c = (dak_xhci_controller *)handler_context;
    if (c == NULL || c->running == 0U) return;
    (void)event_ring_harvest(c);
}

dak_xhci_status dak_xhci_event_poll(
    dak_xhci_controller *c, dak_xhci_trb *event_out)
{
    uint32_t read_index, write_index, next;
    if (c == NULL || event_out == NULL || c->dcbaa == NULL)
        return DAK_XHCI_INVALID_ARGUMENT;
    if (c->running == 0U) return DAK_XHCI_CONTROLLER_STOPPED;
    (void)event_ring_harvest(c);
    read_index = atomic_load_explicit(&c->software_event_read, memory_order_relaxed);
    write_index = atomic_load_explicit(&c->software_event_write, memory_order_acquire);
    if (read_index == write_index) return DAK_XHCI_RING_EMPTY;
    *event_out = c->software_events[read_index];
    next = (read_index + 1U) % DAK_XHCI_EVENT_QUEUE_CAPACITY;
    atomic_store_explicit(&c->software_event_read, next, memory_order_release);
    return DAK_XHCI_OK;
}

dak_xhci_status dak_xhci_port_reset(
    dak_xhci_controller *c, uint8_t port_number,
    uint64_t timeout_iterations, uint32_t *port_status_out)
{
    uint32_t offset, value;
    if (c == NULL || c->mmio == NULL || port_number == 0U ||
        port_number > c->max_ports || timeout_iterations == 0U)
        return DAK_XHCI_INVALID_ARGUMENT;
    if (c->running == 0U) return DAK_XHCI_CONTROLLER_STOPPED;

    offset = c->operational_offset + XHCI_PORTSC_BASE +
        ((uint32_t)port_number - 1U) * XHCI_PORTSC_STRIDE;
    value = read32(c->mmio, offset);
    if ((value & XHCI_PORT_CCS) == 0U) return DAK_XHCI_PORT_DISCONNECTED;

    /* Preserve read/write state and write ones only for change bits being cleared. */
    value = (value & ~XHCI_PORT_CHANGE_MASK) | XHCI_PORT_PP | XHCI_PORT_PR;
    write32(c->mmio, offset, value);
    mmio_barrier();

    for (uint64_t i = 0U; i < timeout_iterations; ++i) {
        value = read32(c->mmio, offset);
        if ((value & XHCI_PORT_CCS) == 0U) return DAK_XHCI_PORT_DISCONNECTED;
        if ((value & XHCI_PORT_PR) == 0U) {
            if ((value & XHCI_PORT_PED) == 0U)
                return DAK_XHCI_PORT_RESET_FAILED;
            if (port_status_out != NULL) *port_status_out = value;
            /* Clear only observed change bits. */
            write32(c->mmio, offset, value & XHCI_PORT_CHANGE_MASK);
            return DAK_XHCI_OK;
        }
        relax_once(c);
    }
    return DAK_XHCI_TIMEOUT;
}

const char *dak_xhci_status_name(dak_xhci_status status)
{
    switch (status) {
    case DAK_XHCI_OK: return "ok";
    case DAK_XHCI_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_XHCI_INVALID_REGISTER_WINDOW: return "invalid-register-window";
    case DAK_XHCI_UNSUPPORTED_CONTROLLER: return "unsupported-controller";
    case DAK_XHCI_TIMEOUT: return "timeout";
    case DAK_XHCI_DMA_FAILURE: return "dma-failure";
    case DAK_XHCI_IRQ_FAILURE: return "irq-failure";
    case DAK_XHCI_RING_FULL: return "ring-full";
    case DAK_XHCI_RING_EMPTY: return "ring-empty";
    case DAK_XHCI_CONTROLLER_STOPPED: return "controller-stopped";
    case DAK_XHCI_BAD_EVENT: return "bad-event";
    case DAK_XHCI_PORT_DISCONNECTED: return "port-disconnected";
    case DAK_XHCI_PORT_RESET_FAILED: return "port-reset-failed";
    case DAK_XHCI_UNSUPPORTED_SCRATCHPADS: return "unsupported-scratchpads";
    default: return "unknown";
    }
}
