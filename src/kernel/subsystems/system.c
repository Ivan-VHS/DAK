#include "system.h"

typedef struct core_descriptor {
    dak_kernel_system_core_id id;
    uint16_t first, last;
    dak_kernel_system_core_id prerequisite;
    const char *name;
} core_descriptor;

/* One ownership partition and a strict, acyclic core start order. */
static const core_descriptor cores[] = {
    {DAK_SYSTEM_CORE_PLATFORM, DAK_KSUB_FIRMWARE_BOOT_ROM,
     DAK_KSUB_IDLE_POWER_GOVERNOR, (dak_kernel_system_core_id)0, "Platform Core"},
    {DAK_SYSTEM_CORE_EXECUTION_TRUST, DAK_KSUB_SPINLOCK_FAMILY,
     DAK_KSUB_VDSO_FAST_PATH, DAK_SYSTEM_CORE_PLATFORM, "Execution & Trust Core"},
    {DAK_SYSTEM_CORE_DEVICE_IO, DAK_KSUB_BUS_ENUMERATOR,
     DAK_KSUB_UPDATE_EPOCH_SWITCH, DAK_SYSTEM_CORE_EXECUTION_TRUST, "Device & I/O Fabric"}
};

static const core_descriptor *find_core(dak_kernel_system_core_id id) {
    size_t i;
    for(i=0u;i<sizeof(cores)/sizeof(cores[0]);++i) if(cores[i].id==id) return &cores[i];
    return NULL;
}
static dak_kernel_system_status map_status(dak_kernel_subsystem_status s) {
    switch(s) {
        case DAK_KERNEL_SUBSYSTEM_OK: return DAK_KERNEL_SYSTEM_OK;
        case DAK_KERNEL_SUBSYSTEM_INVALID_ARGUMENT: return DAK_KERNEL_SYSTEM_INVALID_ARGUMENT;
        case DAK_KERNEL_SUBSYSTEM_INVALID_ID: return DAK_KERNEL_SYSTEM_INVALID_SUBSYSTEM;
        case DAK_KERNEL_SUBSYSTEM_INVALID_STATE:
        case DAK_KERNEL_SUBSYSTEM_INVALID_TRANSITION: return DAK_KERNEL_SYSTEM_INVALID_TRANSITION;
        default: return DAK_KERNEL_SYSTEM_REGISTRY_CORRUPT;
    }
}
void dak_kernel_system_init(dak_kernel_system *system) {
    if(system!=NULL) dak_kernel_subsystem_registry_init(&system->subsystems);
}
dak_kernel_system_core_id dak_kernel_system_core_for_subsystem(uint16_t id) {
    size_t i;
    if(id==0u||id>DAK_KERNEL_SUBSYSTEM_COUNT) return (dak_kernel_system_core_id)0;
    for(i=0u;i<sizeof(cores)/sizeof(cores[0]);++i)
        if(id>=cores[i].first&&id<=cores[i].last) return cores[i].id;
    return (dak_kernel_system_core_id)0;
}
dak_kernel_system_status dak_kernel_system_core_snapshot_get(
    const dak_kernel_system *system,dak_kernel_system_core_id id,
    dak_kernel_system_core_snapshot *out
) {
    const core_descriptor *core;
    uint16_t sid;
    if(system==NULL||out==NULL) return DAK_KERNEL_SYSTEM_INVALID_ARGUMENT;
    core=find_core(id);
    if(core==NULL) return DAK_KERNEL_SYSTEM_INVALID_CORE;
    out->core_id=id; out->name=core->name;
    out->subsystem_count=(size_t)(core->last-core->first)+1u;
    out->declared_count=0u; out->starting_count=0u; out->ready_count=0u;
    out->degraded_count=0u; out->failed_count=0u;
    for(sid=core->first;sid<=core->last;++sid) {
        dak_kernel_subsystem_state state;
        if(dak_kernel_subsystem_registry_get(&system->subsystems,sid,&state)!=DAK_KERNEL_SUBSYSTEM_OK)
            return DAK_KERNEL_SYSTEM_REGISTRY_CORRUPT;
        switch(state) {
            case DAK_KERNEL_SUBSYSTEM_DECLARED: ++out->declared_count; break;
            case DAK_KERNEL_SUBSYSTEM_STARTING: ++out->starting_count; break;
            case DAK_KERNEL_SUBSYSTEM_READY: ++out->ready_count; break;
            case DAK_KERNEL_SUBSYSTEM_DEGRADED: ++out->degraded_count; break;
            case DAK_KERNEL_SUBSYSTEM_FAILED: ++out->failed_count; break;
            default: return DAK_KERNEL_SYSTEM_REGISTRY_CORRUPT;
        }
    }
    if(out->failed_count) out->state=DAK_KERNEL_SUBSYSTEM_FAILED;
    else if(out->degraded_count) out->state=DAK_KERNEL_SUBSYSTEM_DEGRADED;
    else if(out->ready_count==out->subsystem_count) out->state=DAK_KERNEL_SUBSYSTEM_READY;
    else if(out->ready_count||out->starting_count) out->state=DAK_KERNEL_SUBSYSTEM_STARTING;
    else out->state=DAK_KERNEL_SUBSYSTEM_DECLARED;
    return DAK_KERNEL_SYSTEM_OK;
}
dak_kernel_system_status dak_kernel_system_transition(
    dak_kernel_system *system,uint16_t id,dak_kernel_subsystem_state next
) {
    const dak_kernel_system_core_id core_id=dak_kernel_system_core_for_subsystem(id);
    const core_descriptor *core;
    if(system==NULL) return DAK_KERNEL_SYSTEM_INVALID_ARGUMENT;
    if(core_id==(dak_kernel_system_core_id)0) return DAK_KERNEL_SYSTEM_INVALID_SUBSYSTEM;
    core=find_core(core_id);
    if(core==NULL) return DAK_KERNEL_SYSTEM_INVALID_CORE;
    if(next==DAK_KERNEL_SUBSYSTEM_STARTING&&core->prerequisite!=(dak_kernel_system_core_id)0) {
        dak_kernel_system_core_snapshot prerequisite;
        dak_kernel_system_status status=dak_kernel_system_core_snapshot_get(system,core->prerequisite,&prerequisite);
        if(status!=DAK_KERNEL_SYSTEM_OK) return status;
        if(prerequisite.state!=DAK_KERNEL_SUBSYSTEM_READY) return DAK_KERNEL_SYSTEM_DEPENDENCY_NOT_READY;
    }
    return map_status(dak_kernel_subsystem_registry_transition(&system->subsystems,id,next));
}
dak_kernel_system_status dak_kernel_system_subsystem_state(
    const dak_kernel_system *system,uint16_t id,dak_kernel_subsystem_state *state
) {
    if(system==NULL||state==NULL) return DAK_KERNEL_SYSTEM_INVALID_ARGUMENT;
    return map_status(dak_kernel_subsystem_registry_get(&system->subsystems,id,state));
}
dak_kernel_system_status dak_kernel_system_mark_ready(dak_kernel_system *system,uint16_t id) {
    dak_kernel_subsystem_state current;
    dak_kernel_system_status status;
    if(system==NULL) return DAK_KERNEL_SYSTEM_INVALID_ARGUMENT;
    status=dak_kernel_system_subsystem_state(system,id,&current);
    if(status!=DAK_KERNEL_SYSTEM_OK) return status;
    if(current==DAK_KERNEL_SUBSYSTEM_READY) return DAK_KERNEL_SYSTEM_OK;
    if(current!=DAK_KERNEL_SUBSYSTEM_STARTING) {
        status=dak_kernel_system_transition(system,id,DAK_KERNEL_SUBSYSTEM_STARTING);
        if(status!=DAK_KERNEL_SYSTEM_OK) return status;
    }
    return dak_kernel_system_transition(system,id,DAK_KERNEL_SUBSYSTEM_READY);
}


dak_kernel_system_status dak_kernel_system_product_snapshot_get(
    const dak_kernel_system *system,
    dak_kernel_system_product_snapshot *out
) {
    dak_kernel_system_product_snapshot snapshot = {0};

    if (system == NULL || out == NULL) return DAK_KERNEL_SYSTEM_INVALID_ARGUMENT;

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_KERNEL_SYSTEM_PRODUCT_ABI;
    snapshot.subsystem_count = DAK_KERNEL_SUBSYSTEM_COUNT;
    snapshot.product_gate = 1u;
    snapshot.product_state = DAK_KERNEL_SYSTEM_PRODUCT_READY;

    for (uint16_t subsystem_id = 1u;
         subsystem_id <= DAK_KERNEL_SUBSYSTEM_COUNT;
         ++subsystem_id) {
        dak_kernel_subsystem_state state;
        const uint64_t bit = UINT64_C(1) << (subsystem_id - 1u);
        if (dak_kernel_subsystem_registry_get(
                &system->subsystems, subsystem_id, &state) != DAK_KERNEL_SUBSYSTEM_OK) {
            return DAK_KERNEL_SYSTEM_REGISTRY_CORRUPT;
        }

        switch (state) {
        case DAK_KERNEL_SUBSYSTEM_DECLARED:
            ++snapshot.declared_count;
            break;
        case DAK_KERNEL_SUBSYSTEM_STARTING:
            ++snapshot.starting_count;
            break;
        case DAK_KERNEL_SUBSYSTEM_READY:
            ++snapshot.ready_count;
            break;
        case DAK_KERNEL_SUBSYSTEM_DEGRADED:
            ++snapshot.degraded_count;
            break;
        case DAK_KERNEL_SUBSYSTEM_FAILED:
            ++snapshot.failed_count;
            snapshot.failed_mask |= bit;
            break;
        default:
            return DAK_KERNEL_SYSTEM_REGISTRY_CORRUPT;
        }

        if (state != DAK_KERNEL_SUBSYSTEM_READY) {
            snapshot.product_gate = 0u;
            snapshot.unavailable_mask |= bit;
        }
    }

    if (snapshot.failed_count != 0u) {
        snapshot.product_state = DAK_KERNEL_SYSTEM_PRODUCT_BLOCKED;
    } else if (snapshot.product_gate == 0u) {
        snapshot.product_state = DAK_KERNEL_SYSTEM_PRODUCT_DEGRADED;
    }

    *out = snapshot;
    return DAK_KERNEL_SYSTEM_OK;
}

const char *dak_kernel_system_product_state_name(uint32_t state) {
    switch (state) {
    case DAK_KERNEL_SYSTEM_PRODUCT_READY: return "ready";
    case DAK_KERNEL_SYSTEM_PRODUCT_DEGRADED: return "degraded";
    case DAK_KERNEL_SYSTEM_PRODUCT_BLOCKED: return "blocked";
    default: return "invalid";
    }
}
