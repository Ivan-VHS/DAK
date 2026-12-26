#include "duck_component_runtime.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

typedef struct lifecycle_state { int starts; int stops; } lifecycle_state;

static int verify_signature(void *context, const uint8_t hash[DUCK_COMPONENT_HASH_BYTES],
                            const uint8_t *signature, size_t length)
{
    (void)context;
    return hash[0] == 0x42u && signature != NULL && length == 4u;
}
static int start_component(void *context)
{
    lifecycle_state *state=(lifecycle_state *)context;
    ++state->starts; return 0;
}
static int stop_component(void *context)
{
    lifecycle_state *state=(lifecycle_state *)context;
    ++state->stops; return 0;
}

static int test_runtime(void)
{
    duck_component_runtime runtime;
    duck_component_manifest_v1 manifest;
    lifecycle_state life={0,0};
    uint64_t generation=0u, observed=0u;
    duck_component_state state;
    (void)memset(&manifest,0,sizeof(manifest));
    manifest.abi_version=DUCK_COMPONENT_ABI_VERSION;
    manifest.struct_size=(uint32_t)sizeof(manifest);
    manifest.component_id=17u;
    manifest.required_capabilities=0x03u;
    (void)strcpy(manifest.name,"storage-service");
    (void)strcpy(manifest.version,"1.0.0");
    manifest.artifact_hash[0]=0x42u;
    manifest.signature[0]=1u;
    manifest.signature_length=4u;
    manifest.start=start_component;
    manifest.stop=stop_component;
    manifest.context=&life;

    CHECK(duck_component_runtime_init(&runtime,verify_signature,NULL)==DUCK_COMPONENT_OK);
    CHECK(duck_component_register(&runtime,&manifest,0x01u,&generation)==DUCK_COMPONENT_CAPABILITY_DENIED);
    CHECK(duck_component_register(&runtime,&manifest,0x03u,&generation)==DUCK_COMPONENT_OK);
    CHECK(generation!=0u);
    CHECK(duck_component_register(&runtime,&manifest,0x03u,&generation)==DUCK_COMPONENT_DUPLICATE_ID);
    CHECK(duck_component_start(&runtime,17u)==DUCK_COMPONENT_OK);
    CHECK(life.starts==1);
    CHECK(duck_component_query(&runtime,17u,&state,&observed)==DUCK_COMPONENT_OK);
    CHECK(state==DUCK_COMPONENT_RUNNING && observed!=0u);
    CHECK(duck_component_unregister(&runtime,17u)==DUCK_COMPONENT_INVALID_STATE);
    CHECK(duck_component_stop(&runtime,17u)==DUCK_COMPONENT_OK);
    CHECK(life.stops==1);
    CHECK(duck_component_unregister(&runtime,17u)==DUCK_COMPONENT_OK);
    CHECK(duck_component_query(&runtime,17u,&state,&observed)==DUCK_COMPONENT_NOT_FOUND);
    return 1;
}

int main(void)
{
    if(!test_runtime()) return 1;
    puts("Duck component runtime tests: ok");
    return 0;
}
