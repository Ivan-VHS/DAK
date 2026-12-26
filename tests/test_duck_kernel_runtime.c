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
    CHECK(duck_sched_wake(&scheduler, 1u) == DUCK_SCHED_INVALID_STATE);
    CHECK(duck_sched_invariants_valid(&scheduler));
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
