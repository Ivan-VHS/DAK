#include "dak/arch/x86_64/pic8259.h"

#include <string.h>

#define PIC_MASTER_COMMAND 0x20U
#define PIC_MASTER_DATA 0x21U
#define PIC_SLAVE_COMMAND 0xa0U
#define PIC_SLAVE_DATA 0xa1U
#define PIC_EOI 0x20U
#define PIC_ICW1_INIT 0x10U
#define PIC_ICW1_ICW4 0x01U

#if defined(__x86_64__) || defined(__i386__)
static uint8_t native_read8(void *context, uint16_t port)
{
    uint8_t value;
    (void)context;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static void native_write8(void *context, uint16_t port, uint8_t value)
{
    (void)context;
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static void native_io_wait(void *context)
{
    (void)context;
    __asm__ volatile ("outb %%al, $0x80" : : "a"((uint8_t)0));
}
#endif

static void io_wait(dak_pic8259 *pic)
{
    if (pic->ops.io_wait != NULL) pic->ops.io_wait(pic->ops.context);
}

static void write_port(dak_pic8259 *pic, uint16_t port, uint8_t value)
{
    pic->ops.write8(pic->ops.context, port, value);
    io_wait(pic);
}

static void update_masks(dak_pic8259 *pic)
{
    /* Slave interrupts always require the master cascade line to be unmasked. */
    if (pic->slave_mask != 0xffU) pic->master_mask &= (uint8_t)~(1U << 2U);
    else pic->master_mask |= (uint8_t)(1U << 2U);
    write_port(pic, PIC_MASTER_DATA, pic->master_mask);
    write_port(pic, PIC_SLAVE_DATA, pic->slave_mask);
}

int dak_pic8259_init(dak_pic8259 *pic, const dak_pic8259_ops *ops)
{
    if (pic == NULL || ops == NULL || ops->read8 == NULL || ops->write8 == NULL)
        return 0;
    memset(pic, 0, sizeof(*pic));
    pic->ops = *ops;

    /* Start from masked state. Never expose legacy IRQs during remapping. */
    pic->master_mask = 0xffU;
    pic->slave_mask = 0xffU;
    write_port(pic, PIC_MASTER_DATA, 0xffU);
    write_port(pic, PIC_SLAVE_DATA, 0xffU);

    write_port(pic, PIC_MASTER_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    write_port(pic, PIC_SLAVE_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    write_port(pic, PIC_MASTER_DATA, 0x20U); /* vectors 0x20..0x27 */
    write_port(pic, PIC_SLAVE_DATA, 0x28U);  /* vectors 0x28..0x2f */
    write_port(pic, PIC_MASTER_DATA, 0x04U); /* slave connected to IRQ2 */
    write_port(pic, PIC_SLAVE_DATA, 0x02U);  /* cascade identity */
    write_port(pic, PIC_MASTER_DATA, 0x01U); /* 8086 mode */
    write_port(pic, PIC_SLAVE_DATA, 0x01U);
    update_masks(pic);
    pic->initialized = 1U;
    return 1;
}

int dak_pic8259_init_native(dak_pic8259 *pic)
{
#if defined(__x86_64__) || defined(__i386__)
    const dak_pic8259_ops ops = {
        NULL, native_read8, native_write8, native_io_wait
    };
    return dak_pic8259_init(pic, &ops);
#else
    (void)pic;
    return 0;
#endif
}

int dak_pic8259_register_irq(
    dak_pic8259 *pic, uint8_t irq,
    DAK_x86_irq_handler handler, void *handler_context)
{
    if (pic == NULL || pic->initialized != 1U || irq >= 16U ||
        handler == NULL || pic->irq_registered[irq] != 0U)
        return 0;
    if (!DAK_x86_irq_register(irq, handler, handler_context)) return 0;
    pic->irq_registered[irq] = 1U;
    return 1;
}

int dak_pic8259_unregister_irq(
    dak_pic8259 *pic, uint8_t irq,
    DAK_x86_irq_handler handler, void *handler_context)
{
    if (pic == NULL || pic->initialized != 1U || irq >= 16U ||
        pic->irq_registered[irq] == 0U)
        return 0;
    if (!dak_pic8259_set_irq_enabled(pic, irq, 0)) return 0;
    if (!DAK_x86_irq_unregister(irq, handler, handler_context)) return 0;
    pic->irq_registered[irq] = 0U;
    return 1;
}

int dak_pic8259_set_irq_enabled(dak_pic8259 *pic, uint8_t irq, int enabled)
{
    uint8_t bit;
    if (pic == NULL || pic->initialized != 1U || irq >= 16U)
        return 0;
    if (enabled != 0 && pic->irq_registered[irq] == 0U) return 0;
    if (irq < 8U) {
        bit = (uint8_t)(1U << irq);
        if (enabled != 0) pic->master_mask &= (uint8_t)~bit;
        else pic->master_mask |= bit;
    } else {
        bit = (uint8_t)(1U << (irq - 8U));
        if (enabled != 0) pic->slave_mask &= (uint8_t)~bit;
        else pic->slave_mask |= bit;
    }
    update_masks(pic);
    return 1;
}

uint16_t dak_pic8259_mask(const dak_pic8259 *pic)
{
    if (pic == NULL || pic->initialized != 1U) return UINT16_MAX;
    return (uint16_t)pic->master_mask |
           ((uint16_t)pic->slave_mask << 8U);
}
