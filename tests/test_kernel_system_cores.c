#include "system.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"check failed %s:%d: %s\n",__FILE__,__LINE__,#x);return 0;} } while(0)
static int mark_range(dak_kernel_system *s,uint16_t first,uint16_t last){uint16_t id;for(id=first;id<=last;++id)if(dak_kernel_system_mark_ready(s,id)!=DAK_KERNEL_SYSTEM_OK)return 0;return 1;}
static int test_partition(void){
 dak_kernel_system s; dak_kernel_system_core_snapshot p;
 dak_kernel_system_init(&s);
 for(uint16_t i=1u;i<=15u;++i)CHECK(dak_kernel_system_core_for_subsystem(i)==DAK_SYSTEM_CORE_PLATFORM);
 for(uint16_t i=16u;i<=30u;++i)CHECK(dak_kernel_system_core_for_subsystem(i)==DAK_SYSTEM_CORE_EXECUTION_TRUST);
 for(uint16_t i=31u;i<=55u;++i)CHECK(dak_kernel_system_core_for_subsystem(i)==DAK_SYSTEM_CORE_DEVICE_IO);
 CHECK(dak_kernel_system_core_for_subsystem(0u)==(dak_kernel_system_core_id)0);
 CHECK(dak_kernel_system_core_for_subsystem(56u)==(dak_kernel_system_core_id)0);
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_PLATFORM,&p)==DAK_KERNEL_SYSTEM_OK);
 CHECK(p.subsystem_count==15u&&p.declared_count==15u&&p.state==DAK_KERNEL_SUBSYSTEM_DECLARED);
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_EXECUTION_TRUST,&p)==DAK_KERNEL_SYSTEM_OK&&p.subsystem_count==15u);
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_DEVICE_IO,&p)==DAK_KERNEL_SYSTEM_OK&&p.subsystem_count==25u);
 return 1;
}
static int test_gates_and_aggregate(void){
 dak_kernel_system s; dak_kernel_system_core_snapshot p; dak_kernel_system_init(&s);
 CHECK(mark_range(&s,1u,6u));
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_PLATFORM,&p)==DAK_KERNEL_SYSTEM_OK);
 CHECK(p.ready_count==6u&&p.declared_count==9u&&p.state==DAK_KERNEL_SUBSYSTEM_STARTING);
 CHECK(dak_kernel_system_transition(&s,16u,DAK_KERNEL_SUBSYSTEM_STARTING)==DAK_KERNEL_SYSTEM_DEPENDENCY_NOT_READY);
 CHECK(dak_kernel_system_transition(&s,31u,DAK_KERNEL_SUBSYSTEM_STARTING)==DAK_KERNEL_SYSTEM_DEPENDENCY_NOT_READY);
 CHECK(mark_range(&s,7u,15u));
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_PLATFORM,&p)==DAK_KERNEL_SYSTEM_OK&&p.state==DAK_KERNEL_SUBSYSTEM_READY&&p.ready_count==15u);
 CHECK(mark_range(&s,16u,30u));
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_EXECUTION_TRUST,&p)==DAK_KERNEL_SYSTEM_OK&&p.state==DAK_KERNEL_SUBSYSTEM_READY&&p.ready_count==15u);
 CHECK(mark_range(&s,31u,55u));
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_DEVICE_IO,&p)==DAK_KERNEL_SYSTEM_OK&&p.state==DAK_KERNEL_SUBSYSTEM_READY&&p.ready_count==25u);
 return 1;
}
static int test_failure_retry_invalid(void){
 dak_kernel_system s; dak_kernel_system_core_snapshot p; dak_kernel_subsystem_state state;
 dak_kernel_system_init(&s); CHECK(mark_range(&s,1u,30u)); CHECK(mark_range(&s,31u,54u));
 CHECK(dak_kernel_system_transition(&s,55u,DAK_KERNEL_SUBSYSTEM_STARTING)==DAK_KERNEL_SYSTEM_OK);
 CHECK(dak_kernel_system_transition(&s,55u,DAK_KERNEL_SUBSYSTEM_FAILED)==DAK_KERNEL_SYSTEM_OK);
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_DEVICE_IO,&p)==DAK_KERNEL_SYSTEM_OK&&p.state==DAK_KERNEL_SUBSYSTEM_FAILED&&p.failed_count==1u);
 CHECK(dak_kernel_system_mark_ready(&s,55u)==DAK_KERNEL_SYSTEM_OK);
 CHECK(dak_kernel_system_core_snapshot_get(&s,DAK_SYSTEM_CORE_DEVICE_IO,&p)==DAK_KERNEL_SYSTEM_OK&&p.state==DAK_KERNEL_SUBSYSTEM_READY);
 CHECK(dak_kernel_system_core_snapshot_get(&s,(dak_kernel_system_core_id)99,&p)==DAK_KERNEL_SYSTEM_INVALID_CORE);
 CHECK(dak_kernel_system_core_snapshot_get(NULL,DAK_SYSTEM_CORE_PLATFORM,&p)==DAK_KERNEL_SYSTEM_INVALID_ARGUMENT);
 CHECK(dak_kernel_system_mark_ready(&s,56u)==DAK_KERNEL_SYSTEM_INVALID_SUBSYSTEM);
 CHECK(dak_kernel_system_subsystem_state(&s,1u,&state)==DAK_KERNEL_SYSTEM_OK&&state==DAK_KERNEL_SUBSYSTEM_READY);
 CHECK(dak_kernel_system_transition(&s,1u,DAK_KERNEL_SUBSYSTEM_DECLARED)==DAK_KERNEL_SYSTEM_INVALID_TRANSITION);
 return 1;
}
static int test_onecore_multiplicative_gate(void) {
    dak_kernel_system system;
    dak_kernel_system_product_snapshot snapshot;
    dak_kernel_system_init(&system);

    CHECK(dak_kernel_system_product_snapshot_get(&system, &snapshot) == DAK_KERNEL_SYSTEM_OK);
    CHECK(snapshot.subsystem_count == 55u);
    CHECK(snapshot.declared_count == 55u && snapshot.ready_count == 0u);
    CHECK(snapshot.product_gate == 0u);
    CHECK(snapshot.product_state == DAK_KERNEL_SYSTEM_PRODUCT_DEGRADED);
    CHECK(snapshot.unavailable_mask == ((UINT64_C(1) << 55u) - 1u));

    CHECK(mark_range(&system, 1u, 15u));
    CHECK(mark_range(&system, 16u, 30u));
    CHECK(mark_range(&system, 31u, 55u));
    CHECK(dak_kernel_system_product_snapshot_get(&system, &snapshot) == DAK_KERNEL_SYSTEM_OK);
    CHECK(snapshot.ready_count == 55u && snapshot.failed_count == 0u);
    CHECK(snapshot.product_gate == 1u);
    CHECK(snapshot.product_state == DAK_KERNEL_SYSTEM_PRODUCT_READY);
    CHECK(snapshot.unavailable_mask == 0u && snapshot.failed_mask == 0u);

    CHECK(dak_kernel_system_transition(&system, DAK_KSUB_AUDIO_PCM_DMA,
        DAK_KERNEL_SUBSYSTEM_DEGRADED) == DAK_KERNEL_SYSTEM_OK);
    CHECK(dak_kernel_system_product_snapshot_get(&system, &snapshot) == DAK_KERNEL_SYSTEM_OK);
    CHECK(snapshot.ready_count == 54u && snapshot.degraded_count == 1u);
    CHECK(snapshot.product_gate == 0u);
    CHECK(snapshot.product_state == DAK_KERNEL_SYSTEM_PRODUCT_DEGRADED);
    CHECK(snapshot.unavailable_mask == (UINT64_C(1) << (DAK_KSUB_AUDIO_PCM_DMA - 1u)));

    CHECK(dak_kernel_system_transition(&system, DAK_KSUB_UPDATE_EPOCH_SWITCH,
        DAK_KERNEL_SUBSYSTEM_FAILED) == DAK_KERNEL_SYSTEM_OK);
    CHECK(dak_kernel_system_product_snapshot_get(&system, &snapshot) == DAK_KERNEL_SYSTEM_OK);
    CHECK(snapshot.failed_count == 1u && snapshot.degraded_count == 1u);
    CHECK(snapshot.product_gate == 0u);
    CHECK(snapshot.product_state == DAK_KERNEL_SYSTEM_PRODUCT_BLOCKED);
    CHECK(snapshot.failed_mask == (UINT64_C(1) << (DAK_KSUB_UPDATE_EPOCH_SWITCH - 1u)));
    CHECK(strcmp(dak_kernel_system_product_state_name(snapshot.product_state), "blocked") == 0);

    CHECK(dak_kernel_system_product_snapshot_get(NULL, &snapshot) ==
        DAK_KERNEL_SYSTEM_INVALID_ARGUMENT);
    CHECK(dak_kernel_system_product_snapshot_get(&system, NULL) ==
        DAK_KERNEL_SYSTEM_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    if (!test_partition()) return 1;
    if (!test_gates_and_aggregate()) return 1;
    if (!test_onecore_multiplicative_gate()) return 1;
    if (!test_failure_retry_invalid()) return 1;
    puts("DAK OneCore three-core / 55-subsystem composition tests passed");
    return 0;
}
