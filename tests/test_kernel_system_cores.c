#include "system.h"
#include <stdio.h>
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
int main(void){if(!test_partition())return 1;if(!test_gates_and_aggregate())return 1;if(!test_failure_retry_invalid())return 1;puts("DAK three-core system orchestration tests passed");return 0;}
