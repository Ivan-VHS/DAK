#ifndef DAK_ARCH_COMMON_CPU_MODEL_H
#define DAK_ARCH_COMMON_CPU_MODEL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CPU_VENDOR_TEXT_CAPACITY 32U
#define DAK_CPU_MODEL_TEXT_CAPACITY 64U
#define DAK_CPU_TOPOLOGY_UNKNOWN_ID UINT64_MAX

/* Stable architecture identifiers. Append new values; never renumber existing entries. */
typedef enum {
    DAK_CPU_ARCH_UNKNOWN = 0,
    DAK_CPU_ARCH_I386 = 1,
    DAK_CPU_ARCH_X86_64 = 2,
    DAK_CPU_ARCH_ARM32 = 3,
    DAK_CPU_ARCH_AARCH64 = 4,
    DAK_CPU_ARCH_RISCV32 = 5,
    DAK_CPU_ARCH_RISCV64 = 6,
    DAK_CPU_ARCH_LOONGARCH32 = 7,
    DAK_CPU_ARCH_LOONGARCH64 = 8,
    DAK_CPU_ARCH_POWERPC32 = 9,
    DAK_CPU_ARCH_POWERPC64 = 10,
    DAK_CPU_ARCH_S390X = 11,
    DAK_CPU_ARCH_MIPS32 = 12,
    DAK_CPU_ARCH_MIPS64 = 13,
    DAK_CPU_ARCH_SPARC32 = 14,
    DAK_CPU_ARCH_SPARC64 = 15,
    DAK_CPU_ARCH_ALPHA = 16,
    DAK_CPU_ARCH_E2K = 17,
    DAK_CPU_ARCH_HPPA64 = 18,
    DAK_CPU_ARCH_MICROBLAZE = 19,
    DAK_CPU_ARCH_OPENRISC = 20,
    DAK_CPU_ARCH_XTENSA = 21,
    DAK_CPU_ARCH_AVR = 22,
    DAK_CPU_ARCH_HEXAGON = 23
} dak_cpu_architecture;

typedef enum {
    DAK_CPU_BYTE_ORDER_UNKNOWN = 0,
    DAK_CPU_BYTE_ORDER_LITTLE = 1,
    DAK_CPU_BYTE_ORDER_BIG = 2
} dak_cpu_byte_order;

/*
 * Feature storage is caller-owned. Capacity is word_count * 64 bits; the
 * kernel interface imposes no fixed feature-count ceiling. Feature IDs are
 * stable catalogue indices shared by architecture backends.
 */
typedef struct {
    uint64_t *words;
    size_t word_count;
} dak_cpu_feature_bitmap;

/* Hardware IDs may be sparse and must not be used as array offsets. */
typedef struct {
    uint64_t logical_id;
    uint64_t package_id;
    uint64_t die_id;
    uint64_t cluster_id;
    uint64_t core_id;
    uint64_t thread_id;
} dak_cpu_topology;

typedef struct {
    dak_cpu_architecture architecture;
    dak_cpu_byte_order byte_order;
    uint16_t register_bits;
    uint16_t physical_address_bits;
    uint16_t virtual_address_bits;
    uint16_t reserved;

    uint64_t processor_id;
    uint64_t vendor_id;
    uint64_t family_id;
    uint64_t model_id;
    uint64_t stepping;

    dak_cpu_topology topology;

    uint64_t base_frequency_hz;
    uint64_t maximum_frequency_hz;
    uint64_t cache_line_bytes;
    uint64_t numa_node_id;

    char vendor[DAK_CPU_VENDOR_TEXT_CAPACITY];
    char model[DAK_CPU_MODEL_TEXT_CAPACITY];

    dak_cpu_feature_bitmap features;
} dak_cpu_descriptor;

/* Returns zero on invalid arguments or if the result cannot fit in size_t. */
int dak_cpu_feature_bitmap_required_words(uint64_t feature_count, size_t *out_word_count);

/* Bind caller-owned storage and clear it. A zero-sized bitmap uses NULL. */
int dak_cpu_feature_bitmap_bind(dak_cpu_feature_bitmap *bitmap, uint64_t *storage, size_t word_count);

/* Returns 1 on success and 0 for invalid input or an out-of-range feature ID. */
int dak_cpu_feature_bitmap_set(dak_cpu_feature_bitmap *bitmap, uint64_t feature_id);
int dak_cpu_feature_bitmap_clear(dak_cpu_feature_bitmap *bitmap, uint64_t feature_id);

/* Returns 1 if set, 0 if clear, and -1 for invalid input or an out-of-range ID. */
int dak_cpu_feature_bitmap_test(const dak_cpu_feature_bitmap *bitmap, uint64_t feature_id);
int dak_cpu_feature_bitmap_clear_all(dak_cpu_feature_bitmap *bitmap);

/* Structural validation only; architecture backends validate their own fields. */
int dak_cpu_descriptor_validate(const dak_cpu_descriptor *descriptor);

#ifdef __cplusplus
}
#endif

#endif
