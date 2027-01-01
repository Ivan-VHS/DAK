#ifndef DAK_X86_64_PIC8259_H
#define DAK_X86_64_PIC8259_H

#include <stdint.h>
#include "kernel/arch/x86_64/interrupts.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dak_pic8259_ops {
    void *context;
    uint8_t (*read8)(void *context, uint16_t port);
    void (*write8)(void *context, uint16_t port, uint8_t value);
    void (*io_wait)(void *context);
} dak_pic8259_ops;

typedef struct dak_pic8259 {
    dak_pic8259_ops ops;
    uint8_t master_mask;
    uint8_t slave_mask;
    uint8_t initialized;
    uint8_t irq_registered[16];
} dak_pic8259;

int dak_pic8259_init(dak_pic8259 *pic, const dak_pic8259_ops *ops);
int dak_pic8259_init_native(dak_pic8259 *pic);
int dak_pic8259_register_irq(dak_pic8259 *pic, uint8_t irq,
                             DAK_x86_irq_handler handler, void *handler_context);
int dak_pic8259_unregister_irq(dak_pic8259 *pic, uint8_t irq,
                               DAK_x86_irq_handler handler, void *handler_context);
int dak_pic8259_set_irq_enabled(dak_pic8259 *pic, uint8_t irq, int enabled);
uint16_t dak_pic8259_mask(const dak_pic8259 *pic);

#ifdef __cplusplus
}
#endif
#endif
