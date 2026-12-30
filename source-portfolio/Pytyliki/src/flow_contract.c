#include "flow_contract.h"

#include <stdio.h>
#include <string.h>

static void set_error(pl_flow_error_v1 *error, pl_flow_status status,
                      uint32_t stage_index, uint64_t source_offset,
                      const char *message) {
    if (error == NULL) return;
    error->status = (uint32_t)status;
    error->stage_index = stage_index;
    error->source_offset = source_offset;
    (void)snprintf(error->message, sizeof(error->message), "%s", message);
}

void pl_flow_error_init(pl_flow_error_v1 *error) {
    if (error == NULL) return;
    memset(error, 0, sizeof(*error));
    error->struct_size = (uint32_t)sizeof(*error);
    error->abi_version = PL_FLOW_CONTRACT_ABI_VERSION;
    error->stage_index = PL_FLOW_CONTRACT_NO_STAGE;
}

const char *pl_flow_status_string(pl_flow_status status) {
    switch (status) {
        case PL_FLOW_OK: return "ok";
        case PL_FLOW_INVALID_ARGUMENT: return "invalid argument";
        case PL_FLOW_UNSUPPORTED_ABI: return "unsupported ABI";
        case PL_FLOW_LIMIT_EXCEEDED: return "limit exceeded";
        case PL_FLOW_INVALID_STAGE: return "invalid stage";
        case PL_FLOW_INVALID_EDGE: return "invalid edge";
        case PL_FLOW_TYPE_MISMATCH: return "type mismatch";
        case PL_FLOW_OWNERSHIP_MISMATCH: return "ownership mismatch";
        case PL_FLOW_EFFECT_NOT_DECLARED: return "effect not declared";
        case PL_FLOW_CAPABILITY_DENIED: return "capability denied";
        case PL_FLOW_NONDETERMINISTIC_EFFECT: return "effect is not deterministic";
        case PL_FLOW_INVALID_FOLD: return "invalid fold bound";
        case PL_FLOW_BUDGET_EXCEEDED: return "resource budget exceeded";
        case PL_FLOW_UNREACHABLE_STAGE: return "unreachable stage";
        default: return "unknown flow contract status";
    }
}

static int valid_value_type(uint32_t value) {
    return value >= PL_FLOW_TYPE_BOOL && value <= PL_FLOW_TYPE_HANDLE;
}

static int valid_ownership(uint32_t value) {
    return value >= PL_FLOW_OWNERSHIP_HELD &&
           value <= PL_FLOW_OWNERSHIP_FLUX;
}

static int valid_stage_kind(uint32_t value) {
    return value >= PL_FLOW_STAGE_SOURCE &&
           value <= PL_FLOW_STAGE_SEAL;
}

static int edge_compatible(const pl_flow_stage_v1 *source,
                           const pl_flow_stage_v1 *target,
                           pl_flow_error_v1 *error,
                           uint32_t source_index) {
    if (target->input_type != source->output_type) {
        set_error(error, PL_FLOW_TYPE_MISMATCH, source_index,
                  source->source_offset,
                  "edge input type does not match producer output");
        return 0;
    }
    if (target->input_ownership != source->output_ownership) {
        set_error(error, PL_FLOW_OWNERSHIP_MISMATCH, source_index,
                  source->source_offset,
                  "edge ownership does not match producer output");
        return 0;
    }
    return 1;
}

static int validate_edge(const pl_flow_plan_v1 *plan,
                         const pl_flow_stage_v1 *source,
                         uint32_t source_index, uint32_t target_index,
                         pl_flow_error_v1 *error) {
    if (target_index == PL_FLOW_CONTRACT_NO_STAGE ||
        target_index >= plan->stage_count || target_index <= source_index) {
        set_error(error, PL_FLOW_INVALID_EDGE, source_index,
                  source->source_offset,
                  "edge must point to a later stage in the plan");
        return 0;
    }
    return edge_compatible(source, &plan->stages[target_index],
                           error, source_index);
}

int32_t pl_flow_contract_validate(const pl_flow_plan_v1 *plan,
                                  pl_flow_error_v1 *error) {
    pl_flow_error_v1 local_error;
    uint8_t reachable[PL_FLOW_CONTRACT_MAX_STAGES] = {0u};
    uint64_t total_memory = 0u;
    uint64_t total_steps = 0u;
    uint64_t previous_offset = 0u;
    uint32_t source_count = 0u;
    uint32_t sink_count = 0u;
    uint32_t index;

    if (error == NULL) {
        pl_flow_error_init(&local_error);
        error = &local_error;
    } else {
        if (error->struct_size < (uint32_t)sizeof(*error) ||
            error->abi_version != PL_FLOW_CONTRACT_ABI_VERSION) {
            return PL_FLOW_INVALID_ARGUMENT;
        }
        pl_flow_error_init(error);
    }

    if (plan == NULL) {
        set_error(error, PL_FLOW_INVALID_ARGUMENT, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "plan is required");
        return PL_FLOW_INVALID_ARGUMENT;
    }
    if (plan->struct_size < (uint32_t)sizeof(*plan) ||
        plan->abi_version != PL_FLOW_CONTRACT_ABI_VERSION) {
        set_error(error, PL_FLOW_UNSUPPORTED_ABI, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "plan ABI version or structure size is unsupported");
        return PL_FLOW_UNSUPPORTED_ABI;
    }
    if (plan->reserved32 != 0u || plan->reserved64 != 0u ||
        (plan->flags & ~PL_FLOW_PLAN_DETERMINISTIC) != 0u) {
        set_error(error, PL_FLOW_INVALID_ARGUMENT, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "plan contains unknown flags or non-zero reserved fields");
        return PL_FLOW_INVALID_ARGUMENT;
    }
    if (plan->stage_count == 0u ||
        plan->stage_count > PL_FLOW_CONTRACT_MAX_STAGES ||
        plan->stages == NULL || plan->entry_stage != 0u || plan->max_steps == 0u) {
        set_error(error, PL_FLOW_LIMIT_EXCEEDED, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "plan requires bounded stages, entry zero and a step budget");
        return PL_FLOW_LIMIT_EXCEEDED;
    }
    if (((plan->declared_effects | plan->granted_effects) &
         ~PL_FLOW_EFFECT_ALL) != 0u) {
        set_error(error, PL_FLOW_INVALID_ARGUMENT, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "plan contains an unknown effect bit");
        return PL_FLOW_INVALID_ARGUMENT;
    }
    if ((plan->declared_effects & ~plan->granted_effects) != 0u) {
        set_error(error, PL_FLOW_CAPABILITY_DENIED, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "declared effects exceed the caller capability grant");
        return PL_FLOW_CAPABILITY_DENIED;
    }
    if ((plan->flags & PL_FLOW_PLAN_DETERMINISTIC) != 0u &&
        plan->declared_effects != 0u) {
        set_error(error, PL_FLOW_NONDETERMINISTIC_EFFECT,
                  PL_FLOW_CONTRACT_NO_STAGE, 0u,
                  "deterministic plans cannot declare external effects");
        return PL_FLOW_NONDETERMINISTIC_EFFECT;
    }

    for (index = 0u; index < plan->stage_count; ++index) {
        const pl_flow_stage_v1 *stage = &plan->stages[index];
        uint64_t step_cost = 1u;

        if (stage->struct_size < (uint32_t)sizeof(*stage) ||
            stage->abi_version != PL_FLOW_CONTRACT_ABI_VERSION) {
            set_error(error, PL_FLOW_UNSUPPORTED_ABI, index,
                      stage->source_offset,
                      "stage ABI version or structure size is unsupported");
            return PL_FLOW_UNSUPPORTED_ABI;
        }
        if (stage->stage_id != index || !valid_stage_kind(stage->kind) ||
            stage->reserved != 0u || stage->source_length == 0u ||
            stage->source_offset > UINT64_MAX - stage->source_length ||
            (index != 0u && stage->source_offset < previous_offset)) {
            set_error(error, PL_FLOW_INVALID_STAGE, index,
                      stage->source_offset,
                      "stage identity, source span or reserved field is invalid");
            return PL_FLOW_INVALID_STAGE;
        }
        previous_offset = stage->source_offset;

        if ((stage->required_effects & ~PL_FLOW_EFFECT_ALL) != 0u) {
            set_error(error, PL_FLOW_INVALID_STAGE, index,
                      stage->source_offset,
                      "stage contains an unknown effect bit");
            return PL_FLOW_INVALID_STAGE;
        }
        if ((stage->required_effects & ~plan->declared_effects) != 0u) {
            set_error(error, PL_FLOW_EFFECT_NOT_DECLARED, index,
                      stage->source_offset,
                      "stage requires an effect not declared by the plan");
            return PL_FLOW_EFFECT_NOT_DECLARED;
        }
        if (stage->memory_bytes > UINT64_MAX - total_memory) {
            set_error(error, PL_FLOW_BUDGET_EXCEEDED, index,
                      stage->source_offset,
                      "memory reservation sum overflows uint64");
            return PL_FLOW_BUDGET_EXCEEDED;
        }
        total_memory += stage->memory_bytes;

        if (stage->kind == PL_FLOW_STAGE_SOURCE) {
            ++source_count;
            if (index != 0u || stage->input_type != PL_FLOW_TYPE_NONE ||
                stage->input_ownership != PL_FLOW_OWNERSHIP_NONE ||
                !valid_value_type(stage->output_type) ||
                !valid_ownership(stage->output_ownership) ||
                stage->alternate_stage != PL_FLOW_CONTRACT_NO_STAGE ||
                stage->max_iterations != 0u) {
                set_error(error, PL_FLOW_INVALID_STAGE, index,
                          stage->source_offset,
                          "source must be stage zero with one typed output");
                return PL_FLOW_INVALID_STAGE;
            }
        } else if (stage->kind == PL_FLOW_STAGE_SINK) {
            ++sink_count;
            if (!valid_value_type(stage->input_type) ||
                !valid_ownership(stage->input_ownership) ||
                stage->output_type != PL_FLOW_TYPE_NONE ||
                stage->output_ownership != PL_FLOW_OWNERSHIP_NONE ||
                stage->next_stage != PL_FLOW_CONTRACT_NO_STAGE ||
                stage->alternate_stage != PL_FLOW_CONTRACT_NO_STAGE ||
                stage->max_iterations != 0u) {
                set_error(error, PL_FLOW_INVALID_STAGE, index,
                          stage->source_offset,
                          "sink must consume one typed input and have no successor");
                return PL_FLOW_INVALID_STAGE;
            }
        } else {
            if (!valid_value_type(stage->input_type) ||
                !valid_value_type(stage->output_type) ||
                !valid_ownership(stage->input_ownership) ||
                !valid_ownership(stage->output_ownership)) {
                set_error(error, PL_FLOW_INVALID_STAGE, index,
                          stage->source_offset,
                          "stage input, output or ownership is invalid");
                return PL_FLOW_INVALID_STAGE;
            }

            if (stage->kind == PL_FLOW_STAGE_GATE) {
                if (stage->input_type != stage->output_type ||
                    stage->input_ownership != stage->output_ownership ||
                    stage->alternate_stage == PL_FLOW_CONTRACT_NO_STAGE ||
                    stage->alternate_stage == stage->next_stage ||
                    stage->max_iterations != 0u) {
                    set_error(error, PL_FLOW_INVALID_STAGE, index,
                              stage->source_offset,
                              "gate must preserve its value and declare two distinct paths");
                    return PL_FLOW_INVALID_STAGE;
                }
            } else if (stage->kind == PL_FLOW_STAGE_FOLD) {
                if (stage->input_type != PL_FLOW_TYPE_STREAM ||
                    stage->max_iterations == 0u ||
                    stage->max_iterations > plan->max_steps ||
                    stage->alternate_stage != PL_FLOW_CONTRACT_NO_STAGE) {
                    set_error(error, PL_FLOW_INVALID_FOLD, index,
                              stage->source_offset,
                              "fold requires a stream, positive bound and one successor");
                    return PL_FLOW_INVALID_FOLD;
                }
                if (stage->max_iterations > UINT64_MAX - step_cost) {
                    set_error(error, PL_FLOW_BUDGET_EXCEEDED, index,
                              stage->source_offset,
                              "fold step cost overflows uint64");
                    return PL_FLOW_BUDGET_EXCEEDED;
                }
                step_cost += stage->max_iterations;
            } else if (stage->kind == PL_FLOW_STAGE_RECOVER) {
                if (stage->input_type != PL_FLOW_TYPE_RESULT ||
                    stage->alternate_stage != PL_FLOW_CONTRACT_NO_STAGE ||
                    stage->max_iterations != 0u) {
                    set_error(error, PL_FLOW_INVALID_STAGE, index,
                              stage->source_offset,
                              "recover requires a Result input and one successor");
                    return PL_FLOW_INVALID_STAGE;
                }
            } else if (stage->kind == PL_FLOW_STAGE_SEAL) {
                if (stage->input_type != stage->output_type ||
                    stage->input_ownership != PL_FLOW_OWNERSHIP_HELD ||
                    stage->output_ownership != PL_FLOW_OWNERSHIP_STONE ||
                    stage->alternate_stage != PL_FLOW_CONTRACT_NO_STAGE ||
                    stage->max_iterations != 0u) {
                    set_error(error, PL_FLOW_INVALID_STAGE, index,
                              stage->source_offset,
                              "seal must preserve type and convert held to stone");
                    return PL_FLOW_INVALID_STAGE;
                }
            } else if (stage->alternate_stage != PL_FLOW_CONTRACT_NO_STAGE ||
                       stage->max_iterations != 0u) {
                set_error(error, PL_FLOW_INVALID_STAGE, index,
                          stage->source_offset,
                          "non-gate stages have no alternate edge or iteration bound");
                return PL_FLOW_INVALID_STAGE;
            }
        }

        if (step_cost > UINT64_MAX - total_steps) {
            set_error(error, PL_FLOW_BUDGET_EXCEEDED, index,
                      stage->source_offset,
                      "step budget sum overflows uint64");
            return PL_FLOW_BUDGET_EXCEEDED;
        }
        total_steps += step_cost;
        if (total_steps > plan->max_steps) {
            set_error(error, PL_FLOW_BUDGET_EXCEEDED, index,
                      stage->source_offset,
                      "declared stage work exceeds the plan step budget");
            return PL_FLOW_BUDGET_EXCEEDED;
        }
    }

    if (source_count != 1u || sink_count == 0u) {
        set_error(error, PL_FLOW_INVALID_STAGE, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "plan requires exactly one source and at least one sink");
        return PL_FLOW_INVALID_STAGE;
    }
    if (total_memory > plan->max_memory_bytes) {
        set_error(error, PL_FLOW_BUDGET_EXCEEDED, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, "stage memory reservations exceed the plan memory budget");
        return PL_FLOW_BUDGET_EXCEEDED;
    }

    for (index = 0u; index < plan->stage_count; ++index) {
        const pl_flow_stage_v1 *stage = &plan->stages[index];

        if (stage->kind == PL_FLOW_STAGE_SINK) continue;
        if (!validate_edge(plan, stage, index, stage->next_stage, error))
            return (int32_t)error->status;
        if (stage->kind == PL_FLOW_STAGE_GATE &&
            !validate_edge(plan, stage, index, stage->alternate_stage, error))
            return (int32_t)error->status;
    }

    reachable[0] = 1u;
    for (index = 0u; index < plan->stage_count; ++index) {
        const pl_flow_stage_v1 *stage = &plan->stages[index];

        if (reachable[index] == 0u || stage->kind == PL_FLOW_STAGE_SINK) continue;
        reachable[stage->next_stage] = 1u;
        if (stage->kind == PL_FLOW_STAGE_GATE)
            reachable[stage->alternate_stage] = 1u;
    }
    for (index = 0u; index < plan->stage_count; ++index) {
        if (reachable[index] == 0u) {
            set_error(error, PL_FLOW_UNREACHABLE_STAGE, index,
                      plan->stages[index].source_offset,
                      "stage is not reachable from the plan source");
            return PL_FLOW_UNREACHABLE_STAGE;
        }
    }

    set_error(error, PL_FLOW_OK, PL_FLOW_CONTRACT_NO_STAGE, 0u,
              "flow contract is valid");
    return PL_FLOW_OK;
}
