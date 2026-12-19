#ifndef DAK_X86_64_GDT_H
#define DAK_X86_64_GDT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Installs one bootstrap CPU's owned GDT and TSS with dedicated IST stacks. */
int dakos_x86_gdt_init(void);

/* Update the kernel stack selected by the TSS for the next Ring 3 entry. */
int dakos_x86_gdt_set_rsp0(uintptr_t stack_top);

#ifdef __cplusplus
}
#endif

#endif
