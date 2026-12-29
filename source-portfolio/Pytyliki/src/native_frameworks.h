#ifndef PYTYLIKI_NATIVE_FRAMEWORKS_H
#define PYTYLIKI_NATIVE_FRAMEWORKS_H

#include "low_level_contract.h"

#include <stddef.h>
#include <stdint.h>
#include "portable_atomic.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PL_NF_ABI_VERSION UINT32_C(0x00010000)
#define PL_NF_MAX_CPUS 64u
#define PL_NF_MAX_LAYOUT_FIELDS 32u
#define PL_NF_MAX_TRAPS 128u
#define PL_NF_MAX_LEASES 128u
#define PL_NF_MAX_FEATURES 128u
#define PL_NF_MAX_RETRY_ATTEMPTS 64u
#define PL_NF_MAX_NAME 40u
#define PL_NF_MAX_EVIDENCE_REF 64u
#define PL_NF_PER_CPU_COUNTERS 8u
#define PL_NF_MAX_CPU_GENERAL_REGISTERS 32u
#define PL_NF_MAX_CPU_CONTROL_REGISTERS 16u

typedef enum {
    PL_NF_OK = 0,
    PL_NF_INVALID_ARGUMENT,
    PL_NF_OUT_OF_RANGE,
    PL_NF_OVERLAP,
    PL_NF_PERMISSION_DENIED,
    PL_NF_CAPABILITY_DENIED,
    PL_NF_UNSUPPORTED,
    PL_NF_BACKEND_ERROR,
    PL_NF_CAPACITY_EXCEEDED,
    PL_NF_NOT_FOUND,
    PL_NF_INVALID_STATE,
    PL_NF_STALE_GENERATION
} pl_nf_status;

typedef enum {
    PL_NF_FRAMEWORK_BIG_NATIVE_ONE = 1,
    PL_NF_FRAMEWORK_GROW_HYPER_SINGLE,
    PL_NF_FRAMEWORK_KLOP_SU_UNIQUE,
    PL_NF_FRAMEWORK_KLO_SOP_ANY,
    PL_NF_FRAMEWORK_F_SUPREME_SOME,
    PL_NF_FRAMEWORK_RETRY_SUPRA_ANOTHER,
    PL_NF_FRAMEWORK_RETURN_GOD_CERTAIN,
    PL_NF_FRAMEWORK_OBSESSION_BOG_SPECIFIC,
    PL_NF_FRAMEWORK_PLAGUE_LEVEL_INDIVIDUAL,
    PL_NF_FRAMEWORK_VER_JUDO_PARTICULAR,
    PL_NF_FRAMEWORK_DER_JUSTICE_SOLE,
    PL_NF_FRAMEWORK_DIR_SERUM_INDIVIDUALIZED,
    PL_NF_FRAMEWORK_TYP_SR_SINGULAR,
    PL_NF_FRAMEWORK_TU_CONN_ATYPICAL,
    PL_NF_FRAMEWORK_VA_CONNECTIVE_DISTINCT,
    PL_NF_FRAMEWORK_VQ_ASSAULT_STANDALONE,
    PL_NF_FRAMEWORK_BOMOND_BIG_EXCLUSIVE,
    PL_NF_FRAMEWORK_BAMOND_TROUBLE_INDEPENDENT,
    PL_NF_FRAMEWORK_FEL_FIRE_UNSPECIFIED,
    PL_NF_FRAMEWORK_SYSTEM_MAKER_ONE_OF_A_KIND
} pl_nf_framework_id;

typedef enum {
    PL_NF_MATURITY_REFERENCE_MODEL = 1,
    PL_NF_MATURITY_TARGET_BACKEND_REQUIRED = 2
} pl_nf_maturity;

typedef struct {
    pl_nf_framework_id id;
    const char *name;
    const char *domain;
    const char *responsibility;
    pl_nf_maturity maturity;
} pl_nf_framework_info;

size_t pl_nf_framework_count(void);
const pl_nf_framework_info *pl_nf_framework_at(size_t index);
const pl_nf_framework_info *pl_nf_framework_find(pl_nf_framework_id id);
const char *pl_nf_status_string(pl_nf_status status);

/* BOMOND BIG Exclusive — explicit capabilities, denied by default. */
#define PL_NF_CAP_CPU_REGISTER_READ       (UINT64_C(1) << 0)
#define PL_NF_CAP_CPU_REGISTER_WRITE      (UINT64_C(1) << 1)
#define PL_NF_CAP_CPU_INTRINSIC            (UINT64_C(1) << 2)
#define PL_NF_CAP_PRIVILEGED_INSTRUCTION  (UINT64_C(1) << 3)
#define PL_NF_CAP_CPU_FENCE                (UINT64_C(1) << 4)
#define PL_NF_CAP_DMA_SUBMIT               (UINT64_C(1) << 5)
#define PL_NF_CAP_IRQ_INSTALL              (UINT64_C(1) << 6)
#define PL_NF_CAP_EXCEPTION_DISPATCH       (UINT64_C(1) << 7)
#define PL_NF_CAP_MMIO_SIDE_EFFECT         (UINT64_C(1) << 8)
#define PL_NF_CAP_DEVICE_ENUMERATE         (UINT64_C(1) << 9)
#define PL_NF_CAP_IRQ_DISPATCH             (UINT64_C(1) << 10)
#define PL_NF_CAP_CONTEXT_SAVE             (UINT64_C(1) << 11)
#define PL_NF_CAP_CONTEXT_RESTORE          (UINT64_C(1) << 12)
#define PL_NF_CAP_INLINE_ASM               (UINT64_C(1) << 13)
#define PL_NF_CAP_KNOWN                    ((UINT64_C(1) << 14) - 1u)

typedef struct {
    uint64_t granted;
    uint64_t denied;
    uint64_t generation;
} pl_nf_capability_set;

pl_nf_status pl_nf_capability_validate(const pl_nf_capability_set *capabilities);
pl_nf_status pl_nf_capability_check(const pl_nf_capability_set *capabilities,
                                    uint64_t required);

/* GROW HYPER Single — fixed, inspectable CPU topology. */
typedef enum {
    PL_NF_CPU_ONLINE = 1,
    PL_NF_CPU_OFFLINE,
    PL_NF_CPU_DISABLED
} pl_nf_cpu_state;

typedef struct {
    uint32_t logical_id;
    uint32_t package_id;
    uint32_t core_id;
    uint32_t thread_id;
    uint32_t apic_id;
    pl_nf_cpu_state state;
} pl_nf_cpu;

typedef struct {
    uint32_t version;
    size_t count;
    pl_nf_cpu cpus[PL_NF_MAX_CPUS];
} pl_nf_topology;

void pl_nf_topology_init(pl_nf_topology *topology);
pl_nf_status pl_nf_topology_add(pl_nf_topology *topology,
                                const pl_nf_cpu *cpu);
pl_nf_status pl_nf_topology_validate(const pl_nf_topology *topology,
                                     uint32_t expected_logical_cpus);

/* KLOP SU Unique — addresses retain their address-space identity. */
typedef enum {
    PL_NF_ADDRESS_PHYSICAL = 1,
    PL_NF_ADDRESS_VIRTUAL,
    PL_NF_ADDRESS_MMIO,
    PL_NF_ADDRESS_PORT_IO
} pl_nf_address_space;

typedef struct {
    uint64_t value;
    uint64_t length;
    uint8_t address_bits;
    pl_nf_address_space space;
} pl_nf_address;

pl_nf_status pl_nf_address_validate(const pl_nf_address *address);
pl_nf_status pl_nf_address_offset(const pl_nf_address *base,
                                  uint64_t offset, uint64_t length,
                                  pl_nf_address *out_address);

/* KLO SOP Any — checked structure and field layout. */
typedef struct {
    uint32_t offset;
    uint32_t size;
    uint32_t alignment;
} pl_nf_layout_field;

typedef struct {
    uint32_t size;
    uint32_t alignment;
    uint8_t packed;
    size_t field_count;
    pl_nf_layout_field fields[PL_NF_MAX_LAYOUT_FIELDS];
} pl_nf_memory_layout;

pl_nf_status pl_nf_layout_validate(const pl_nf_memory_layout *layout);

/* F SUPREME Some — validates DMA descriptors; it does not allocate or submit DMA. */
typedef enum {
    PL_NF_DMA_TO_DEVICE = 1,
    PL_NF_DMA_FROM_DEVICE = 2,
    PL_NF_DMA_BIDIRECTIONAL = 3
} pl_nf_dma_direction;

typedef struct {
    pl_nf_address address;
    uint64_t length;
    uint64_t capacity;
    uint32_t alignment;
    uint32_t boundary;
    pl_nf_dma_direction direction;
} pl_nf_dma_buffer;

pl_nf_status pl_nf_dma_buffer_validate(const pl_nf_dma_buffer *buffer,
                                       const pl_ll_memory_map *memory_map);

/* RETRY SUPRA Another — deterministic retry schedule, never sleeps internally. */
typedef struct {
    uint32_t max_attempts;
    uint32_t multiplier;
    uint64_t initial_delay_ticks;
    uint64_t max_delay_ticks;
} pl_nf_retry_policy;

pl_nf_status pl_nf_retry_policy_validate(const pl_nf_retry_policy *policy);
pl_nf_status pl_nf_retry_delay(const pl_nf_retry_policy *policy,
                               uint32_t failed_attempt_index,
                               uint64_t *out_delay_ticks);

/* RETURN GOD Certain — stable request/result envelope. */
enum {
    PL_NF_RESULT_PARTIAL_ALLOWED = UINT32_C(1) << 0
};

typedef struct {
    uint32_t version;
    pl_nf_status status;
    uint32_t flags;
    uint64_t request_id;
    uint64_t requested;
    uint64_t completed;
} pl_nf_operation_result;

pl_nf_status pl_nf_result_validate(const pl_nf_operation_result *result);

/* OBSESSION BOG Specific — target register access through an explicit backend. */
typedef enum {
    PL_NF_REGISTER_CR0 = 1,
    PL_NF_REGISTER_CR2,
    PL_NF_REGISTER_CR3,
    PL_NF_REGISTER_CR4,
    PL_NF_REGISTER_RSP,
    PL_NF_REGISTER_RBP,
    PL_NF_REGISTER_RIP,
    PL_NF_REGISTER_RFLAGS
} pl_nf_cpu_register;

typedef enum {
    PL_NF_INSN_CLI = 1,
    PL_NF_INSN_STI,
    PL_NF_INSN_HLT,
    PL_NF_INSN_CPUID,
    PL_NF_INSN_RDTSC,
    PL_NF_INSN_INVLPG,
    PL_NF_INSN_MFENCE,
    PL_NF_INSN_SFENCE,
    PL_NF_INSN_LFENCE
} pl_nf_instruction;

typedef struct {
    uint32_t version;
    uint64_t general_registers[PL_NF_MAX_CPU_GENERAL_REGISTERS];
    uint64_t instruction_pointer;
    uint64_t stack_pointer;
    uint64_t base_pointer;
    uint64_t flags;
    uint64_t control_registers[PL_NF_MAX_CPU_CONTROL_REGISTERS];
} pl_nf_cpu_context;

typedef struct {
    void *context;
    int (*read_register)(void *context, pl_nf_cpu_register reg,
                         uint64_t *out_value);
    int (*write_register)(void *context, pl_nf_cpu_register reg,
                          uint64_t value);
    int (*execute_instruction)(void *context, pl_nf_instruction instruction,
                               uint64_t operand0, uint64_t operand1,
                               uint64_t *out_value);
    int (*capture_context)(void *context, pl_nf_cpu_context *out_context);
    int (*restore_context)(void *context, const pl_nf_cpu_context *cpu_context);
} pl_nf_cpu_backend;

pl_nf_status pl_nf_cpu_context_capture(const pl_nf_cpu_backend *backend,
                                       const pl_nf_capability_set *capabilities,
                                       pl_nf_cpu_context *out_context);
pl_nf_status pl_nf_cpu_context_restore(const pl_nf_cpu_backend *backend,
                                       const pl_nf_capability_set *capabilities,
                                       const pl_nf_cpu_context *cpu_context);

/* Inline-assembly descriptor: the compiler validates and emits it; this API
 * validates only bounded operand metadata and never executes template text. */
#define PL_NF_MAX_ASM_OPERANDS 16u
#define PL_NF_MAX_ASM_TEMPLATE 128u
#define PL_NF_MAX_ASM_CONSTRAINT 8u

typedef enum {
    PL_NF_ASM_INPUT = 1,
    PL_NF_ASM_OUTPUT,
    PL_NF_ASM_INOUT
} pl_nf_asm_operand_kind;

typedef struct {
    uint8_t index;
    uint8_t width_bytes;
    pl_nf_asm_operand_kind kind;
    char constraint[PL_NF_MAX_ASM_CONSTRAINT];
} pl_nf_asm_operand;

typedef struct {
    char architecture[16];
    char template_text[PL_NF_MAX_ASM_TEMPLATE];
    size_t operand_count;
    pl_nf_asm_operand operands[PL_NF_MAX_ASM_OPERANDS];
    uint64_t clobber_mask;
    uint8_t is_volatile;
    uint8_t memory_clobber;
} pl_nf_asm_contract;

pl_nf_status pl_nf_asm_contract_validate(const pl_nf_asm_contract *contract,
                                         uint8_t target_word_bits);
pl_nf_status pl_nf_asm_contract_authorize(
    const pl_nf_asm_contract *contract,
    const pl_nf_capability_set *capabilities,
    uint8_t target_word_bits);

pl_nf_status pl_nf_cpu_register_read(const pl_nf_cpu_backend *backend,
                                     const pl_nf_capability_set *capabilities,
                                     pl_nf_cpu_register reg,
                                     uint64_t *out_value);
pl_nf_status pl_nf_cpu_register_write(const pl_nf_cpu_backend *backend,
                                      const pl_nf_capability_set *capabilities,
                                      pl_nf_cpu_register reg, uint64_t value);
pl_nf_status pl_nf_instruction_execute(const pl_nf_cpu_backend *backend,
                                       const pl_nf_capability_set *capabilities,
                                       pl_nf_instruction instruction,
                                       uint64_t operand0, uint64_t operand1,
                                       uint64_t *out_value);

/* PLAGUE LEVEL Individual — typed MMIO register descriptors. */
enum {
    PL_NF_REGISTER_READ = UINT32_C(1) << 0,
    PL_NF_REGISTER_WRITE = UINT32_C(1) << 1,
    PL_NF_REGISTER_READ_SIDE_EFFECT = UINT32_C(1) << 2,
    PL_NF_REGISTER_WRITE_SIDE_EFFECT = UINT32_C(1) << 3
};

typedef struct {
    pl_nf_address address;
    uint8_t width_bytes;
    uint32_t flags;
    uint64_t readable_mask;
    uint64_t writable_mask;
} pl_nf_mmio_register;

pl_nf_status pl_nf_mmio_register_validate(const pl_nf_mmio_register *reg,
                                          const pl_ll_memory_map *memory_map);
pl_nf_status pl_nf_mmio_register_read(pl_ll_bus *bus,
                                      const pl_nf_mmio_register *reg,
                                      const pl_nf_capability_set *capabilities,
                                      uint64_t *out_value);
pl_nf_status pl_nf_mmio_register_write(pl_ll_bus *bus,
                                       const pl_nf_mmio_register *reg,
                                       const pl_nf_capability_set *capabilities,
                                       uint64_t value);

/* VER JUDO Particular — bounded IRQ and exception dispatch contracts. */
typedef enum {
    PL_NF_TRAP_IRQ = 1,
    PL_NF_TRAP_EXCEPTION = 2
} pl_nf_trap_kind;

typedef enum {
    PL_NF_TRAP_UNHANDLED = 0,
    PL_NF_TRAP_HANDLED = 1,
    PL_NF_TRAP_DEFERRED = 2
} pl_nf_trap_result;

enum {
    PL_NF_TRAP_BOUNDED = UINT32_C(1) << 0,
    PL_NF_TRAP_NO_BLOCK = UINT32_C(1) << 1,
    PL_NF_TRAP_NO_ALLOC = UINT32_C(1) << 2,
    PL_NF_TRAP_REQUIRED_FLAGS = PL_NF_TRAP_BOUNDED |
                                PL_NF_TRAP_NO_BLOCK |
                                PL_NF_TRAP_NO_ALLOC
};

typedef pl_nf_trap_result (*pl_nf_trap_handler)(uint32_t vector,
                                                 void *context);

typedef struct {
    uint32_t vector;
    pl_nf_trap_kind kind;
    uint32_t flags;
    pl_nf_trap_handler handler;
    void *context;
} pl_nf_trap_entry;

typedef struct {
    size_t count;
    pl_nf_trap_entry entries[PL_NF_MAX_TRAPS];
} pl_nf_trap_registry;

void pl_nf_trap_registry_init(pl_nf_trap_registry *registry);
pl_nf_status pl_nf_trap_register(pl_nf_trap_registry *registry,
                                 uint32_t vector, pl_nf_trap_kind kind,
                                 uint32_t flags, pl_nf_trap_handler handler,
                                 void *context);
pl_nf_status pl_nf_trap_dispatch(const pl_nf_trap_registry *registry,
                                 const pl_nf_capability_set *capabilities,
                                 uint32_t vector, pl_nf_trap_kind kind,
                                 pl_nf_trap_result *out_result);

/* DER JUSTICE Sole — explicit single-owner resource leases. */
typedef struct {
    uint64_t resource_id;
    uint64_t owner_id;
    uint32_t generation;
    uint8_t active;
} pl_nf_lease;

typedef struct {
    size_t count;
    pl_nf_lease leases[PL_NF_MAX_LEASES];
} pl_nf_lease_table;

void pl_nf_lease_table_init(pl_nf_lease_table *table);
pl_nf_status pl_nf_lease_claim(pl_nf_lease_table *table, uint64_t resource_id,
                               uint64_t owner_id, uint32_t *out_generation);
pl_nf_status pl_nf_lease_transfer(pl_nf_lease_table *table,
                                  uint64_t resource_id, uint64_t current_owner,
                                  uint32_t expected_generation,
                                  uint64_t next_owner,
                                  uint32_t *out_generation);
pl_nf_status pl_nf_lease_release(pl_nf_lease_table *table,
                                 uint64_t resource_id, uint64_t owner_id,
                                 uint32_t expected_generation);

/* DIR SERUM Individualized — C11 atomic operations with explicit ordering. */
typedef enum {
    PL_NF_ORDER_RELAXED = 0,
    PL_NF_ORDER_CONSUME,
    PL_NF_ORDER_ACQUIRE,
    PL_NF_ORDER_RELEASE,
    PL_NF_ORDER_ACQ_REL,
    PL_NF_ORDER_SEQ_CST
} pl_nf_memory_order;

typedef struct {
    pl_atomic_u64 value;
} pl_nf_atomic_u64;

void pl_nf_atomic_init(pl_nf_atomic_u64 *value, uint64_t initial);
pl_nf_status pl_nf_atomic_load(const pl_nf_atomic_u64 *value,
                               pl_nf_memory_order order, uint64_t *out_value);
pl_nf_status pl_nf_atomic_store(pl_nf_atomic_u64 *value, uint64_t desired,
                                pl_nf_memory_order order);
pl_nf_status pl_nf_atomic_fetch_add(pl_nf_atomic_u64 *value, uint64_t amount,
                                    pl_nf_memory_order order,
                                    uint64_t *out_previous);
pl_nf_status pl_nf_atomic_compare_exchange(pl_nf_atomic_u64 *value,
                                           uint64_t *expected,
                                           uint64_t desired,
                                           pl_nf_memory_order success_order,
                                           pl_nf_memory_order failure_order,
                                           int *out_exchanged);

/* TYP SR Singular — explicit ABI and stack contract. */
typedef enum {
    PL_NF_CALL_C = 1,
    PL_NF_CALL_SYSV_AMD64,
    PL_NF_CALL_WIN64,
    PL_NF_CALL_AAPCS64,
    PL_NF_CALL_DABI64
} pl_nf_calling_convention;

typedef struct {
    uint32_t version;
    uint8_t pointer_bits;
    uint8_t size_t_bits;
    pl_ll_byte_order byte_order;
    pl_nf_calling_convention calling_convention;
    uint16_t stack_alignment;
    uint16_t red_zone_bytes;
    uint32_t callee_saved_register_mask;
    uint8_t exceptions_enabled;
    uint8_t runtime_required;
    uint8_t variadic_supported;
    uint8_t reserved;
} pl_nf_abi;

pl_nf_status pl_nf_abi_validate(const pl_nf_abi *abi,
                                const pl_ll_target *target);

/* TU CONN Atypical — instruction dispatch is target/backend supplied, never inline magic. */

/* Linker section contracts are validated as metadata, not applied to a binary. */
#define PL_NF_MAX_SECTION_NAME 24u
enum {
    PL_NF_SECTION_READ = UINT32_C(1) << 0,
    PL_NF_SECTION_WRITE = UINT32_C(1) << 1,
    PL_NF_SECTION_EXECUTE = UINT32_C(1) << 2,
    PL_NF_SECTION_ALLOC = UINT32_C(1) << 3,
    PL_NF_SECTION_NOBITS = UINT32_C(1) << 4
};

typedef struct {
    char name[PL_NF_MAX_SECTION_NAME];
    pl_nf_address address;
    uint64_t size;
    uint32_t alignment;
    uint32_t flags;
} pl_nf_section;

pl_nf_status pl_nf_section_validate(const pl_nf_section *section);

/* VA CONNECTIVE Distinct — bus identity, not driver enumeration. */
typedef enum {
    PL_NF_DEVICE_PCI = 1,
    PL_NF_DEVICE_USB,
    PL_NF_DEVICE_ACPI,
    PL_NF_DEVICE_PLATFORM
} pl_nf_device_bus;

typedef struct {
    pl_nf_device_bus bus;
    uint16_t vendor_id;
    uint16_t device_id;
    uint32_t class_code;
    uint16_t domain;
    uint8_t bus_number;
    uint8_t device_number;
    uint8_t function_number;
    char hardware_id[PL_NF_MAX_NAME];
} pl_nf_device_identity;

pl_nf_status pl_nf_device_identity_validate(
    const pl_nf_device_identity *identity);

/* VQ ASSAULT Standalone — freestanding target constraints. */
enum {
    PL_NF_FREESTANDING_USES_LIBC = UINT32_C(1) << 0,
    PL_NF_FREESTANDING_USES_GC = UINT32_C(1) << 1,
    PL_NF_FREESTANDING_USES_EXCEPTIONS = UINT32_C(1) << 2,
    PL_NF_FREESTANDING_THREAD_RUNTIME = UINT32_C(1) << 3,
    PL_NF_FREESTANDING_HIDDEN_ALLOCATION = UINT32_C(1) << 4,
    PL_NF_FREESTANDING_DYNAMIC_STACK = UINT32_C(1) << 5,
    PL_NF_FREESTANDING_TLS = UINT32_C(1) << 6
};

typedef struct {
    uint32_t flags;
    uint64_t stack_bytes;
    uint64_t static_storage_bytes;
    char entrypoint[PL_NF_MAX_NAME];
} pl_nf_freestanding_profile;

pl_nf_status pl_nf_freestanding_validate(
    const pl_nf_freestanding_profile *profile, int strict);

/* BAMOND TROUBLE Independent — caller-indexed per-CPU storage. */
typedef struct {
    uint32_t logical_id;
    uint32_t state;
    uint64_t counters[PL_NF_PER_CPU_COUNTERS];
} pl_nf_per_cpu_entry;

typedef struct {
    size_t count;
    pl_nf_per_cpu_entry entries[PL_NF_MAX_CPUS];
} pl_nf_per_cpu_store;

pl_nf_status pl_nf_per_cpu_init(pl_nf_per_cpu_store *store,
                                const pl_nf_topology *topology);
pl_nf_status pl_nf_per_cpu_add(pl_nf_per_cpu_store *store,
                               uint32_t logical_id, size_t counter,
                               uint64_t amount, uint64_t *out_value);

/* FEL FIRE Unspecified — unknown is a first-class evidence state. */
typedef enum {
    PL_NF_SUPPORT_UNKNOWN = 0,
    PL_NF_SUPPORT_SUPPORTED,
    PL_NF_SUPPORT_UNSUPPORTED
} pl_nf_support_state;

typedef enum {
    PL_NF_EVIDENCE_NONE = 0,
    PL_NF_EVIDENCE_HOST_QUERY,
    PL_NF_EVIDENCE_BACKEND_PROBE,
    PL_NF_EVIDENCE_DEVICE_ID,
    PL_NF_EVIDENCE_DATASHEET,
    PL_NF_EVIDENCE_TEST
} pl_nf_evidence_kind;

typedef struct {
    char id[PL_NF_MAX_NAME];
    pl_nf_support_state state;
    pl_nf_evidence_kind evidence;
    char evidence_ref[PL_NF_MAX_EVIDENCE_REF];
} pl_nf_feature_observation;

pl_nf_status pl_nf_feature_observation_validate(
    const pl_nf_feature_observation *observation);

/* SYSTEM MAKER One-of-a-kind — validate a whole system without mutating it. */
enum {
    PL_NF_SYSTEM_FAIL_TARGET = UINT32_C(1) << 0,
    PL_NF_SYSTEM_FAIL_MEMORY_MAP = UINT32_C(1) << 1,
    PL_NF_SYSTEM_FAIL_TOPOLOGY = UINT32_C(1) << 2,
    PL_NF_SYSTEM_FAIL_ABI = UINT32_C(1) << 3,
    PL_NF_SYSTEM_FAIL_CAPABILITIES = UINT32_C(1) << 4,
    PL_NF_SYSTEM_FAIL_FREESTANDING = UINT32_C(1) << 5,
    PL_NF_SYSTEM_FAIL_FEATURES = UINT32_C(1) << 6
};

typedef struct {
    uint32_t version;
    const pl_ll_target *target;
    const pl_ll_memory_map *memory_map;
    const pl_nf_topology *topology;
    const pl_nf_abi *abi;
    const pl_nf_capability_set *capabilities;
    const pl_nf_freestanding_profile *freestanding;
    const pl_nf_feature_observation *features;
    size_t feature_count;
} pl_nf_system_profile;

pl_nf_status pl_nf_system_profile_validate(const pl_nf_system_profile *profile,
                                            uint32_t *out_failure_mask);

#ifdef __cplusplus
}
#endif

#endif
