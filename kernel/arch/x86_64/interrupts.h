#ifndef DAK_X86_64_INTERRUPTS_H
#define DAK_X86_64_INTERRUPTS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DAK_x86_exception_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t vector, error_code, rip, cs, rflags;
} DAK_x86_exception_frame;

typedef void (*DAK_x86_irq_handler)(void *context);

/* Pure bootstrap routing policy: #DF=IST1, NMI=IST2, #PF=IST3. */
static inline uint8_t DAK_x86_exception_ist(uint32_t vector) {
    switch (vector) {
    case 8u: return 1u;
    case 2u: return 2u;
    case 14u: return 3u;
    default: return 0u;
    }
}

/* Installs CPU exception gates, legacy PIC IRQ gates 0x20..0x2f and int 0x80. */
int DAK_x86_interrupts_init(void);
int DAK_x86_irq_register(uint8_t irq, DAK_x86_irq_handler handler, void *context);
int DAK_x86_irq_unregister(uint8_t irq, DAK_x86_irq_handler handler, void *context);
void DAK_x86_irq_dispatch(uint64_t vector);
void DAK_x86_exception_dispatch(const DAK_x86_exception_frame *frame);

#ifdef __cplusplus
}
#endif
#endif
