#include "duck_apic.h"
#include "duck_scheduler.h"
#include "duck_syscall.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static void dummy_task_entry(void *argument) { (void)argument; }
static void dummy_task_exit(void *argument) { (void)argument; }

typedef struct fake_msr {
    uint64_t efer, star, lstar, sfmask, gs_base, kernel_gs_base;
    uint32_t fail_msr;
} fake_msr;

static int msr_read(void *context, uint32_t msr, uint64_t *value)
{
    fake_msr *fake=(fake_msr *)context;
    if(fake==NULL||value==NULL||msr!=DUCK_SYSCALL_MSR_EFER) return 0;
    *value=fake->efer;
    return 1;
}

static int msr_write(void *context, uint32_t msr, uint64_t value)
{
    fake_msr *fake=(fake_msr *)context;
    if(fake==NULL||msr==fake->fail_msr) return 0;
    switch(msr) {
    case DUCK_SYSCALL_MSR_EFER: fake->efer=value; break;
    case DUCK_SYSCALL_MSR_STAR: fake->star=value; break;
    case DUCK_SYSCALL_MSR_LSTAR: fake->lstar=value; break;
    case DUCK_SYSCALL_MSR_SFMASK: fake->sfmask=value; break;
    case DUCK_SYSCALL_MSR_GS_BASE: fake->gs_base=value; break;
    case DUCK_SYSCALL_MSR_KERNEL_GS_BASE: fake->kernel_gs_base=value; break;
    default: return 0;
    }
    return 1;
}

typedef struct fake_apic {
    uint32_t registers[256];
} fake_apic;

static int apic_read(void *context, uint32_t offset, uint32_t *value)
{
    fake_apic *fake = (fake_apic *)context;
    if (fake == NULL || value == NULL || (offset & 3u) != 0u || offset / 4u >= 256u) return 0;
    *value = fake->registers[offset / 4u];
    return 1;
}

static int apic_write(void *context, uint32_t offset, uint32_t value)
{
    fake_apic *fake = (fake_apic *)context;
    if (fake == NULL || (offset & 3u) != 0u || offset / 4u >= 256u) return 0;
    fake->registers[offset / 4u] = value;
    return 1;
}

static int64_t add_syscall(void *context, uint64_t caller_id, const uint64_t arguments[6])
{
    const uint64_t bias = *(const uint64_t *)context;
    return (int64_t)(caller_id + arguments[0] + arguments[1] + bias);
}

static int test_scheduler(void)
{
    duck_scheduler scheduler;
    uint64_t previous, next;
    duck_sched_init(&scheduler, 2u, 2u);
    CHECK(duck_sched_invariants_valid(&scheduler));
    CHECK(duck_sched_add(&scheduler, 1u, 5u, UINT64_C(1), 0x1000u) == DUCK_SCHED_OK);
    CHECK(duck_sched_add(&scheduler, 2u, 5u, UINT64_C(1), 0x2000u) == DUCK_SCHED_OK);
    CHECK(duck_sched_add(&scheduler, 3u, 7u, UINT64_C(2), 0x3000u) == DUCK_SCHED_OK);
    CHECK(duck_sched_add(&scheduler, 1u, 1u, UINT64_C(1), 0u) == DUCK_SCHED_DUPLICATE_ID);
    CHECK(duck_sched_tick(&scheduler, 0u, 1u, &previous, &next) == DUCK_SCHED_OK);
    CHECK(previous == 0u && next == 1u);
    CHECK(duck_sched_tick(&scheduler, 1u, 1u, &previous, &next) == DUCK_SCHED_OK);
    CHECK(next == 3u);
    CHECK(duck_sched_yield(&scheduler, 0u) == DUCK_SCHED_OK);
    CHECK(duck_sched_current(&scheduler, 0u) == 2u);
    CHECK(duck_sched_tick(&scheduler, 0u, 2u, &previous, &next) == DUCK_SCHED_OK);
    CHECK(previous == 2u && next == 1u);
    CHECK(duck_sched_block(&scheduler, 0u) == DUCK_SCHED_OK);
    CHECK(duck_sched_current(&scheduler, 0u) == 2u);
    CHECK(duck_sched_wake(&scheduler, 1u) == DUCK_SCHED_OK);
    CHECK(duck_sched_invariants_valid(&scheduler));
    {
        duck_scheduler preempt;
        uint64_t old_id = 0u, new_id = 0u;
        _Alignas(16) uint8_t stack[512];
        const uint64_t initial_stack = duck_sched_context_init(
            stack, sizeof(stack), dummy_task_entry, dummy_task_exit
        );
        CHECK(initial_stack != 0u && (initial_stack & 15u) == 0u);
        CHECK(((const uint64_t *)(uintptr_t)initial_stack)[6] ==
              (uint64_t)(uintptr_t)dummy_task_entry);
        CHECK(((const uint64_t *)(uintptr_t)initial_stack)[7] ==
              (uint64_t)(uintptr_t)dummy_task_exit);
        CHECK(duck_sched_context_init(stack, 8u, dummy_task_entry, dummy_task_exit) == 0u);

        duck_sched_init(&preempt, 1u, 5u);
        CHECK(duck_sched_add(&preempt, 10u, 1u, UINT64_C(1), 0x1000u) == DUCK_SCHED_OK);
        CHECK(duck_sched_tick(&preempt, 0u, 1u, &old_id, &new_id) == DUCK_SCHED_OK);
        CHECK(new_id == 10u);
        CHECK(duck_sched_add(&preempt, 11u, 9u, UINT64_C(1), 0x2000u) == DUCK_SCHED_OK);
        CHECK(duck_sched_tick(&preempt, 0u, 1u, &old_id, &new_id) == DUCK_SCHED_OK);
        CHECK(old_id == 10u && new_id == 11u);
        CHECK(duck_sched_invariants_valid(&preempt));
    }
    return 1;
}

static int test_syscalls(void)
{
    duck_syscall_table table;
    duck_syscall_frame frame = {0u, {4u, 5u, 0u, 0u, 0u, 0u}, 0x400000u, 0x700000u, 0x202u};
    uint64_t result = 0u, bias = 9u;
    duck_syscall_table_init(&table);
    CHECK(duck_syscall_register(&table, 1u, UINT64_C(0x04), add_syscall, &bias) == DUCK_SYSCALL_OK);
    frame.number = 1u;
    CHECK(duck_syscall_dispatch(&table, &frame, 7u, UINT64_C(0x04), &result) == DUCK_SYSCALL_OK);
    CHECK((int64_t)result == 25);
    CHECK(duck_syscall_dispatch(&table, &frame, 7u, 0u, &result) == DUCK_SYSCALL_PERMISSION_DENIED);
    CHECK(duck_syscall_user_range_valid(0x400000u, 4096u));
    CHECK(!duck_syscall_user_range_valid(0x7ffffffffffeu, 4u));
    frame.flags |= UINT64_C(3) << 12u;
    CHECK(duck_syscall_dispatch(&table, &frame, 7u, UINT64_C(0x04), &result) == DUCK_SYSCALL_INVALID_USER_CONTEXT);
    frame.flags = 0x202u;
    {
        fake_msr fake = {0u,0u,0u,0u,0u,0u,0u};
        duck_syscall_msr_ops ops = {&fake,msr_read,msr_write};
        CHECK(duck_syscall_cpu_enable(
            &ops, 0x08u, 0x13u, UINT64_C(0xffffffff80001000),
            UINT64_C(0xffff900000001000), 0u, DUCK_SYSCALL_DEFAULT_SFMASK
        ) == DUCK_SYSCALL_OK);
        CHECK((fake.efer & DUCK_SYSCALL_EFER_SCE) != 0u);
        CHECK(fake.star == ((UINT64_C(0x13) << 48u) | (UINT64_C(0x08) << 32u)));
        CHECK(fake.lstar == UINT64_C(0xffffffff80001000));
        CHECK(fake.gs_base == 0u);
        CHECK(fake.kernel_gs_base == UINT64_C(0xffff900000001000));
        CHECK(fake.sfmask == DUCK_SYSCALL_DEFAULT_SFMASK);
        CHECK(duck_syscall_cpu_enable(&ops,0x08u,0x20u,UINT64_C(0xffffffff80001000),UINT64_C(0xffff900000001000),0u,DUCK_SYSCALL_DEFAULT_SFMASK)
              == DUCK_SYSCALL_INVALID_ARGUMENT);
        fake.fail_msr = DUCK_SYSCALL_MSR_LSTAR;
        CHECK(duck_syscall_cpu_enable(&ops,0x08u,0x13u,UINT64_C(0xffffffff80001000),UINT64_C(0xffff900000001000),0u,DUCK_SYSCALL_DEFAULT_SFMASK)
              == DUCK_SYSCALL_INVALID_ARGUMENT);
    }
    {
        duck_syscall_arch_frame arch = {0};
        duck_syscall_context context = {&table,7u,UINT64_C(0x04)};
        arch.rax = 1u;
        arch.rdi = 4u;
        arch.rsi = 5u;
        arch.rcx = 0x400000u;
        arch.r11 = 0x202u | (UINT64_C(3) << 12u) |
            (UINT64_C(1) << 10u) | (UINT64_C(1) << 18u) |
            (UINT64_C(1) << 19u);
        result = duck_syscall_arch_dispatch(&arch,&context,0x700000u);
        CHECK((int64_t)result == 25);
        CHECK((arch.r11 & ((UINT64_C(3) << 12u) |
            (UINT64_C(1) << 10u) | (UINT64_C(1) << 18u) |
            (UINT64_C(1) << 19u))) == 0u);
        CHECK((arch.r11 & (UINT64_C(1) << 1u)) != 0u);
        CHECK((arch.r11 & (UINT64_C(1) << 9u)) != 0u);
    }
    frame.instruction_pointer = 0xffff800000000000u;
    CHECK(duck_syscall_dispatch(&table, &frame, 7u, UINT64_C(0x04), &result) == DUCK_SYSCALL_INVALID_USER_CONTEXT);
    return 1;
}

static int test_apic(void)
{
    fake_apic fake = {{0u}};
    duck_apic_ops ops = {&fake, apic_read, apic_write};
    duck_local_apic apic = {0};
    fake.registers[0x20u / 4u] = UINT32_C(0x02000000);
    CHECK(duck_apic_attach(&apic, &ops) == DUCK_APIC_OK);
    CHECK(apic.apic_id == 2u);
    CHECK(duck_apic_timer_configure(&apic, 0x40u, 1000u, 0x0bu, 1) == DUCK_APIC_OK);
    CHECK(fake.registers[0x320u / 4u] == UINT32_C(0x00020040));
    CHECK(fake.registers[0x380u / 4u] == 1000u);
    CHECK(duck_apic_eoi(&apic) == DUCK_APIC_OK);
    CHECK(duck_apic_send_ipi(&apic, 3u, 0x41u, 8u) == DUCK_APIC_OK);
    CHECK(fake.registers[0x310u / 4u] == UINT32_C(0x03000000));
    CHECK(fake.registers[0x300u / 4u] == 0x41u);
    return 1;
}

int main(void)
{
    if (!test_scheduler() || !test_syscalls() || !test_apic()) return 1;
    puts("Duck kernel runtime tests: ok");
    return 0;
}
