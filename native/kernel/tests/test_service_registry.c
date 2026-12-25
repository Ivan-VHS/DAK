#ifdef NDEBUG
#undef NDEBUG
#endif
#include "service_registry.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 duck_service_registry r;duck_service_registry_init(&r);
 assert(duck_service_register(&r,1u,"memory",DUCK_SERVICE_READY,1u));
 assert(duck_service_register(&r,2u,"vfs",DUCK_SERVICE_READY,2u));
 assert(duck_service_register(&r,3u,"network",DUCK_SERVICE_DEGRADED,3u));
 assert(!duck_service_register(&r,2u,"duplicate",DUCK_SERVICE_READY,4u));
 assert(duck_service_count_ready(&r)==2u);
 assert(duck_service_heartbeat(&r,2u,5u));
 assert(!duck_service_heartbeat(&r,2u,4u));
 assert(duck_service_set_state(&r,3u,DUCK_SERVICE_READY,0u,6u));
 assert(duck_service_count_ready(&r)==3u);
 assert(duck_service_find(&r,3u)->heartbeat_tick==6u);
 puts("Duck service registry tests passed.");
 return 0;
}
