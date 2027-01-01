#include "interrupts.h"

#include "idt.h"

#include <stddef.h>
#include <stdint.h>

typedef void (*DAK_exception_stub)(void);
typedef void (*DAK_irq_stub)(void);

_Static_assert(sizeof(DAK_x86_exception_frame) == 160u,
               "x86_64 exception frame must match the assembly stack layout");
_Static_assert(offsetof(DAK_x86_exception_frame, vector) == 120u,
               "x86_64 exception vector offset mismatch");
_Static_assert(offsetof(DAK_x86_exception_frame, rip) == 136u,
               "x86_64 exception RIP offset mismatch");

#define DECLARE_EXCEPTION(number) extern void DAK_x86_isr_##number(void)
DECLARE_EXCEPTION(0);  DECLARE_EXCEPTION(1);  DECLARE_EXCEPTION(2);  DECLARE_EXCEPTION(3);
DECLARE_EXCEPTION(4);  DECLARE_EXCEPTION(5);  DECLARE_EXCEPTION(6);  DECLARE_EXCEPTION(7);
DECLARE_EXCEPTION(8);  DECLARE_EXCEPTION(9);  DECLARE_EXCEPTION(10); DECLARE_EXCEPTION(11);
DECLARE_EXCEPTION(12); DECLARE_EXCEPTION(13); DECLARE_EXCEPTION(14); DECLARE_EXCEPTION(15);
DECLARE_EXCEPTION(16); DECLARE_EXCEPTION(17); DECLARE_EXCEPTION(18); DECLARE_EXCEPTION(19);
DECLARE_EXCEPTION(20); DECLARE_EXCEPTION(21); DECLARE_EXCEPTION(22); DECLARE_EXCEPTION(23);
DECLARE_EXCEPTION(24); DECLARE_EXCEPTION(25); DECLARE_EXCEPTION(26); DECLARE_EXCEPTION(27);
DECLARE_EXCEPTION(28); DECLARE_EXCEPTION(29); DECLARE_EXCEPTION(30); DECLARE_EXCEPTION(31);
#undef DECLARE_EXCEPTION

#define DECLARE_IRQ(number) extern void DAK_x86_irq_##number(void)
DECLARE_IRQ(32); DECLARE_IRQ(33); DECLARE_IRQ(34); DECLARE_IRQ(35);
DECLARE_IRQ(36); DECLARE_IRQ(37); DECLARE_IRQ(38); DECLARE_IRQ(39);
DECLARE_IRQ(40); DECLARE_IRQ(41); DECLARE_IRQ(42); DECLARE_IRQ(43);
DECLARE_IRQ(44); DECLARE_IRQ(45); DECLARE_IRQ(46); DECLARE_IRQ(47);
#undef DECLARE_IRQ

extern void dakos_x86_dabi64_syscall_entry(void);

static dakos_idt_gate exception_idt[DAK_IDT_ENTRY_COUNT]
    __attribute__((aligned(16)));
static DAK_x86_irq_handler irq_handlers[16];
static void *irq_contexts[16];
static uint8_t idt_ready;

static DAK_exception_stub const exception_stubs[DAK_X86_EXCEPTION_COUNT] = {
    DAK_x86_isr_0, DAK_x86_isr_1, DAK_x86_isr_2, DAK_x86_isr_3,
    DAK_x86_isr_4, DAK_x86_isr_5, DAK_x86_isr_6, DAK_x86_isr_7,
    DAK_x86_isr_8, DAK_x86_isr_9, DAK_x86_isr_10, DAK_x86_isr_11,
    DAK_x86_isr_12, DAK_x86_isr_13, DAK_x86_isr_14, DAK_x86_isr_15,
    DAK_x86_isr_16, DAK_x86_isr_17, DAK_x86_isr_18, DAK_x86_isr_19,
    DAK_x86_isr_20, DAK_x86_isr_21, DAK_x86_isr_22, DAK_x86_isr_23,
    DAK_x86_isr_24, DAK_x86_isr_25, DAK_x86_isr_26, DAK_x86_isr_27,
    DAK_x86_isr_28, DAK_x86_isr_29, DAK_x86_isr_30, DAK_x86_isr_31
};

static DAK_irq_stub const irq_stubs[16] = {
    DAK_x86_irq_32, DAK_x86_irq_33, DAK_x86_irq_34, DAK_x86_irq_35,
    DAK_x86_irq_36, DAK_x86_irq_37, DAK_x86_irq_38, DAK_x86_irq_39,
    DAK_x86_irq_40, DAK_x86_irq_41, DAK_x86_irq_42, DAK_x86_irq_43,
    DAK_x86_irq_44, DAK_x86_irq_45, DAK_x86_irq_46, DAK_x86_irq_47
};

typedef struct __attribute__((packed)) DAK_idtr {
    uint16_t limit;
    uint64_t base;
} DAK_idtr;

static uint16_t current_code_selector(void) {
    uint16_t selector;
    __asm__ volatile ("mov %%cs, %0" : "=r"(selector));
    return selector;
}

int DAK_x86_interrupts_init(void) {
    const uint16_t code_selector = current_code_selector();
    if (code_selector == 0u) return 0;

    for (uint32_t vector = 0u; vector < DAK_X86_EXCEPTION_COUNT; ++vector) {
        const uint64_t handler = (uint64_t)(uintptr_t)exception_stubs[vector];
        if (DAK_idt_gate_set(
                &exception_idt[vector], handler, code_selector,
                DAK_x86_exception_ist(vector)) != DAK_IDT_OK)
            return 0;
    }

    for (uint32_t irq = 0U; irq < 16U; ++irq) {
        const uint64_t handler = (uint64_t)(uintptr_t)irq_stubs[irq];
        if (DAK_idt_gate_set(&exception_idt[32U + irq], handler,
                             code_selector, 0U) != DAK_IDT_OK)
            return 0;
    }

    if (dakos_idt_gate_set(
            &exception_idt[0x80u],
            (uint64_t)(uintptr_t)dakos_x86_dabi64_syscall_entry,
            code_selector, 0u) != DAK_IDT_OK)
        return 0;
    exception_idt[0x80u].attributes = 0xeeu;

    const DAK_idtr descriptor = {
        (uint16_t)(sizeof(exception_idt) - 1u),
        (uint64_t)(uintptr_t)exception_idt
    };
    __asm__ volatile ("lidt %0" : : "m"(descriptor) : "memory");
    idt_ready = 1U;
    return 1;
}

int DAK_x86_irq_register(uint8_t irq, DAK_x86_irq_handler handler, void *context) {
    if (irq >= 16U || handler == NULL || idt_ready != 1U ||
        irq_handlers[irq] != NULL)
        return 0;
    irq_contexts[irq] = context;
    irq_handlers[irq] = handler;
    return 1;
}

int DAK_x86_irq_unregister(uint8_t irq, DAK_x86_irq_handler handler, void *context) {
    if (irq >= 16U || handler == NULL ||
        irq_handlers[irq] != handler || irq_contexts[irq] != context)
        return 0;
    irq_handlers[irq] = NULL;
    irq_contexts[irq] = NULL;
    return 1;
}

static void pic_eoi(uint8_t irq) {
    if (irq >= 8U)
        __asm__ volatile ("outb %0, %1" : : "a"((uint8_t)0x20U), "Nd"((uint16_t)0xa0U));
    __asm__ volatile ("outb %0, %1" : : "a"((uint8_t)0x20U), "Nd"((uint16_t)0x20U));
}

void DAK_x86_irq_dispatch(uint64_t vector) {
    uint8_t irq;
    DAK_x86_irq_handler handler;
    if (vector < 32U || vector > 47U) return;
    irq = (uint8_t)(vector - 32U);
    handler = irq_handlers[irq];
    if (handler != NULL) handler(irq_contexts[irq]);
    pic_eoi(irq);
}
