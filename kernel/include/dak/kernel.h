#ifndef DAK_KERNEL_H
#define DAK_KERNEL_H

#include <stddef.h>
#include <stdint.h>

#define DAK_PAGE_SIZE 4096u
#define DAK_MAX_PHYSICAL_ADDRESS UINT64_C(0x40000000)
#define DAK_MAX_SYSCALL_TRANSFER 65536u
#define DAK_MAX_PATH_LENGTH 255u

typedef struct {
    uint64_t free_pages;
    uint64_t total_pages;
    uint64_t used_pages;
} DAKMemoryStats;

typedef enum {
    DAK_VM_WRITE = 1u,
    DAK_VM_USER = 2u,
    DAK_VM_EXEC = 4u
} DAKVmFlags;

typedef enum {
    DAK_PROCESS_READY = 0,
    DAK_PROCESS_RUNNING,
    DAK_PROCESS_BLOCKED,
    DAK_PROCESS_ZOMBIE
} DAKProcessState;

typedef void (*DAKProcessEntry)(void *argument);

typedef struct DAKProcess DAKProcess;

typedef struct {
    uint64_t number;
    uint64_t argument0;
    uint64_t argument1;
    uint64_t argument2;
    uint64_t argument3;
    uint64_t argument4;
    uint64_t argument5;
} DAKSyscallArguments;

void dak_serial_init(void);
void dak_serial_write(const char *text);
void dak_serial_hex(uint64_t value);
void dak_serial_u64(uint64_t value);
void dak_kernel_main(uint32_t multiboot_magic, uint32_t multiboot_info);

int dak_memory_init(uint64_t multiboot_info);
void *dak_alloc_page(void);
void dak_free_page(void *address);
void *dak_alloc_pages(uint64_t count);
void dak_free_pages(void *address, uint64_t count);
int dak_vm_map_page(uint64_t virtual_address, uint64_t physical_address,
                       uint32_t flags);
int dak_vm_unmap_page(uint64_t virtual_address);
int dak_vm_create_address_space(uint64_t *root_physical);
void dak_vm_switch(uint64_t root_physical);
DAKMemoryStats dak_memory_stats(void);

void *dak_kmalloc(size_t size);
void dak_kfree(void *pointer);
void *dak_kcalloc(size_t count, size_t size);

void dak_vfs_init(void);
int64_t dak_vfs_open(const char *path, uint32_t mode);
int64_t dak_vfs_read(int64_t descriptor, void *buffer, uint64_t capacity);
int64_t dak_vfs_write(int64_t descriptor, const void *buffer, uint64_t length);
int64_t dak_vfs_close(int64_t descriptor);

int64_t dak_syscall_dispatch(uint64_t number,
                                uint64_t arg0, uint64_t arg1, uint64_t arg2,
                                uint64_t arg3, uint64_t arg4, uint64_t arg5);
int64_t dak_syscall_invoke(void *context, uint64_t number,
                              uint64_t arg0, uint64_t arg1, uint64_t arg2,
                              uint64_t arg3, uint64_t arg4, uint64_t arg5);

void dak_process_init(void);
DAKProcess *dak_process_create(const char *name,
                                     DAKProcessEntry entry, void *argument);
void dak_process_yield(void);
void dak_process_exit(int64_t exit_code);
void dak_scheduler_run(void);
uint64_t dak_process_current_id(void);

#endif
