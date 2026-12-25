#include "service_registry.h"
static size_t text_length(const char *s,size_t cap){size_t n=0u;if(s==NULL)return cap;while(n<cap&&s[n]!='\\0')++n;return n;}
static void copy_name(char *out,size_t cap,const char *in){size_t n=text_length(in,cap-1u);for(size_t i=0u;i<n;++i)out[i]=in[i];out[n]='\\0';}
void duck_service_registry_init(duck_service_registry *r){if(r==NULL)return;for(size_t i=0u;i<sizeof(*r);++i)((uint8_t *)r)[i]=0u;}
const duck_service_record *duck_service_find(const duck_service_registry *r,uint32_t id){if(r==NULL||id==0u)return NULL;for(size_t i=0u;i<r->count;++i)if(r->records[i].id==id)return &r->records[i];return NULL;}
int duck_service_register(duck_service_registry *r,uint32_t id,const char *name,duck_service_state state,uint64_t tick){
 if(r==NULL||id==0u||name==NULL||state<DUCK_SERVICE_STOPPED||state>DUCK_SERVICE_FAILED||text_length(name,DUCK_SERVICE_NAME_CAPACITY)==0u||text_length(name,DUCK_SERVICE_NAME_CAPACITY)>=DUCK_SERVICE_NAME_CAPACITY||r->revision==UINT64_MAX)return 0;
 if(duck_service_find(r,id)!=NULL||r->count>=DUCK_SERVICE_REGISTRY_CAPACITY)return 0;
 duck_service_record *record=&r->records[r->count++];for(size_t i=0u;i<sizeof(*record);++i)((uint8_t *)record)[i]=0u;
 record->id=id;record->generation=1u;record->state=state;record->started_tick=tick;record->heartbeat_tick=tick;copy_name(record->name,sizeof(record->name),name);++r->revision;return 1;
}
int duck_service_set_state(duck_service_registry *r,uint32_t id,duck_service_state state,uint32_t health,uint64_t tick){
 if(r==NULL||state<DUCK_SERVICE_STOPPED||state>DUCK_SERVICE_FAILED||r->revision==UINT64_MAX)return 0;
 for(size_t i=0u;i<r->count;++i)if(r->records[i].id==id){r->records[i].state=state;r->records[i].health_code=health;r->records[i].heartbeat_tick=tick;++r->revision;return 1;}return 0;
}
int duck_service_heartbeat(duck_service_registry *r,uint32_t id,uint64_t tick){
 if(r==NULL||r->revision==UINT64_MAX)return 0;
 for(size_t i=0u;i<r->count;++i)if(r->records[i].id==id){if(tick<r->records[i].heartbeat_tick)return 0;r->records[i].heartbeat_tick=tick;++r->revision;return 1;}return 0;
}
size_t duck_service_count_ready(const duck_service_registry *r){size_t count=0u;if(r==NULL)return 0u;for(size_t i=0u;i<r->count;++i)if(r->records[i].state==DUCK_SERVICE_READY)++count;return count;}
