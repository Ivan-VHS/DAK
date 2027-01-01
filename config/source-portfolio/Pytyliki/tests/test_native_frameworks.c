#include "native_frameworks.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned char ram[1024];
    unsigned char mmio[256];
    unsigned fences;
    pl_nf_cpu_register last_register;
    pl_nf_instruction last_instruction;
    uint64_t register_value;
    uint64_t instruction_value;
    uint32_t last_vector;
    pl_nf_cpu_context context;
} fake_target;

static int fake_read(void *context, uint64_t address, uint8_t width,
                     uint64_t *out_value) {
    fake_target *fake = (fake_target *)context;
    const unsigned char *bytes = NULL;
    size_t offset = 0u;
    uint64_t value = 0u;
    unsigned index;
    if (address >= UINT64_C(0x1000) &&
        address - UINT64_C(0x1000) <= sizeof(fake->ram) - width) {
        bytes = fake->ram;
        offset = (size_t)(address - UINT64_C(0x1000));
    } else if (address >= UINT64_C(0x4000) &&
               address - UINT64_C(0x4000) <= sizeof(fake->mmio) - width) {
        bytes = fake->mmio;
        offset = (size_t)(address - UINT64_C(0x4000));
    } else {
        return -1;
    }
    for (index = 0u; index < width; ++index)
        value |= (uint64_t)bytes[offset + index] << (index * 8u);
    *out_value = value;
    return 0;
}

static int fake_write(void *context, uint64_t address, uint8_t width,
                      uint64_t value) {
    fake_target *fake = (fake_target *)context;
    unsigned char *bytes = NULL;
    size_t offset = 0u;
    unsigned index;
    if (address >= UINT64_C(0x1000) &&
        address - UINT64_C(0x1000) <= sizeof(fake->ram) - width) {
        bytes = fake->ram;
        offset = (size_t)(address - UINT64_C(0x1000));
    } else if (address >= UINT64_C(0x4000) &&
               address - UINT64_C(0x4000) <= sizeof(fake->mmio) - width) {
        bytes = fake->mmio;
        offset = (size_t)(address - UINT64_C(0x4000));
    } else {
        return -1;
    }
    for (index = 0u; index < width; ++index)
        bytes[offset + index] = (unsigned char)(value >> (index * 8u));
    return 0;
}

static int fake_fence(void *context) {
    fake_target *fake = (fake_target *)context;
    ++fake->fences;
    return 0;
}

static int fake_register_read(void *context, pl_nf_cpu_register reg,
                              uint64_t *out_value) {
    fake_target *fake = (fake_target *)context;
    fake->last_register = reg;
    *out_value = fake->register_value;
    return 0;
}

static int fake_register_write(void *context, pl_nf_cpu_register reg,
                               uint64_t value) {
    fake_target *fake = (fake_target *)context;
    fake->last_register = reg;
    fake->register_value = value;
    return 0;
}

static int fake_instruction(void *context, pl_nf_instruction instruction,
                            uint64_t operand0, uint64_t operand1,
                            uint64_t *out_value) {
    fake_target *fake = (fake_target *)context;
    fake->last_instruction = instruction;
    fake->instruction_value = operand0 ^ operand1;
    *out_value = fake->instruction_value;
    return 0;
}

static int fake_capture_context(void *context, pl_nf_cpu_context *out_context) {
    fake_target *fake = (fake_target *)context;
    *out_context = fake->context;
    return 0;
}

static int fake_restore_context(void *context,
                               const pl_nf_cpu_context *cpu_context) {
    fake_target *fake = (fake_target *)context;
    fake->context = *cpu_context;
    return 0;
}

static pl_nf_trap_result fake_trap(uint32_t vector, void *context) {
    fake_target *fake = (fake_target *)context;
    fake->last_vector = vector;
    return PL_NF_TRAP_HANDLED;
}

static void copy_text(char *destination, size_t capacity, const char *source) {
    size_t length = strlen(source);
    assert(length < capacity);
    memcpy(destination, source, length + 1u);
}

static void make_target(pl_ll_target *target) {
    memset(target, 0, sizeof(*target));
    target->abi_version = PL_LL_ABI_VERSION;
    copy_text(target->id, sizeof(target->id), "native-framework-test");
    target->address_bits = 32u;
    target->word_bits = 64u;
    target->byte_order = PL_LL_LITTLE_ENDIAN;
    target->bus_width_bits = 64u;
    target->cache_line_bytes = 64u;
    target->cpu_count = 2u;
    target->clock_min_hz = UINT64_C(100000000);
    target->clock_max_hz = UINT64_C(5000000000);
    target->supported_power_states =
        PL_LL_POWER_MASK(PL_LL_POWER_IDLE) |
        PL_LL_POWER_MASK(PL_LL_POWER_PERFORMANCE) |
        PL_LL_POWER_MASK(PL_LL_POWER_THROTTLED);
}

static void make_topology(pl_nf_topology *topology) {
    pl_nf_cpu cpu;
    pl_nf_topology_init(topology);
    memset(&cpu, 0, sizeof(cpu));
    cpu.logical_id = 0u;
    cpu.package_id = 0u;
    cpu.core_id = 0u;
    cpu.thread_id = 0u;
    cpu.apic_id = 4u;
    cpu.state = PL_NF_CPU_ONLINE;
    assert(pl_nf_topology_add(topology, &cpu) == PL_NF_OK);
    cpu.logical_id = 1u;
    cpu.core_id = 1u;
    cpu.apic_id = 5u;
    assert(pl_nf_topology_add(topology, &cpu) == PL_NF_OK);
    assert(pl_nf_topology_validate(topology, 2u) == PL_NF_OK);
}

static void make_memory_map(pl_ll_memory_map *map) {
    pl_ll_memory_region region;
    assert(pl_ll_memory_map_init(map, 32u) == PL_LL_OK);
    memset(&region, 0, sizeof(region));
    copy_text(region.name, sizeof(region.name), "DMA-RAM");
    region.base = UINT64_C(0x1000);
    region.size = 1024u;
    region.flags = PL_LL_REGION_READ | PL_LL_REGION_WRITE |
                   PL_LL_REGION_DMA | PL_LL_REGION_CACHEABLE;
    region.access_alignment = 64u;
    assert(pl_ll_memory_map_add(map, &region) == PL_LL_OK);

    memset(&region, 0, sizeof(region));
    copy_text(region.name, sizeof(region.name), "UART-MMIO");
    region.base = UINT64_C(0x4000);
    region.size = 256u;
    region.flags = PL_LL_REGION_READ | PL_LL_REGION_WRITE |
                   PL_LL_REGION_DEVICE;
    region.access_alignment = 4u;
    assert(pl_ll_memory_map_add(map, &region) == PL_LL_OK);

    memset(&region, 0, sizeof(region));
    copy_text(region.name, sizeof(region.name), "BOOT-ROM");
    region.base = UINT64_C(0x8000);
    region.size = 256u;
    region.flags = PL_LL_REGION_READ | PL_LL_REGION_EXECUTE;
    region.access_alignment = 1u;
    assert(pl_ll_memory_map_add(map, &region) == PL_LL_OK);
}

static pl_nf_abi make_abi(void) {
    pl_nf_abi abi;
    memset(&abi, 0, sizeof(abi));
    abi.version = PL_NF_ABI_VERSION;
    abi.pointer_bits = 64u;
    abi.size_t_bits = 64u;
    abi.byte_order = PL_LL_LITTLE_ENDIAN;
    abi.calling_convention = PL_NF_CALL_C;
    abi.stack_alignment = 16u;
    return abi;
}

static void test_catalog_and_capabilities(void) {
    static const char *const expected_names[] = {
        "BIG NATIVE One",
        "GROW HYPER Single",
        "KLOP SU Unique",
        "KLO SOP Any",
        "F SUPREME Some",
        "RETRY SUPRA Another",
        "RETURN GOD Certain",
        "OBSESSION BOG Specific",
        "PLAGUE LEVEL Individual",
        "VER JUDO Particular",
        "DER JUSTICE Sole",
        "DIR SERUM Individualized",
        "TYP SR Singular",
        "TU CONN Atypical",
        "VA CONNECTIVE Distinct",
        "VQ ASSAULT Standalone",
        "BOMOND BIG Exclusive",
        "BAMOND TROUBLE Independent",
        "FEL FIRE Unspecified",
        "SYSTEM MAKER One-of-a-kind"
    };
    const pl_nf_framework_info *info;
    pl_nf_capability_set caps = {
        PL_NF_CAP_CPU_REGISTER_READ | PL_NF_CAP_CPU_INTRINSIC,
        0u, 1u
    };
    size_t index;
    assert(pl_nf_framework_count() ==
           sizeof(expected_names) / sizeof(expected_names[0]));
    for (index = 0u; index < pl_nf_framework_count(); ++index) {
        info = pl_nf_framework_at(index);
        assert(info != NULL && strcmp(info->name, expected_names[index]) == 0);
        assert(pl_nf_framework_find(info->id) == info);
    }
    info = pl_nf_framework_find(PL_NF_FRAMEWORK_BIG_NATIVE_ONE);
    assert(info != NULL && strcmp(info->name, "BIG NATIVE One") == 0);
    assert(pl_nf_framework_at(20u) == NULL);
    assert(pl_nf_capability_validate(&caps) == PL_NF_OK);
    assert(pl_nf_capability_check(&caps, PL_NF_CAP_CPU_REGISTER_READ) == PL_NF_OK);
    assert(pl_nf_capability_check(&caps, PL_NF_CAP_CPU_REGISTER_WRITE) ==
           PL_NF_CAPABILITY_DENIED);
    caps.granted |= PL_NF_CAP_CPU_REGISTER_WRITE;
    caps.denied |= PL_NF_CAP_CPU_REGISTER_WRITE;
    assert(pl_nf_capability_validate(&caps) == PL_NF_INVALID_ARGUMENT);
    assert(strcmp(pl_nf_status_string(PL_NF_STALE_GENERATION),
                  "stale-generation") == 0);
}

static void test_topology_and_addresses(void) {
    pl_nf_topology topology;
    pl_nf_cpu duplicate;
    pl_nf_address base = {
        UINT64_C(0x1000), UINT64_C(0x100), 32u, PL_NF_ADDRESS_PHYSICAL
    };
    pl_nf_address slice;
    make_topology(&topology);
    duplicate = topology.cpus[0];
    assert(pl_nf_topology_add(&topology, &duplicate) == PL_NF_OVERLAP);
    assert(pl_nf_address_validate(&base) == PL_NF_OK);
    assert(pl_nf_address_offset(&base, 32u, 16u, &slice) == PL_NF_OK);
    assert(slice.value == UINT64_C(0x1020) && slice.length == 16u);
    assert(pl_nf_address_offset(&base, 250u, 16u, &slice) ==
           PL_NF_OUT_OF_RANGE);
    base.space = PL_NF_ADDRESS_PORT_IO;
    base.value = UINT64_C(0xFFF0);
    base.length = 32u;
    assert(pl_nf_address_validate(&base) == PL_NF_OUT_OF_RANGE);
}

static void test_layout_dma_and_retry(void) {
    pl_nf_memory_layout layout;
    pl_ll_memory_map map;
    pl_nf_dma_buffer dma;
    pl_nf_retry_policy retry = {5u, 2u, 3u, 20u};
    uint64_t delay = 0u;

    memset(&layout, 0, sizeof(layout));
    layout.size = 16u;
    layout.alignment = 8u;
    layout.field_count = 2u;
    layout.fields[0].offset = 0u;
    layout.fields[0].size = 4u;
    layout.fields[0].alignment = 4u;
    layout.fields[1].offset = 8u;
    layout.fields[1].size = 8u;
    layout.fields[1].alignment = 8u;
    assert(pl_nf_layout_validate(&layout) == PL_NF_OK);
    layout.fields[1].offset = 2u;
    assert(pl_nf_layout_validate(&layout) == PL_NF_OVERLAP);

    make_memory_map(&map);
    memset(&dma, 0, sizeof(dma));
    dma.address.value = UINT64_C(0x1000);
    dma.address.length = 128u;
    dma.address.address_bits = 32u;
    dma.address.space = PL_NF_ADDRESS_PHYSICAL;
    dma.length = 128u;
    dma.capacity = 128u;
    dma.alignment = 64u;
    dma.boundary = 256u;
    dma.direction = PL_NF_DMA_TO_DEVICE;
    assert(pl_nf_dma_buffer_validate(&dma, &map) == PL_NF_OK);
    {
        /* An unmapped address is denied; it is not a region-overlap case. */
        pl_ll_memory_map unmapped_map = map;
        unmapped_map.regions[0].base = UINT64_C(0x4000);
        assert(pl_nf_dma_buffer_validate(&dma, &unmapped_map) ==
               PL_NF_PERMISSION_DENIED);
    }
    dma.address.value = UINT64_C(0x10C0);
    dma.length = 128u;
    dma.capacity = 128u;
    assert(pl_nf_dma_buffer_validate(&dma, &map) == PL_NF_OUT_OF_RANGE);

    assert(pl_nf_retry_policy_validate(&retry) == PL_NF_OK);
    retry.max_attempts = PL_NF_MAX_RETRY_ATTEMPTS + 1u;
    assert(pl_nf_retry_policy_validate(&retry) == PL_NF_INVALID_ARGUMENT);
    retry.max_attempts = 5u;
    assert(pl_nf_retry_delay(&retry, 0u, &delay) == PL_NF_OK && delay == 3u);
    assert(pl_nf_retry_delay(&retry, 3u, &delay) == PL_NF_OK && delay == 20u);
    assert(pl_nf_retry_delay(&retry, 5u, &delay) == PL_NF_OUT_OF_RANGE);
}

static void test_result_and_cpu_backend(void) {
    pl_nf_operation_result result;
    fake_target fake;
    pl_nf_cpu_backend backend;
    pl_nf_capability_set caps;
    uint64_t value = 0u;

    memset(&result, 0, sizeof(result));
    result.version = PL_NF_ABI_VERSION;
    result.status = PL_NF_OK;
    result.requested = 8u;
    result.completed = 8u;
    assert(pl_nf_result_validate(&result) == PL_NF_OK);
    result.completed = 7u;
    assert(pl_nf_result_validate(&result) == PL_NF_INVALID_STATE);
    result.status = PL_NF_BACKEND_ERROR;
    result.flags = PL_NF_RESULT_PARTIAL_ALLOWED;
    assert(pl_nf_result_validate(&result) == PL_NF_OK);

    memset(&fake, 0, sizeof(fake));
    memset(&backend, 0, sizeof(backend));
    backend.context = &fake;
    backend.read_register = fake_register_read;
    backend.write_register = fake_register_write;
    backend.execute_instruction = fake_instruction;
    backend.capture_context = fake_capture_context;
    backend.restore_context = fake_restore_context;
    memset(&caps, 0, sizeof(caps));
    caps.granted = PL_NF_CAP_CPU_REGISTER_READ | PL_NF_CAP_CPU_REGISTER_WRITE |
                   PL_NF_CAP_CPU_INTRINSIC | PL_NF_CAP_CPU_FENCE |
                   PL_NF_CAP_CONTEXT_SAVE | PL_NF_CAP_CONTEXT_RESTORE;
    assert(pl_nf_cpu_register_read(&backend, &caps, PL_NF_REGISTER_CR3,
                                   &value) == PL_NF_OK);
    assert(fake.last_register == PL_NF_REGISTER_CR3);
    assert(pl_nf_cpu_register_write(&backend, &caps, PL_NF_REGISTER_CR0,
                                    UINT64_C(0x80000001)) == PL_NF_OK);
    assert(fake.register_value == UINT64_C(0x80000001));
    assert(pl_nf_instruction_execute(&backend, &caps, PL_NF_INSN_CPUID,
                                     3u, 5u, &value) == PL_NF_OK);
    assert(value == 6u);
    assert(pl_nf_instruction_execute(&backend, &caps, PL_NF_INSN_HLT,
                                     0u, 0u, &value) ==
           PL_NF_CAPABILITY_DENIED);
    {
        pl_nf_cpu_context captured;
        memset(&fake.context, 0, sizeof(fake.context));
        fake.context.version = PL_NF_ABI_VERSION;
        fake.context.general_registers[0] = 0x1234u;
        fake.context.control_registers[3] = 0xCAFEu;
        fake.context.instruction_pointer = 0x1000u;
        assert(pl_nf_cpu_context_capture(&backend, &caps, &captured) == PL_NF_OK);
        assert(captured.general_registers[0] == 0x1234u);
        assert(captured.control_registers[3] == 0xCAFEu);
        assert(captured.instruction_pointer == 0x1000u);
        captured.stack_pointer = 0x8000u;
        assert(pl_nf_cpu_context_restore(&backend, &caps, &captured) == PL_NF_OK);
        assert(fake.context.stack_pointer == 0x8000u);
    }
}

static void test_mmio_traps_and_leases(void) {
    pl_ll_target target;
    pl_ll_memory_map map;
    pl_ll_bus_backend bus_backend;
    pl_ll_bus bus;
    pl_nf_mmio_register reg;
    pl_nf_capability_set caps;
    pl_nf_trap_registry traps;
    pl_nf_trap_result trap_result = PL_NF_TRAP_UNHANDLED;
    pl_nf_lease_table leases;
    fake_target fake;
    uint64_t value = 0u;
    uint32_t generation = 0u;
    uint32_t next_generation = 0u;

    make_target(&target);
    make_memory_map(&map);
    memset(&fake, 0, sizeof(fake));
    memset(&bus_backend, 0, sizeof(bus_backend));
    bus_backend.context = &fake;
    bus_backend.read = fake_read;
    bus_backend.write = fake_write;
    bus_backend.fence = fake_fence;
    assert(pl_ll_bus_init(&bus, &target, &map,
        PL_LL_CAP_MMIO_READ | PL_LL_CAP_MMIO_WRITE,
        &bus_backend, NULL, NULL) == PL_LL_OK);

    memset(&reg, 0, sizeof(reg));
    reg.address.value = UINT64_C(0x4000);
    reg.address.length = 4u;
    reg.address.address_bits = 32u;
    reg.address.space = PL_NF_ADDRESS_MMIO;
    reg.width_bytes = 4u;
    reg.flags = PL_NF_REGISTER_READ | PL_NF_REGISTER_WRITE;
    reg.readable_mask = UINT32_MAX;
    reg.writable_mask = UINT32_C(0x0000FFFF);
    assert(pl_nf_mmio_register_validate(&reg, &map) == PL_NF_OK);

    memset(&caps, 0, sizeof(caps));
    assert(pl_nf_mmio_register_write(&bus, &reg, &caps, 0x1234u) == PL_NF_OK);
    assert(pl_nf_mmio_register_read(&bus, &reg, &caps, &value) == PL_NF_OK);
    assert(value == 0x1234u);
    assert(pl_nf_mmio_register_write(&bus, &reg, &caps, 0x10000u) ==
           PL_NF_INVALID_ARGUMENT);
    reg.flags |= PL_NF_REGISTER_READ_SIDE_EFFECT;
    assert(pl_nf_mmio_register_read(&bus, &reg, &caps, &value) ==
           PL_NF_CAPABILITY_DENIED);
    caps.granted = PL_NF_CAP_MMIO_SIDE_EFFECT;
    assert(pl_nf_mmio_register_read(&bus, &reg, &caps, &value) == PL_NF_OK);
    assert(fake.fences >= 4u);

    memset(&caps, 0, sizeof(caps));
    caps.granted = PL_NF_CAP_IRQ_DISPATCH | PL_NF_CAP_EXCEPTION_DISPATCH;
    pl_nf_trap_registry_init(&traps);
    assert(pl_nf_trap_register(&traps, 32u, PL_NF_TRAP_IRQ,
        PL_NF_TRAP_REQUIRED_FLAGS, fake_trap, &fake) == PL_NF_OK);
    assert(pl_nf_trap_register(&traps, 32u, PL_NF_TRAP_IRQ,
        PL_NF_TRAP_REQUIRED_FLAGS, fake_trap, &fake) == PL_NF_OVERLAP);
    assert(pl_nf_trap_register(&traps, 14u, PL_NF_TRAP_EXCEPTION,
        PL_NF_TRAP_REQUIRED_FLAGS, fake_trap, &fake) == PL_NF_OK);
    assert(pl_nf_trap_dispatch(&traps, &caps, 32u, PL_NF_TRAP_IRQ,
                               &trap_result) == PL_NF_OK);
    assert(trap_result == PL_NF_TRAP_HANDLED && fake.last_vector == 32u);
    traps.entries[0].flags = 0u;
    assert(pl_nf_trap_dispatch(&traps, &caps, 32u, PL_NF_TRAP_IRQ,
                               &trap_result) == PL_NF_INVALID_STATE);
    traps.entries[0].flags = PL_NF_TRAP_REQUIRED_FLAGS;
    assert(pl_nf_trap_dispatch(&traps, &caps, 14u, PL_NF_TRAP_EXCEPTION,
                               &trap_result) == PL_NF_OK);

    pl_nf_lease_table_init(&leases);
    assert(pl_nf_lease_claim(&leases, 100u, 7u, &generation) == PL_NF_OK);
    assert(pl_nf_lease_claim(&leases, 100u, 8u, &next_generation) ==
           PL_NF_OVERLAP);
    assert(pl_nf_lease_transfer(&leases, 100u, 7u, generation, 8u,
                                &next_generation) == PL_NF_OK);
    assert(pl_nf_lease_release(&leases, 100u, 8u, generation) ==
           PL_NF_STALE_GENERATION);
    assert(pl_nf_lease_release(&leases, 100u, 8u, next_generation) == PL_NF_OK);
}

static void test_atomics_abi_sections_and_devices(void) {
    pl_nf_atomic_u64 atomic_value;
    uint64_t value = 0u;
    uint64_t expected = 8u;
    uint64_t previous = 0u;
    int exchanged = 0;
    pl_ll_target target;
    pl_nf_abi abi;
    pl_nf_section section;
    pl_nf_device_identity device;
    pl_nf_freestanding_profile freestanding;
    pl_nf_asm_contract asm_contract;
    pl_nf_capability_set asm_capabilities;

    pl_nf_atomic_init(&atomic_value, 5u);
    assert(pl_nf_atomic_load(&atomic_value, PL_NF_ORDER_ACQUIRE, &value) ==
           PL_NF_OK && value == 5u);
    assert(pl_nf_atomic_fetch_add(&atomic_value, 3u, PL_NF_ORDER_ACQ_REL,
                                  &previous) == PL_NF_OK && previous == 5u);
    assert(pl_nf_atomic_compare_exchange(&atomic_value, &expected, 12u,
        PL_NF_ORDER_SEQ_CST, PL_NF_ORDER_ACQUIRE, &exchanged) == PL_NF_OK);
    assert(exchanged != 0);
    assert(pl_nf_atomic_load(&atomic_value, PL_NF_ORDER_RELAXED, &value) ==
           PL_NF_OK && value == 12u);
    assert(pl_nf_atomic_store(&atomic_value, 1u, PL_NF_ORDER_ACQUIRE) ==
           PL_NF_INVALID_ARGUMENT);

    make_target(&target);
    abi = make_abi();
    assert(pl_nf_abi_validate(&abi, &target) == PL_NF_OK);
    abi.stack_alignment = 3u;
    assert(pl_nf_abi_validate(&abi, &target) == PL_NF_INVALID_ARGUMENT);

    memset(&asm_contract, 0, sizeof(asm_contract));
    copy_text(asm_contract.architecture, sizeof(asm_contract.architecture), "x86_64");
    copy_text(asm_contract.template_text, sizeof(asm_contract.template_text), "cpuid");
    asm_contract.operand_count = 2u;
    asm_contract.operands[0].index = 0u;
    asm_contract.operands[0].width_bytes = 8u;
    asm_contract.operands[0].kind = PL_NF_ASM_OUTPUT;
    copy_text(asm_contract.operands[0].constraint,
              sizeof(asm_contract.operands[0].constraint), "=a");
    asm_contract.operands[1].index = 1u;
    asm_contract.operands[1].width_bytes = 8u;
    asm_contract.operands[1].kind = PL_NF_ASM_INPUT;
    copy_text(asm_contract.operands[1].constraint,
              sizeof(asm_contract.operands[1].constraint), "c");
    asm_contract.is_volatile = 1u;
    asm_contract.memory_clobber = 1u;
    assert(pl_nf_asm_contract_validate(&asm_contract, 64u) == PL_NF_OK);
    memset(&asm_capabilities, 0, sizeof(asm_capabilities));
    assert(pl_nf_asm_contract_authorize(&asm_contract, &asm_capabilities, 64u) ==
           PL_NF_CAPABILITY_DENIED);
    asm_capabilities.granted = PL_NF_CAP_INLINE_ASM;
    assert(pl_nf_asm_contract_authorize(&asm_contract, &asm_capabilities, 64u) ==
           PL_NF_OK);
    asm_contract.operands[1].kind = PL_NF_ASM_INOUT;
    assert(pl_nf_asm_contract_validate(&asm_contract, 64u) ==
           PL_NF_INVALID_ARGUMENT);

    memset(&section, 0, sizeof(section));
    copy_text(section.name, sizeof(section.name), ".boot");
    section.address.value = UINT64_C(0x8000);
    section.address.length = 256u;
    section.address.address_bits = 32u;
    section.address.space = PL_NF_ADDRESS_PHYSICAL;
    section.size = 128u;
    section.alignment = 16u;
    section.flags = PL_NF_SECTION_READ | PL_NF_SECTION_EXECUTE |
                    PL_NF_SECTION_ALLOC;
    assert(pl_nf_section_validate(&section) == PL_NF_OK);
    section.flags |= PL_NF_SECTION_WRITE;
    assert(pl_nf_section_validate(&section) == PL_NF_INVALID_ARGUMENT);

    memset(&device, 0, sizeof(device));
    device.bus = PL_NF_DEVICE_PCI;
    device.vendor_id = 0x1234u;
    device.device_id = 0x5678u;
    device.device_number = 4u;
    device.function_number = 1u;
    device.class_code = 0x010802u;
    assert(pl_nf_device_identity_validate(&device) == PL_NF_OK);
    device.device_number = 32u;
    assert(pl_nf_device_identity_validate(&device) == PL_NF_INVALID_ARGUMENT);

    memset(&freestanding, 0, sizeof(freestanding));
    freestanding.stack_bytes = 4096u;
    freestanding.static_storage_bytes = 8192u;
    copy_text(freestanding.entrypoint, sizeof(freestanding.entrypoint), "_start");
    assert(pl_nf_freestanding_validate(&freestanding, 1) == PL_NF_OK);
    freestanding.flags = PL_NF_FREESTANDING_HIDDEN_ALLOCATION;
    assert(pl_nf_freestanding_validate(&freestanding, 1) == PL_NF_UNSUPPORTED);
}

static void test_per_cpu_evidence_and_system_profile(void) {
    pl_nf_topology topology;
    pl_nf_per_cpu_store per_cpu;
    pl_nf_feature_observation feature;
    pl_nf_capability_set caps;
    pl_ll_target target;
    pl_ll_memory_map map;
    pl_nf_abi abi;
    pl_nf_freestanding_profile freestanding;
    pl_nf_system_profile profile;
    uint64_t counter = 0u;
    uint32_t failure_mask = UINT32_MAX;

    make_topology(&topology);
    assert(pl_nf_per_cpu_init(&per_cpu, &topology) == PL_NF_OK);
    assert(pl_nf_per_cpu_add(&per_cpu, 1u, 0u, 7u, &counter) == PL_NF_OK);
    assert(counter == 7u);
    assert(pl_nf_per_cpu_add(&per_cpu, 1u, 0u, UINT64_MAX, &counter) ==
           PL_NF_OUT_OF_RANGE);

    memset(&feature, 0, sizeof(feature));
    copy_text(feature.id, sizeof(feature.id), "avx2");
    feature.state = PL_NF_SUPPORT_UNKNOWN;
    feature.evidence = PL_NF_EVIDENCE_NONE;
    assert(pl_nf_feature_observation_validate(&feature) == PL_NF_OK);
    feature.state = PL_NF_SUPPORT_SUPPORTED;
    feature.evidence = PL_NF_EVIDENCE_HOST_QUERY;
    copy_text(feature.evidence_ref, sizeof(feature.evidence_ref), "host-probe-v1");
    assert(pl_nf_feature_observation_validate(&feature) == PL_NF_OK);

    make_target(&target);
    make_memory_map(&map);
    abi = make_abi();
    memset(&caps, 0, sizeof(caps));
    memset(&freestanding, 0, sizeof(freestanding));
    freestanding.stack_bytes = 4096u;
    freestanding.static_storage_bytes = 8192u;
    copy_text(freestanding.entrypoint, sizeof(freestanding.entrypoint), "_start");
    memset(&profile, 0, sizeof(profile));
    profile.version = PL_NF_ABI_VERSION;
    profile.target = &target;
    profile.memory_map = &map;
    profile.topology = &topology;
    profile.abi = &abi;
    profile.capabilities = &caps;
    profile.freestanding = &freestanding;
    profile.features = &feature;
    profile.feature_count = 1u;
    assert(pl_nf_system_profile_validate(&profile, &failure_mask) == PL_NF_OK);
    assert(failure_mask == 0u);
    {
        pl_nf_feature_observation duplicate_features[2] = {feature, feature};
        profile.features = duplicate_features;
        profile.feature_count = 2u;
        assert(pl_nf_system_profile_validate(&profile, &failure_mask) ==
               PL_NF_INVALID_STATE);
        assert((failure_mask & PL_NF_SYSTEM_FAIL_FEATURES) != 0u);
        profile.features = &feature;
        profile.feature_count = 1u;
    }
    profile.topology = NULL;
    assert(pl_nf_system_profile_validate(&profile, &failure_mask) ==
           PL_NF_INVALID_STATE);
    assert((failure_mask & PL_NF_SYSTEM_FAIL_TOPOLOGY) != 0u);
}

int main(void) {
    test_catalog_and_capabilities();
    test_topology_and_addresses();
    test_layout_dma_and_retry();
    test_result_and_cpu_backend();
    test_mmio_traps_and_leases();
    test_atomics_abi_sections_and_devices();
    test_per_cpu_evidence_and_system_profile();
    puts("Pytyliki native hardware framework tests passed.");
    return 0;
}
