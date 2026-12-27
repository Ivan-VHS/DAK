#include "workframe.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define KIND(name, label_text, role_text) \
    { "workframe." name ".v1", label_text, role_text }

static const pl_workframe_kind kinds[] = {
    KIND("frame", u8"\u0444\u0440\u0435\u0439\u043c", "frame"),
    KIND("frame-package", u8"\u0444\u0440\u0435\u0439\u043c\u043f\u0430\u043a\u0435\u0442", "package"),
    KIND("framework-environment", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u0441\u0440\u0435\u0434\u0430", "environment"),
    KIND("work", u8"\u0432\u043e\u0440\u043a", "work"),
    KIND("frame-contour", u8"\u0444\u0440\u0435\u0439\u043c\u043a\u043e\u043d\u0442\u0443\u0440", "boundary"),
    KIND("workframe-core", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u044f\u0434\u0440\u043e", "core"),
    KIND("framework", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a", "framework"),
    KIND("frame-structure", u8"\u0444\u0440\u0435\u0439\u043c\u0441\u0442\u0440\u0443\u043a\u0442\u0443\u0440\u0430", "structure"),
    KIND("workframe-mesh", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0441\u0435\u0442\u043a\u0430", "mesh"),
    KIND("workframe", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c", "instance"),
    KIND("workline", u8"\u0432\u043e\u0440\u043a\u043b\u0430\u0439\u043d", "line"),
    KIND("workframe-stream", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u043f\u043e\u0442\u043e\u043a", "stream"),
    KIND("mega-frame", u8"\u043c\u0435\u0433\u0430\u0444\u0440\u0435\u0439\u043c", "composite"),
    KIND("work-stream", u8"\u0432\u043e\u0440\u043a\u043f\u043e\u0442\u043e\u043a", "demand-stream"),
    KIND("workframe-chain", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0446\u0435\u043f\u044c", "chain"),
    KIND("multi-frame", u8"\u043c\u0443\u043b\u044c\u0442\u0438\u0444\u0440\u0435\u0439\u043c", "multiplex"),
    KIND("work-chain", u8"\u0432\u043e\u0440\u043a\u0446\u0435\u043f\u044c", "dependency-chain"),
    KIND("workframe-layer", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0441\u043b\u043e\u0439", "layer"),
    KIND("meta-frame", u8"\u043c\u0435\u0442\u0430\u0444\u0440\u0435\u0439\u043c", "template"),
    KIND("work-mesh", u8"\u0432\u043e\u0440\u043a\u0441\u0435\u0442\u043a\u0430", "mesh"),
    KIND("workframe-module", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u043c\u043e\u0434\u0443\u043b\u044c", "module"),
    KIND("hyper-frame", u8"\u0433\u0438\u043f\u0435\u0440\u0444\u0440\u0435\u0439\u043c", "hierarchy"),
    KIND("work-core", u8"\u0432\u043e\u0440\u043a\u044f\u0434\u0440\u043e", "runtime-core"),
    KIND("workframe-system", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0441\u0438\u0441\u0442\u0435\u043c\u0430", "system"),
    KIND("super-frame", u8"\u0441\u0443\u043f\u0435\u0440\u0444\u0440\u0435\u0439\u043c", "policy"),
    KIND("work-layer", u8"\u0432\u043e\u0440\u043a\u0441\u043b\u043e\u0439", "layer"),
    KIND("workframe-environment", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0441\u0440\u0435\u0434\u0430", "environment"),
    KIND("ultra-frame", u8"\u0443\u043b\u044c\u0442\u0440\u0430\u0444\u0440\u0435\u0439\u043c", "meta-generator"),
    KIND("work-node", u8"\u0432\u043e\u0440\u043a\u0443\u0437\u0435\u043b", "node"),
    KIND("frameworking", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a\u0438\u043d\u0433", "orchestrator"),
    KIND("frame-line", u8"\u0444\u0440\u0435\u0439\u043c\u043b\u0430\u0439\u043d", "pipeline"),
    KIND("work-block", u8"\u0432\u043e\u0440\u043a\u0431\u043b\u043e\u043a", "block"),
    KIND("workframing", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c\u0438\u043d\u0433", "builder"),
    KIND("frame-stream", u8"\u0444\u0440\u0435\u0439\u043c\u043f\u043e\u0442\u043e\u043a", "stream"),
    KIND("work-package", u8"\u0432\u043e\u0440\u043a\u043f\u0430\u043a\u0435\u0442", "package"),
    KIND("meta-framework", u8"\u043c\u0435\u0442\u0430\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a", "meta-framework"),
    KIND("frame-chain", u8"\u0444\u0440\u0435\u0439\u043c\u0446\u0435\u043f\u044c", "chain"),
    KIND("work-contour", u8"\u0432\u043e\u0440\u043a\u043a\u043e\u043d\u0442\u0443\u0440", "boundary"),
    KIND("hyper-framework", u8"\u0433\u0438\u043f\u0435\u0440\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a", "composition"),
    KIND("frame-mesh", u8"\u0444\u0440\u0435\u0439\u043c\u0441\u0435\u0442\u043a\u0430", "mesh"),
    KIND("work-structure", u8"\u0432\u043e\u0440\u043a\u0441\u0442\u0440\u0443\u043a\u0442\u0443\u0440\u0430", "structure"),
    KIND("multi-framework", u8"\u043c\u0443\u043b\u044c\u0442\u0438\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a", "multi-framework"),
    KIND("frame-core", u8"\u0444\u0440\u0435\u0439\u043c\u044f\u0434\u0440\u043e", "core"),
    KIND("framework-core", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u044f\u0434\u0440\u043e", "core"),
    KIND("super-framework", u8"\u0441\u0443\u043f\u0435\u0440\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a", "super-framework"),
    KIND("frame-layer", u8"\u0444\u0440\u0435\u0439\u043c\u0441\u043b\u043e\u0439", "layer"),
    KIND("framework-mesh", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u0441\u0435\u0442\u043a\u0430", "mesh"),
    KIND("trans-frame", u8"\u0442\u0440\u0430\u043d\u0441\u0444\u0440\u0435\u0439\u043c", "transform"),
    KIND("frame-node", u8"\u0444\u0440\u0435\u0439\u043c\u0443\u0437\u0435\u043b", "node"),
    KIND("framework-stream", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u043f\u043e\u0442\u043e\u043a", "stream"),
    KIND("inter-frame", u8"\u0438\u043d\u0442\u0435\u0440\u0444\u0440\u0435\u0439\u043c", "bridge"),
    KIND("frame-block", u8"\u0444\u0440\u0435\u0439\u043c\u0431\u043b\u043e\u043a", "block"),
    KIND("framework-chain", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u0446\u0435\u043f\u044c", "chain"),
    KIND("cross-frame", u8"\u043a\u0440\u043e\u0441\u0441\u0444\u0440\u0435\u0439\u043c", "bridge"),
    KIND("frame-package-reuse", u8"\u0444\u0440\u0435\u0439\u043c\u043f\u0430\u043a\u0435\u0442", "package-reuse"),
    KIND("framework-layer", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u0441\u043b\u043e\u0439", "layer"),
    KIND("frame-link", u8"\u0444\u0440\u0435\u0439\u043c\u043e\u043b\u0438\u043d\u043a", "link"),
    KIND("frame-matrix", u8"\u0444\u0440\u0435\u0439\u043c\u043e\u043c\u0430\u0442\u0440\u0438\u0446\u0430", "matrix"),
    KIND("framework-module", u8"\u0444\u0440\u0435\u0439\u043c\u0432\u043e\u0440\u043a-\u043c\u043e\u0434\u0443\u043b\u044c", "module"),
    KIND("work-system", u8"\u0432\u043e\u0440\u043a\u043e\u0441\u0438\u0441\u0442\u0435\u043c\u0430", "system")
};

static int fail(pl_workframe_error *error, size_t index, const char *message) {
    if (error != NULL) {
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
        error->index = index;
    }
    return 0;
}

static void clear_error(pl_workframe_error *error) {
    if (error != NULL) {
        error->message[0] = '\0';
        error->index = 0u;
    }
}

static int valid_template_id(const char *value) {
    size_t index;
    size_t length;
    if (value == NULL) return 0;
    length = strlen(value);
    if (length == 0u || length >= 64u) return 0;
    for (index = 0u; index < length; ++index) {
        unsigned char c = (unsigned char)value[index];
        if (!((c >= (unsigned char)'a' && c <= (unsigned char)'z') ||
              (c >= (unsigned char)'A' && c <= (unsigned char)'Z') ||
              (c >= (unsigned char)'0' && c <= (unsigned char)'9') ||
              c == (unsigned char)'_' || c == (unsigned char)'-' ||
              c == (unsigned char)'.')) return 0;
    }
    return 1;
}

static int copy_text(char *destination, size_t capacity, const char *source) {
    size_t length;
    if (destination == NULL || source == NULL) return 0;
    length = strlen(source);
    if (length >= capacity) return 0;
    memcpy(destination, source, length + 1u);
    return 1;
}

const pl_workframe_kind *pl_workframe_catalog(size_t *count) {
    if (count != NULL) *count = sizeof(kinds) / sizeof(kinds[0]);
    return kinds;
}

const pl_workframe_kind *pl_workframe_find(const char *name) {
    size_t index;
    if (name == NULL || name[0] == '\0') return NULL;
    for (index = 0u; index < sizeof(kinds) / sizeof(kinds[0]); ++index) {
        if (strcmp(kinds[index].id, name) == 0 ||
            strcmp(kinds[index].label, name) == 0) return &kinds[index];
    }
    return NULL;
}

static int validate_specs(const pl_workframe_spec *specs,
                          size_t spec_count,
                          pl_workframe_error *error) {
    size_t index;
    if (specs == NULL || spec_count == 0u || spec_count > PL_WORKFRAME_MAX_SPECS)
        return fail(error, 0u, "spec count is outside the supported range");

    for (index = 0u; index < spec_count; ++index) {
        size_t previous;
        const pl_workframe_spec *spec = &specs[index];
        if (!valid_template_id(spec->template_id))
            return fail(error, index, "template id must be a short ASCII identifier");
        if (pl_workframe_find(spec->kind) == NULL)
            return fail(error, index, "unknown workframe kind");
        if (spec->min_instances == 0u ||
            spec->max_instances < spec->min_instances ||
            spec->max_instances > PL_WORKFRAME_MAX_REPLICAS_PER_SPEC)
            return fail(error, index, "invalid replica bounds");
        if (spec->target_load_bps == 0u ||
            spec->target_load_bps > PL_WORKFRAME_MAX_LOAD_BPS)
            return fail(error, index, "target load must be in basis points from 1 to 10000");
        for (previous = 0u; previous < index; ++previous) {
            if (strcmp(spec->template_id, specs[previous].template_id) == 0)
                return fail(error, index, "duplicate template id");
        }
    }
    return 1;
}

static int append_instances(const pl_workframe_spec *specs,
                            size_t spec_count,
                            const size_t *counts,
                            pl_workframe_plan *plan,
                            pl_workframe_error *error) {
    size_t index;
    for (index = 0u; index < spec_count; ++index) {
        size_t replica;
        const pl_workframe_kind *kind = pl_workframe_find(specs[index].kind);
        for (replica = 0u; replica < counts[index]; ++replica) {
            pl_workframe_instance *instance;
            if (plan->length >= plan->capacity)
                return fail(error, index, "plan output capacity is too small");
            instance = &plan->items[plan->length++];
            if (!copy_text(instance->template_id, sizeof(instance->template_id),
                           specs[index].template_id) ||
                !copy_text(instance->kind_id, sizeof(instance->kind_id), kind->id))
                return fail(error, index, "instance identifier exceeds the output field");
            instance->replica_index = replica;
        }
    }
    return 1;
}

int pl_workframe_autocreate(const pl_workframe_spec *specs,
                            size_t spec_count,
                            size_t budget,
                            pl_workframe_plan *plan,
                            pl_workframe_error *error) {
    size_t counts[PL_WORKFRAME_MAX_SPECS];
    size_t total = 0u;
    size_t index;

    clear_error(error);
    if (plan == NULL) return fail(error, 0u, "plan output is required");
    plan->length = 0u;
    if (plan->items == NULL) return fail(error, 0u, "caller-owned plan storage is required");
    if (budget == 0u || budget > PL_WORKFRAME_MAX_NODES)
        return fail(error, 0u, "node budget is outside the supported range");
    if (!validate_specs(specs, spec_count, error)) return 0;

    for (index = 0u; index < spec_count; ++index) {
        counts[index] = specs[index].min_instances;
        if (counts[index] > budget - total)
            return fail(error, index, "minimum graph exceeds the node budget");
        total += counts[index];
    }
    if (total > plan->capacity)
        return fail(error, 0u, "plan output capacity is too small");
    return append_instances(specs, spec_count, counts, plan, error);
}

int pl_workframe_next_instances(size_t current,
                                unsigned observed_load_bps,
                                unsigned target_load_bps,
                                size_t minimum,
                                size_t maximum,
                                size_t max_step,
                                size_t *desired,
                                pl_workframe_error *error) {
    size_t next;
    clear_error(error);
    if (desired == NULL) return fail(error, 0u, "desired replica output is required");
    if (minimum == 0u || maximum < minimum ||
        maximum > PL_WORKFRAME_MAX_REPLICAS_PER_SPEC ||
        current < minimum || current > maximum || max_step == 0u)
        return fail(error, 0u, "invalid current replica count or scaling bounds");
    if (observed_load_bps > PL_WORKFRAME_MAX_LOAD_BPS ||
        target_load_bps == 0u || target_load_bps > PL_WORKFRAME_MAX_LOAD_BPS)
        return fail(error, 0u, "load values must be in basis points from 0 to 10000");

    next = current;
    if ((uint64_t)observed_load_bps * 100u >=
        (uint64_t)target_load_bps * PL_WORKFRAME_SCALE_OUT_PERCENT) {
        size_t available = maximum - current;
        size_t delta = max_step < available ? max_step : available;
        next = current + delta;
    } else if ((uint64_t)observed_load_bps * 100u <=
               (uint64_t)target_load_bps * PL_WORKFRAME_SCALE_IN_PERCENT) {
        size_t available = current - minimum;
        size_t delta = max_step < available ? max_step : available;
        next = current - delta;
    }
    *desired = next;
    return 1;
}

int pl_workframe_autoscale(const pl_workframe_spec *specs,
                           const unsigned *observed_loads_bps,
                           size_t spec_count,
                           size_t budget,
                           size_t max_step,
                           pl_workframe_plan *plan,
                           pl_workframe_error *error) {
    size_t desired[PL_WORKFRAME_MAX_SPECS];
    size_t total = 0u;
    size_t index;

    clear_error(error);
    if (plan == NULL) return fail(error, 0u, "plan output is required");
    plan->length = 0u;
    if (plan->items == NULL) return fail(error, 0u, "caller-owned plan storage is required");
    if (observed_loads_bps == NULL) return fail(error, 0u, "load observations are required");
    if (budget == 0u || budget > PL_WORKFRAME_MAX_NODES)
        return fail(error, 0u, "node budget is outside the supported range");
    if (!validate_specs(specs, spec_count, error)) return 0;
    if (max_step == 0u) return fail(error, 0u, "scale step must be positive");

    for (index = 0u; index < spec_count; ++index) {
        if (specs[index].current_instances < specs[index].min_instances ||
            specs[index].current_instances > specs[index].max_instances)
            return fail(error, index, "current replicas are outside declared bounds");
        if (!pl_workframe_next_instances(specs[index].current_instances,
                                         observed_loads_bps[index],
                                         specs[index].target_load_bps,
                                         specs[index].min_instances,
                                         specs[index].max_instances,
                                         max_step,
                                         &desired[index],
                                         error)) {
            if (error != NULL) error->index = index;
            return 0;
        }
        if (desired[index] > budget - total)
            return fail(error, index, "scaled graph exceeds the node budget");
        total += desired[index];
    }
    if (total > plan->capacity)
        return fail(error, 0u, "plan output capacity is too small");
    return append_instances(specs, spec_count, desired, plan, error);
}
