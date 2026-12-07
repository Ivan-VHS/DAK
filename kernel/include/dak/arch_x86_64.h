#ifndef DAK_ARCH_X86_64_H
#define DAK_ARCH_X86_64_H

#include <stdint.h>

static inline void dak_outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint8_t dak_inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void dak_io_wait(void) {
    dak_outb(0x80u, 0u);
}
static inline uint64_t dak_irq_save(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
}
static inline void dak_irq_restore(uint64_t flags) {
    if ((flags & (UINT64_C(1) << 9u)) != 0u)
        __asm__ volatile ("sti" : : : "memory");
    else
        __asm__ volatile ("cli" : : : "memory");
}
static inline void dak_cli(void) {
    __asm__ volatile ("cli" : : : "memory");
}
static inline void dak_sti(void) {
    __asm__ volatile ("sti" : : : "memory");
}
static inline void dak_hlt(void) {
    __asm__ volatile ("hlt");
}
static inline void dak_invlpg(uint64_t address) {
    __asm__ volatile ("invlpg (%0)" : : "r"((void *)(uintptr_t)address) : "memory");
}
static inline uint64_t dak_read_cr3(void) {
    uint64_t value;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(value));
    return value;
}
static inline void dak_write_cr3(uint64_t value) {
    __asm__ volatile ("mov %0, %%cr3" : : "r"(value) : "memory");
}

void dak_context_switch(uint64_t **old_stack, uint64_t *new_stack);
void dak_arch_init_interrupts(void);
void dak_arch_set_syscall_gate(void (*handler)(void));

#endif
