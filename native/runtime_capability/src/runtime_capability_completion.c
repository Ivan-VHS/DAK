#include "duck/runtime_capability_completion.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static void rcc_lock(duck_rcc_runtime *runtime)
{
    while (atomic_flag_test_and_set_explicit(&runtime->lock, memory_order_acquire)) {
    }
}

static void rcc_unlock(duck_rcc_runtime *runtime)
{
    atomic_flag_clear_explicit(&runtime->lock, memory_order_release);
}

static size_t bounded_length(const char *value, size_t capacity)
{
    size_t index;
    if (value == NULL) return capacity;
    for (index = 0u; index < capacity; ++index) {
        if (value[index] == '\0') return index;
    }
    return capacity;
}

static int text_valid(const char *value, size_t capacity, int allow_empty)
{
    const size_t length = bounded_length(value, capacity);
    size_t index;
    if (length == capacity || (!allow_empty && length == 0u)) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20u || ch > 0x7eu) return 0;
    }
    return 1;
}

static int text_equal(const char *left, const char *right)
{
    return left != NULL && right != NULL && strcmp(left, right) == 0;
}

static int digest_valid(const char *digest)
{
    size_t index;
    if (bounded_length(digest, DUCK_RCC_DIGEST_CAP) != 64u) return 0;
    for (index = 0u; index < 64u; ++index) {
        const char value = digest[index];
        const int hex = (value >= '0' && value <= '9') ||
                        (value >= 'a' && value <= 'f') ||
                        (value >= 'A' && value <= 'F');
        if (!hex) return 0;
    }
    return 1;
}

static int request_valid(const duck_rcc_request *request)
{
    size_t index;
    size_t other;
    if (request == NULL ||
        !text_valid(request->request_id, sizeof(request->request_id), 0) ||
        !text_valid(request->feature_id, sizeof(request->feature_id), 0) ||
        !text_valid(request->target_device_id, sizeof(request->target_device_id), 1) ||
        !text_valid(request->contract_version, sizeof(request->contract_version), 0) ||
        request->target_layer != DUCK_RCC_LAYER_USERLAND ||
        request->required_capability_count == 0u ||
        request->required_capability_count > DUCK_RCC_MAX_REQUIRED_CAPABILITIES ||
        request->budget.max_memory_bytes < 1024u * 1024u ||
        request->budget.max_memory_bytes > 64u * 1024u * 1024u ||
        request->budget.max_cpu_ms == 0u || request->budget.max_cpu_ms > 5000u ||
        request->budget.deadline_ms < 1000u || request->budget.deadline_ms > 60000u ||
        request->budget.max_output_bytes < 4096u ||
        request->budget.max_output_bytes > 64u * 1024u * 1024u) {
        return 0;
    }
    if ((request->target_device_id[0] == '\0') !=
        (request->target_device_generation == 0u)) {
        return 0;
    }
    for (index = 0u; index < request->required_capability_count; ++index) {
        const char *capability = request->required_capabilities[index];
        if (!text_valid(capability, DUCK_RCC_OPERATION_CAP, 0) ||
            strchr(capability, '*') != NULL) return 0;
        for (other = index + 1u; other < request->required_capability_count; ++other) {
            if (strcmp(capability, request->required_capabilities[other]) == 0) return 0;
        }
    }
    return 1;
}

static int request_equal(const duck_rcc_request *left, const duck_rcc_request *right)
{
    size_t index;
    if (!text_equal(left->request_id, right->request_id) ||
        !text_equal(left->feature_id, right->feature_id) ||
        !text_equal(left->target_device_id, right->target_device_id) ||
        left->target_device_generation != right->target_device_generation ||
        !text_equal(left->contract_version, right->contract_version) ||
        left->target_layer != right->target_layer ||
        left->budget.max_memory_bytes != right->budget.max_memory_bytes ||
        left->budget.max_cpu_ms != right->budget.max_cpu_ms ||
        left->budget.deadline_ms != right->budget.deadline_ms ||
        left->budget.max_output_bytes != right->budget.max_output_bytes ||
        left->required_capability_count != right->required_capability_count) {
        return 0;
    }
    for (index = 0u; index < left->required_capability_count; ++index) {
        if (!text_equal(left->required_capabilities[index],
                        right->required_capabilities[index])) return 0;
    }
    return 1;
}

static duck_rcc_task *find_task(duck_rcc_runtime *runtime, uint64_t task_id)
{
    size_t index;
    for (index = 0u; index < runtime->task_count; ++index) {
        if (runtime->tasks[index].task_id == task_id) return &runtime->tasks[index];
    }
    return NULL;
}


static int terminal_state(duck_rcc_task_state state)
{
    return state == DUCK_RCC_TASK_REUSED || state == DUCK_RCC_TASK_ACTIVE ||
           state == DUCK_RCC_TASK_BLOCKED || state == DUCK_RCC_TASK_CANCELLED ||
           state == DUCK_RCC_TASK_ROLLED_BACK;
}

static int transition_allowed(duck_rcc_task_state current, duck_rcc_task_state next)
{
    switch (current) {
    case DUCK_RCC_TASK_REQUESTED:
        return next == DUCK_RCC_TASK_RESOLVING || next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_RESOLVING:
        return next == DUCK_RCC_TASK_REUSED || next == DUCK_RCC_TASK_CONTRACTING ||
               next == DUCK_RCC_TASK_GENERATING || next == DUCK_RCC_TASK_BLOCKED ||
               next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_CONTRACTING:
        return next == DUCK_RCC_TASK_GENERATING ||
               next == DUCK_RCC_TASK_AWAITING_CLARIFICATION ||
               next == DUCK_RCC_TASK_BLOCKED || next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_AWAITING_CLARIFICATION:
        return next == DUCK_RCC_TASK_CONTRACTING || next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_GENERATING:
        return next == DUCK_RCC_TASK_BUILDING || next == DUCK_RCC_TASK_BLOCKED ||
               next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_BUILDING:
        return next == DUCK_RCC_TASK_VERIFYING || next == DUCK_RCC_TASK_BLOCKED ||
               next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_VERIFYING:
        return next == DUCK_RCC_TASK_AWAITING_APPROVAL ||
               next == DUCK_RCC_TASK_BLOCKED || next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_AWAITING_APPROVAL:
        return next == DUCK_RCC_TASK_STAGING || next == DUCK_RCC_TASK_CANCELLED;
    case DUCK_RCC_TASK_STAGING:
        return next == DUCK_RCC_TASK_ACTIVE || next == DUCK_RCC_TASK_ROLLED_BACK;
    case DUCK_RCC_TASK_ACTIVE:
        return next == DUCK_RCC_TASK_ROLLED_BACK;
    case DUCK_RCC_TASK_REUSED:
    case DUCK_RCC_TASK_BLOCKED:
    case DUCK_RCC_TASK_CANCELLED:
    case DUCK_RCC_TASK_ROLLED_BACK:
    case DUCK_RCC_TASK_INVALID:
        return 0;
    }
    return 0;
}

static uint64_t last_audit_tick(const duck_rcc_runtime *runtime)
{
    if (runtime == NULL || runtime->journal.count == 0u) return 0u;
    return runtime->journal.records[runtime->journal.count - 1u].event.monotonic_ticks;
}

static duck_rcc_status append_audit(
    duck_rcc_runtime *runtime,
    uint64_t now_ticks,
    uint16_t code,
    uint8_t severity,
    const char *message
)
{
    dak_event_input event;
    memset(&event, 0, sizeof(event));
    event.monotonic_ticks = now_ticks;
    event.subsystem = DUCK_RCC_SUBSYSTEM_ID;
    event.code = code == 0u ? 1u : code;
    event.severity = severity;
    if (message == NULL || message[0] == '\0') {
        (void)snprintf(event.message, sizeof(event.message), "%s", "rcc.event");
    } else {
        (void)snprintf(event.message, sizeof(event.message), "%s", message);
    }
    const dak_event_journal_status status =
        dak_event_journal_append(&runtime->journal, &event, NULL);
    if (status == DAK_EVENT_JOURNAL_OK) return DUCK_RCC_OK;
    if (status == DAK_EVENT_JOURNAL_FULL) return DUCK_RCC_AUDIT_FULL;
    return DUCK_RCC_INVALID_ARGUMENT;
}

static size_t find_device_index(const duck_rcc_runtime *runtime, const char *instance_id)
{
    size_t index;
    for (index = 0u; index < runtime->device_count; ++index) {
        if (strcmp(runtime->devices[index].instance_id, instance_id) == 0) return index;
    }
    return DUCK_RCC_MAX_DEVICES;
}

static int device_valid(const duck_rcc_device *device)
{
    size_t index;
    size_t other;
    if (device == NULL ||
        !text_valid(device->instance_id, sizeof(device->instance_id), 0) ||
        !text_valid(device->display_name, sizeof(device->display_name), 0) ||
        !text_valid(device->provider_id, sizeof(device->provider_id), 0) ||
        device->device_class <= DUCK_RCC_CLASS_UNKNOWN ||
        device->device_class > DUCK_RCC_CLASS_APPLICATION_SERVICE ||
        device->state < DUCK_RCC_DEVICE_DISCOVERED ||
        device->state > DUCK_RCC_DEVICE_OFFLINE ||
        device->generation == 0u || device->revision == 0u ||
        device->operation_count > DUCK_RCC_MAX_DEVICE_OPERATIONS) return 0;
    for (index = 0u; index < device->operation_count; ++index) {
        if (!text_valid(device->operations[index], DUCK_RCC_OPERATION_CAP, 0) ||
            strchr(device->operations[index], '*') != NULL) return 0;
        for (other = index + 1u; other < device->operation_count; ++other) {
            if (strcmp(device->operations[index], device->operations[other]) == 0) return 0;
        }
    }
    return 1;
}

static int inventory_snapshot_equal(
    const duck_rcc_runtime *runtime,
    const duck_rcc_device *devices,
    size_t device_count
)
{
    size_t index;
    size_t operation;
    if (runtime->device_count != device_count) return 0;
    for (index = 0u; index < device_count; ++index) {
        const size_t previous = find_device_index(runtime, devices[index].instance_id);
        const duck_rcc_device *left;
        const duck_rcc_device *right = &devices[index];
        if (previous == DUCK_RCC_MAX_DEVICES) return 0;
        left = &runtime->devices[previous];
        if (strcmp(left->instance_id, right->instance_id) != 0 ||
            strcmp(left->display_name, right->display_name) != 0 ||
            strcmp(left->provider_id, right->provider_id) != 0 ||
            left->device_class != right->device_class ||
            left->state != right->state ||
            left->generation != right->generation ||
            left->operation_count != right->operation_count) return 0;
        for (operation = 0u; operation < right->operation_count; ++operation) {
            if (strcmp(left->operations[operation], right->operations[operation]) != 0)
                return 0;
        }
    }
    return 1;
}

static size_t find_module_index(const duck_rcc_runtime *runtime, const char *feature_id)
{
    size_t index;
    for (index = 0u; index < DUCK_RCC_MAX_MODULES; ++index) {
        if (runtime->modules[index].occupied != 0u &&
            strcmp(runtime->modules[index].feature_id, feature_id) == 0) return index;
    }
    return DUCK_RCC_MAX_MODULES;
}

static size_t find_free_module_index(const duck_rcc_runtime *runtime)
{
    size_t index;
    for (index = 0u; index < DUCK_RCC_MAX_MODULES; ++index) {
        if (runtime->modules[index].occupied == 0u) return index;
    }
    return DUCK_RCC_MAX_MODULES;
}

static int receipt_valid(const duck_rcc_module_receipt *receipt)
{
    return receipt != NULL &&
        text_valid(receipt->feature_id, sizeof(receipt->feature_id), 0) &&
        text_valid(receipt->module_id, sizeof(receipt->module_id), 0) &&
        strcmp(receipt->abi_version, "DABI64/v1") == 0 &&
        digest_valid(receipt->artifact_digest) &&
        text_valid(receipt->backend_id, sizeof(receipt->backend_id), 0) &&
        text_valid(receipt->sandbox_profile_id, sizeof(receipt->sandbox_profile_id), 0) &&
        receipt->module_handle != 0u && receipt->new_generation != 0u &&
        receipt->userland_only == 1u &&
        receipt->contract_verified == 1u &&
        receipt->provenance_verified == 1u &&
        receipt->sandbox_verified == 1u &&
        receipt->network_disabled == 1u &&
        receipt->tests_passed == 1u &&
        receipt->capability_grants_verified == 1u &&
        receipt->user_approved == 1u &&
        receipt->rollback_ready == 1u;
}

duck_rcc_status duck_rcc_runtime_init(duck_rcc_runtime *runtime)
{
    dak_event_journal_status status;
    if (runtime == NULL) return DUCK_RCC_INVALID_ARGUMENT;
    memset(runtime, 0, sizeof(*runtime));
    atomic_flag_clear_explicit(&runtime->lock, memory_order_release);
    runtime->next_task_id = 1u;
    runtime->next_task_generation = 1u;
    status = dak_event_journal_init(
        &runtime->journal,
        runtime->journal_storage,
        DUCK_RCC_JOURNAL_RECORDS);
    return status == DAK_EVENT_JOURNAL_OK ? DUCK_RCC_OK : DUCK_RCC_INVALID_ARGUMENT;
}

duck_rcc_status duck_rcc_runtime_set_receipt_verifier(
    duck_rcc_runtime *runtime,
    duck_rcc_module_receipt_verifier verifier,
    void *context
)
{
    if (runtime == NULL || verifier == NULL) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    if (runtime->receipt_verifier != NULL ||
        runtime->task_count != 0u || runtime->module_count != 0u) {
        rcc_unlock(runtime);
        return DUCK_RCC_CONFLICT;
    }
    runtime->receipt_verifier = verifier;
    runtime->receipt_verifier_context = context;
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_submit(
    duck_rcc_runtime *runtime,
    const duck_rcc_request *request,
    uint64_t now_ticks,
    uint64_t *task_id,
    uint64_t *task_generation
)
{
    size_t index;
    duck_rcc_task *task;
    duck_rcc_status audit_status;
    char message[DAK_EVENT_MESSAGE_CAPACITY];
    if (task_id != NULL) *task_id = 0u;
    if (task_generation != NULL) *task_generation = 0u;
    if (runtime == NULL || task_id == NULL || task_generation == NULL) {
        return DUCK_RCC_INVALID_ARGUMENT;
    }
    if (!request_valid(request)) return DUCK_RCC_INVALID_REQUEST;
    if (now_ticks > UINT64_MAX - request->budget.deadline_ms) {
        return DUCK_RCC_INVALID_REQUEST;
    }

    rcc_lock(runtime);
    for (index = 0u; index < runtime->task_count; ++index) {
        task = &runtime->tasks[index];
        if (strcmp(task->request.request_id, request->request_id) == 0) {
            if (!request_equal(&task->request, request)) {
                rcc_unlock(runtime);
                return DUCK_RCC_CONFLICT;
            }
            *task_id = task->task_id;
            *task_generation = task->generation;
            rcc_unlock(runtime);
            return DUCK_RCC_EXISTING_REQUEST;
        }
    }
    if (runtime->task_count >= DUCK_RCC_MAX_TASKS) {
        rcc_unlock(runtime);
        return DUCK_RCC_CAPACITY;
    }
    if (runtime->next_task_id == 0u || runtime->next_task_id == UINT64_MAX ||
        runtime->next_task_generation == 0u ||
        runtime->next_task_generation == UINT64_MAX) {
        rcc_unlock(runtime);
        return DUCK_RCC_GENERATION_EXHAUSTED;
    }

    (void)snprintf(message, sizeof(message), "rcc.requested:%llu",
                   (unsigned long long)runtime->next_task_id);
    audit_status = append_audit(runtime, now_ticks, (uint16_t)DUCK_RCC_TASK_REQUESTED,
                                DAK_EVENT_INFO, message);
    if (audit_status != DUCK_RCC_OK) {
        rcc_unlock(runtime);
        return audit_status;
    }

    task = &runtime->tasks[runtime->task_count++];
    memset(task, 0, sizeof(*task));
    task->task_id = runtime->next_task_id++;
    task->generation = runtime->next_task_generation++;
    task->created_ticks = now_ticks;
    task->updated_ticks = now_ticks;
    task->deadline_ticks = now_ticks + request->budget.deadline_ms;
    task->state = DUCK_RCC_TASK_REQUESTED;
    task->last_status = DUCK_RCC_OK;
    task->request = *request;
    *task_id = task->task_id;
    *task_generation = task->generation;
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_transition(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    uint64_t task_generation,
    duck_rcc_task_state expected_state,
    duck_rcc_task_state next_state,
    uint64_t now_ticks,
    duck_rcc_status reason
)
{
    duck_rcc_task *task;
    duck_rcc_status audit_status;
    uint8_t severity = DAK_EVENT_INFO;
    char message[DAK_EVENT_MESSAGE_CAPACITY];
    if (runtime == NULL || task_id == 0u || task_generation == 0u ||
        expected_state <= DUCK_RCC_TASK_INVALID ||
        next_state <= DUCK_RCC_TASK_INVALID) return DUCK_RCC_INVALID_ARGUMENT;

    rcc_lock(runtime);
    task = find_task(runtime, task_id);
    if (task == NULL) {
        rcc_unlock(runtime);
        return DUCK_RCC_NOT_FOUND;
    }
    if (task->generation != task_generation) {
        rcc_unlock(runtime);
        return DUCK_RCC_STALE_GENERATION;
    }
    if (task->state != expected_state) {
        rcc_unlock(runtime);
        return DUCK_RCC_CONFLICT;
    }
    if (!transition_allowed(expected_state, next_state)) {
        rcc_unlock(runtime);
        return DUCK_RCC_INVALID_TRANSITION;
    }
    if (now_ticks < task->updated_ticks ||
        (now_ticks > task->deadline_ticks &&
         next_state != DUCK_RCC_TASK_BLOCKED &&
         next_state != DUCK_RCC_TASK_CANCELLED &&
         next_state != DUCK_RCC_TASK_ROLLED_BACK)) {
        rcc_unlock(runtime);
        return DUCK_RCC_INVALID_STATE;
    }

    if (next_state == DUCK_RCC_TASK_BLOCKED ||
        next_state == DUCK_RCC_TASK_ROLLED_BACK) severity = DAK_EVENT_WARNING;
    if (reason != DUCK_RCC_OK) severity = DAK_EVENT_ERROR;
    (void)snprintf(message, sizeof(message), "rcc.task:%llu:%s",
                   (unsigned long long)task_id,
                   duck_rcc_task_state_name(next_state));
    audit_status = append_audit(runtime, now_ticks, (uint16_t)next_state, severity, message);
    if (audit_status != DUCK_RCC_OK) {
        rcc_unlock(runtime);
        return audit_status;
    }
    task->state = next_state;
    task->updated_ticks = now_ticks;
    task->last_status = reason;
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_cancel(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    uint64_t task_generation,
    uint64_t now_ticks
)
{
    duck_rcc_task snapshot;
    duck_rcc_status status = duck_rcc_task_get(runtime, task_id, &snapshot);
    if (status != DUCK_RCC_OK) return status;
    if (snapshot.generation != task_generation) return DUCK_RCC_STALE_GENERATION;
    return duck_rcc_transition(runtime, task_id, task_generation, snapshot.state,
                               DUCK_RCC_TASK_CANCELLED, now_ticks, DUCK_RCC_OK);
}

duck_rcc_status duck_rcc_task_get(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    duck_rcc_task *task_out
)
{
    duck_rcc_task *task;
    if (runtime == NULL || task_out == NULL || task_id == 0u) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    task = find_task(runtime, task_id);
    if (task == NULL) {
        rcc_unlock(runtime);
        return DUCK_RCC_NOT_FOUND;
    }
    *task_out = *task;
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

size_t duck_rcc_task_list(
    duck_rcc_runtime *runtime,
    duck_rcc_task *tasks_out,
    size_t capacity
)
{
    size_t amount;
    if (runtime == NULL || tasks_out == NULL || capacity == 0u) return 0u;
    rcc_lock(runtime);
    amount = runtime->task_count < capacity ? runtime->task_count : capacity;
    if (amount != 0u) memcpy(tasks_out, runtime->tasks, amount * sizeof(*tasks_out));
    rcc_unlock(runtime);
    return amount;
}

duck_rcc_status duck_rcc_task_forget(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    uint64_t task_generation
)
{
    size_t index;
    duck_rcc_status audit_status;
    char message[DAK_EVENT_MESSAGE_CAPACITY];
    if (runtime == NULL || task_id == 0u || task_generation == 0u) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    for (index = 0u; index < runtime->task_count; ++index) {
        duck_rcc_task *task = &runtime->tasks[index];
        if (task->task_id != task_id) continue;
        if (task->generation != task_generation) {
            rcc_unlock(runtime);
            return DUCK_RCC_STALE_GENERATION;
        }
        if (!terminal_state(task->state)) {
            rcc_unlock(runtime);
            return DUCK_RCC_INVALID_STATE;
        }
        (void)snprintf(message, sizeof(message), "rcc.task.forgotten:%llu",
                       (unsigned long long)task_id);
        audit_status = append_audit(runtime, last_audit_tick(runtime),
                                    0x0201u, DAK_EVENT_INFO, message);
        if (audit_status != DUCK_RCC_OK) {
            rcc_unlock(runtime);
            return audit_status;
        }
        if (index + 1u < runtime->task_count) {
            memmove(&runtime->tasks[index], &runtime->tasks[index + 1u],
                    (runtime->task_count - index - 1u) * sizeof(runtime->tasks[0]));
        }
        --runtime->task_count;
        memset(&runtime->tasks[runtime->task_count], 0, sizeof(runtime->tasks[0]));
        rcc_unlock(runtime);
        return DUCK_RCC_OK;
    }
    rcc_unlock(runtime);
    return DUCK_RCC_NOT_FOUND;
}

duck_rcc_status duck_rcc_inventory_replace(
    duck_rcc_runtime *runtime,
    const duck_rcc_device *devices,
    size_t device_count,
    uint64_t expected_revision,
    uint64_t *new_revision
)
{
    size_t index;
    size_t other;
    duck_rcc_status audit_status;
    if (new_revision != NULL) *new_revision = 0u;
    if (runtime == NULL || new_revision == NULL ||
        (device_count != 0u && devices == NULL) ||
        device_count > DUCK_RCC_MAX_DEVICES) return DUCK_RCC_INVALID_ARGUMENT;
    for (index = 0u; index < device_count; ++index) {
        if (!device_valid(&devices[index])) return DUCK_RCC_INVALID_ARGUMENT;
        for (other = index + 1u; other < device_count; ++other) {
            if (strcmp(devices[index].instance_id, devices[other].instance_id) == 0)
                return DUCK_RCC_CONFLICT;
        }
    }

    rcc_lock(runtime);
    if (runtime->inventory_revision != expected_revision) {
        rcc_unlock(runtime);
        return DUCK_RCC_STALE_GENERATION;
    }
    if (inventory_snapshot_equal(runtime, devices, device_count)) {
        *new_revision = runtime->inventory_revision;
        rcc_unlock(runtime);
        return DUCK_RCC_OK;
    }
    if (runtime->inventory_revision == UINT64_MAX) {
        rcc_unlock(runtime);
        return DUCK_RCC_GENERATION_EXHAUSTED;
    }
    for (index = 0u; index < device_count; ++index) {
        const size_t previous_index = find_device_index(runtime, devices[index].instance_id);
        if (previous_index != DUCK_RCC_MAX_DEVICES &&
            devices[index].generation < runtime->devices[previous_index].generation) {
            rcc_unlock(runtime);
            return DUCK_RCC_STALE_GENERATION;
        }
    }
    audit_status = append_audit(runtime, last_audit_tick(runtime),
                                0x0301u, DAK_EVENT_INFO, "rcc.inventory.snapshot");
    if (audit_status != DUCK_RCC_OK) {
        rcc_unlock(runtime);
        return audit_status;
    }
    if (device_count != 0u) {
        memcpy(runtime->devices, devices, device_count * sizeof(*devices));
    }
    if (device_count < runtime->device_count) {
        memset(&runtime->devices[device_count], 0,
               (runtime->device_count - device_count) * sizeof(runtime->devices[0]));
    }
    runtime->device_count = device_count;
    ++runtime->inventory_revision;
    *new_revision = runtime->inventory_revision;
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_inventory_device_get(
    duck_rcc_runtime *runtime,
    const char *instance_id,
    duck_rcc_device *device_out
)
{
    size_t index;
    if (runtime == NULL || device_out == NULL ||
        !text_valid(instance_id, DUCK_RCC_DEVICE_ID_CAP, 0)) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    index = find_device_index(runtime, instance_id);
    if (index == DUCK_RCC_MAX_DEVICES) {
        rcc_unlock(runtime);
        return DUCK_RCC_NOT_FOUND;
    }
    *device_out = runtime->devices[index];
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

size_t duck_rcc_inventory_list(
    duck_rcc_runtime *runtime,
    duck_rcc_device *devices_out,
    size_t capacity
)
{
    size_t amount;
    if (runtime == NULL || devices_out == NULL || capacity == 0u) return 0u;
    rcc_lock(runtime);
    amount = runtime->device_count < capacity ? runtime->device_count : capacity;
    if (amount != 0u) memcpy(devices_out, runtime->devices, amount * sizeof(*devices_out));
    rcc_unlock(runtime);
    return amount;
}

int duck_rcc_inventory_supports(
    duck_rcc_runtime *runtime,
    const char *instance_id,
    uint64_t device_generation,
    const char *operation_id
)
{
    size_t index;
    size_t operation;
    int found = 0;
    if (runtime == NULL || device_generation == 0u ||
        !text_valid(instance_id, DUCK_RCC_DEVICE_ID_CAP, 0) ||
        !text_valid(operation_id, DUCK_RCC_OPERATION_CAP, 0)) return 0;
    rcc_lock(runtime);
    index = find_device_index(runtime, instance_id);
    if (index != DUCK_RCC_MAX_DEVICES) {
        const duck_rcc_device *device = &runtime->devices[index];
        if (device->generation == device_generation &&
            device->state == DUCK_RCC_DEVICE_BOUND) {
            for (operation = 0u; operation < device->operation_count; ++operation) {
                if (strcmp(device->operations[operation], operation_id) == 0) {
                    found = 1;
                    break;
                }
            }
        }
    }
    rcc_unlock(runtime);
    return found;
}

duck_rcc_status duck_rcc_module_activate(
    duck_rcc_runtime *runtime,
    const duck_rcc_module_receipt *receipt,
    uint64_t expected_active_generation,
    uint64_t now_ticks,
    uint64_t *retired_previous_handle
)
{
    size_t index;
    duck_rcc_module_slot *slot;
    duck_rcc_status audit_status;
    duck_rcc_module_receipt_verifier verifier;
    void *verifier_context;
    duck_rcc_module_receipt receipt_copy;
    if (retired_previous_handle != NULL) *retired_previous_handle = 0u;
    if (runtime == NULL || retired_previous_handle == NULL || receipt == NULL)
        return DUCK_RCC_INVALID_ARGUMENT;

    receipt_copy = *receipt;
    rcc_lock(runtime);
    verifier = runtime->receipt_verifier;
    verifier_context = runtime->receipt_verifier_context;
    rcc_unlock(runtime);
    if (!receipt_valid(&receipt_copy) || verifier == NULL ||
        verifier(&receipt_copy, verifier_context) != 1) return DUCK_RCC_MODULE_NOT_VERIFIED;

    rcc_lock(runtime);
    index = find_module_index(runtime, receipt_copy.feature_id);
    if (index == DUCK_RCC_MAX_MODULES) {
        if (expected_active_generation != 0u) {
            rcc_unlock(runtime);
            return DUCK_RCC_STALE_GENERATION;
        }
        index = find_free_module_index(runtime);
        if (index == DUCK_RCC_MAX_MODULES) {
            rcc_unlock(runtime);
            return DUCK_RCC_CAPACITY;
        }
    }
    slot = &runtime->modules[index];
    if (slot->occupied != 0u) {
        if (slot->active_generation != expected_active_generation ||
            receipt_copy.new_generation <= slot->active_generation) {
            rcc_unlock(runtime);
            return DUCK_RCC_STALE_GENERATION;
        }
        if (slot->previous_handle != 0u && slot->previous_leases != 0u) {
            rcc_unlock(runtime);
            return DUCK_RCC_MODULE_BUSY;
        }
    } else if (receipt_copy.new_generation <= expected_active_generation) {
        rcc_unlock(runtime);
        return DUCK_RCC_STALE_GENERATION;
    }

    audit_status = append_audit(runtime, now_ticks, 0x0401u, DAK_EVENT_INFO,
                                "rcc.module.generation.activate");
    if (audit_status != DUCK_RCC_OK) {
        rcc_unlock(runtime);
        return audit_status;
    }
    if (slot->occupied == 0u) {
        memset(slot, 0, sizeof(*slot));
        slot->occupied = 1u;
        (void)snprintf(slot->feature_id, sizeof(slot->feature_id), "%s", receipt_copy.feature_id);
        ++runtime->module_count;
    } else {
        *retired_previous_handle = slot->previous_handle;
        slot->previous_handle = slot->active_handle;
        slot->previous_generation = slot->active_generation;
        slot->previous_leases = slot->active_leases;
        (void)snprintf(slot->previous_module_id, sizeof(slot->previous_module_id), "%s",
                       slot->active_module_id);
        (void)snprintf(slot->previous_digest, sizeof(slot->previous_digest), "%s",
                       slot->active_digest);
    }
    slot->active_handle = receipt_copy.module_handle;
    slot->active_generation = receipt_copy.new_generation;
    slot->active_leases = 0u;
    (void)snprintf(slot->active_module_id, sizeof(slot->active_module_id), "%s",
                   receipt_copy.module_id);
    (void)snprintf(slot->active_digest, sizeof(slot->active_digest), "%s",
                   receipt_copy.artifact_digest);
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_module_acquire(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t *module_handle,
    uint64_t *module_generation
)
{
    size_t index;
    duck_rcc_module_slot *slot;
    if (module_handle != NULL) *module_handle = 0u;
    if (module_generation != NULL) *module_generation = 0u;
    if (runtime == NULL || module_handle == NULL || module_generation == NULL ||
        !text_valid(feature_id, DUCK_RCC_FEATURE_ID_CAP, 0)) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    index = find_module_index(runtime, feature_id);
    if (index == DUCK_RCC_MAX_MODULES) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_NOT_FOUND;
    }
    slot = &runtime->modules[index];
    if (slot->active_handle == 0u || slot->active_leases == UINT32_MAX) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_BUSY;
    }
    ++slot->active_leases;
    *module_handle = slot->active_handle;
    *module_generation = slot->active_generation;
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_module_release(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t module_generation
)
{
    size_t index;
    duck_rcc_module_slot *slot;
    if (runtime == NULL || module_generation == 0u ||
        !text_valid(feature_id, DUCK_RCC_FEATURE_ID_CAP, 0)) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    index = find_module_index(runtime, feature_id);
    if (index == DUCK_RCC_MAX_MODULES) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_NOT_FOUND;
    }
    slot = &runtime->modules[index];
    if (slot->active_generation == module_generation && slot->active_leases != 0u) {
        --slot->active_leases;
        rcc_unlock(runtime);
        return DUCK_RCC_OK;
    }
    if (slot->previous_generation == module_generation && slot->previous_leases != 0u) {
        --slot->previous_leases;
        rcc_unlock(runtime);
        return DUCK_RCC_OK;
    }
    rcc_unlock(runtime);
    return DUCK_RCC_CONFLICT;
}

duck_rcc_status duck_rcc_module_retire_previous(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t *retired_handle
)
{
    size_t index;
    duck_rcc_module_slot *slot;
    if (retired_handle != NULL) *retired_handle = 0u;
    if (runtime == NULL || retired_handle == NULL ||
        !text_valid(feature_id, DUCK_RCC_FEATURE_ID_CAP, 0)) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    index = find_module_index(runtime, feature_id);
    if (index == DUCK_RCC_MAX_MODULES) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_NOT_FOUND;
    }
    slot = &runtime->modules[index];
    if (slot->previous_handle == 0u) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_NOT_FOUND;
    }
    if (slot->previous_leases != 0u) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_BUSY;
    }
    if (append_audit(runtime, last_audit_tick(runtime), 0x0403u,
                     DAK_EVENT_INFO, "rcc.module.generation.retire") != DUCK_RCC_OK) {
        rcc_unlock(runtime);
        return DUCK_RCC_AUDIT_FULL;
    }
    *retired_handle = slot->previous_handle;
    slot->previous_handle = 0u;
    slot->previous_generation = 0u;
    slot->previous_leases = 0u;
    slot->previous_module_id[0] = '\0';
    slot->previous_digest[0] = '\0';
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_status duck_rcc_module_rollback(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t expected_active_generation,
    uint64_t now_ticks,
    uint64_t *failed_handle
)
{
    size_t index;
    duck_rcc_module_slot *slot;
    duck_rcc_status audit_status;
    uint64_t handle;
    uint64_t generation;
    uint32_t leases;
    char module_id[DUCK_RCC_MODULE_ID_CAP];
    char digest[DUCK_RCC_DIGEST_CAP];
    if (failed_handle != NULL) *failed_handle = 0u;
    if (runtime == NULL || failed_handle == NULL ||
        !text_valid(feature_id, DUCK_RCC_FEATURE_ID_CAP, 0) ||
        expected_active_generation == 0u) return DUCK_RCC_INVALID_ARGUMENT;
    rcc_lock(runtime);
    index = find_module_index(runtime, feature_id);
    if (index == DUCK_RCC_MAX_MODULES) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_NOT_FOUND;
    }
    slot = &runtime->modules[index];
    if (slot->active_generation != expected_active_generation) {
        rcc_unlock(runtime);
        return DUCK_RCC_STALE_GENERATION;
    }
    if (slot->previous_handle == 0u) {
        rcc_unlock(runtime);
        return DUCK_RCC_MODULE_NOT_FOUND;
    }
    audit_status = append_audit(runtime, now_ticks, 0x0402u, DAK_EVENT_WARNING,
                                "rcc.module.generation.rollback");
    if (audit_status != DUCK_RCC_OK) {
        rcc_unlock(runtime);
        return audit_status;
    }
    handle = slot->active_handle;
    generation = slot->active_generation;
    leases = slot->active_leases;
    (void)snprintf(module_id, sizeof(module_id), "%s", slot->active_module_id);
    (void)snprintf(digest, sizeof(digest), "%s", slot->active_digest);

    *failed_handle = handle;
    slot->active_handle = slot->previous_handle;
    slot->active_generation = slot->previous_generation;
    slot->active_leases = slot->previous_leases;
    (void)snprintf(slot->active_module_id, sizeof(slot->active_module_id), "%s",
                   slot->previous_module_id);
    (void)snprintf(slot->active_digest, sizeof(slot->active_digest), "%s",
                   slot->previous_digest);
    slot->previous_handle = handle;
    slot->previous_generation = generation;
    slot->previous_leases = leases;
    (void)snprintf(slot->previous_module_id, sizeof(slot->previous_module_id), "%s", module_id);
    (void)snprintf(slot->previous_digest, sizeof(slot->previous_digest), "%s", digest);
    rcc_unlock(runtime);
    return DUCK_RCC_OK;
}

duck_rcc_task_state duck_rcc_next_state(
    duck_rcc_task_state current_state,
    const char *event_name
)
{
    if (event_name == NULL) return DUCK_RCC_TASK_INVALID;
    if (current_state == DUCK_RCC_TASK_REQUESTED && strcmp(event_name, "resolve") == 0)
        return DUCK_RCC_TASK_RESOLVING;
    if (current_state == DUCK_RCC_TASK_REQUESTED && strcmp(event_name, "cancel") == 0)
        return DUCK_RCC_TASK_CANCELLED;
    if (current_state == DUCK_RCC_TASK_RESOLVING && strcmp(event_name, "reuse") == 0)
        return DUCK_RCC_TASK_REUSED;
    if (current_state == DUCK_RCC_TASK_RESOLVING && strcmp(event_name, "contract") == 0)
        return DUCK_RCC_TASK_CONTRACTING;
    if (current_state == DUCK_RCC_TASK_RESOLVING && strcmp(event_name, "generate") == 0)
        return DUCK_RCC_TASK_GENERATING;
    if (current_state == DUCK_RCC_TASK_RESOLVING && strcmp(event_name, "block") == 0)
        return DUCK_RCC_TASK_BLOCKED;
    if (current_state == DUCK_RCC_TASK_CONTRACTING && strcmp(event_name, "contract-ready") == 0)
        return DUCK_RCC_TASK_GENERATING;
    if (current_state == DUCK_RCC_TASK_CONTRACTING && strcmp(event_name, "needs-clarification") == 0)
        return DUCK_RCC_TASK_AWAITING_CLARIFICATION;
    if (current_state == DUCK_RCC_TASK_AWAITING_CLARIFICATION && strcmp(event_name, "evidence") == 0)
        return DUCK_RCC_TASK_CONTRACTING;
    if (current_state == DUCK_RCC_TASK_GENERATING && strcmp(event_name, "build") == 0)
        return DUCK_RCC_TASK_BUILDING;
    if (current_state == DUCK_RCC_TASK_BUILDING && strcmp(event_name, "verify") == 0)
        return DUCK_RCC_TASK_VERIFYING;
    if (current_state == DUCK_RCC_TASK_VERIFYING && strcmp(event_name, "checks-passed") == 0)
        return DUCK_RCC_TASK_AWAITING_APPROVAL;
    if (current_state == DUCK_RCC_TASK_AWAITING_APPROVAL && strcmp(event_name, "approve") == 0)
        return DUCK_RCC_TASK_STAGING;
    if (current_state == DUCK_RCC_TASK_STAGING && strcmp(event_name, "commit") == 0)
        return DUCK_RCC_TASK_ACTIVE;
    if (current_state == DUCK_RCC_TASK_STAGING && strcmp(event_name, "commit-failed") == 0)
        return DUCK_RCC_TASK_ROLLED_BACK;
    if (current_state == DUCK_RCC_TASK_ACTIVE && strcmp(event_name, "revoke") == 0)
        return DUCK_RCC_TASK_ROLLED_BACK;
    return DUCK_RCC_TASK_INVALID;
}

const char *duck_rcc_status_name(duck_rcc_status status)
{
    switch (status) {
    case DUCK_RCC_OK: return "ok";
    case DUCK_RCC_EXISTING_REQUEST: return "existing_request";
    case DUCK_RCC_INVALID_ARGUMENT: return "invalid_argument";
    case DUCK_RCC_INVALID_REQUEST: return "invalid_request";
    case DUCK_RCC_INVALID_STATE: return "invalid_state";
    case DUCK_RCC_INVALID_TRANSITION: return "invalid_transition";
    case DUCK_RCC_NOT_FOUND: return "not_found";
    case DUCK_RCC_CONFLICT: return "conflict";
    case DUCK_RCC_CAPACITY: return "capacity";
    case DUCK_RCC_STALE_GENERATION: return "stale_generation";
    case DUCK_RCC_AUDIT_FULL: return "audit_full";
    case DUCK_RCC_DEVICE_UNAVAILABLE: return "device_unavailable";
    case DUCK_RCC_OPERATION_UNAVAILABLE: return "operation_unavailable";
    case DUCK_RCC_MODULE_NOT_VERIFIED: return "module_not_verified";
    case DUCK_RCC_MODULE_BUSY: return "module_busy";
    case DUCK_RCC_MODULE_NOT_FOUND: return "module_not_found";
    case DUCK_RCC_GENERATION_EXHAUSTED: return "generation_exhausted";
    }
    return "unknown";
}

const char *duck_rcc_task_state_name(duck_rcc_task_state state)
{
    switch (state) {
    case DUCK_RCC_TASK_REQUESTED: return "requested";
    case DUCK_RCC_TASK_RESOLVING: return "resolving";
    case DUCK_RCC_TASK_REUSED: return "reused";
    case DUCK_RCC_TASK_CONTRACTING: return "contracting";
    case DUCK_RCC_TASK_AWAITING_CLARIFICATION: return "awaiting_clarification";
    case DUCK_RCC_TASK_GENERATING: return "generating";
    case DUCK_RCC_TASK_BUILDING: return "building";
    case DUCK_RCC_TASK_VERIFYING: return "verifying";
    case DUCK_RCC_TASK_AWAITING_APPROVAL: return "awaiting_approval";
    case DUCK_RCC_TASK_STAGING: return "staging";
    case DUCK_RCC_TASK_ACTIVE: return "active";
    case DUCK_RCC_TASK_BLOCKED: return "blocked";
    case DUCK_RCC_TASK_CANCELLED: return "cancelled";
    case DUCK_RCC_TASK_ROLLED_BACK: return "rolled_back";
    case DUCK_RCC_TASK_INVALID: return "invalid";
    }
    return "unknown";
}
