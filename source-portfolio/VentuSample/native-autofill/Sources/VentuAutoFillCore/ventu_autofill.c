#include "ventu_autofill.h"

#include <string.h>

static unsigned bit_count(uint64_t value)
{
    unsigned count = 0u;
    while (value != 0u) {
        value &= value - UINT64_C(1);
        ++count;
    }
    return count;
}

static uint64_t score(uint64_t bits, uint16_t quality, uint32_t cost)
{
    return (uint64_t)bit_count(bits) * ((uint64_t)quality + 1u) *
        UINT64_C(1024) / ((uint64_t)cost + 1u);
}

int ventu_autofill_plan(
    const VentuAutoFillRequest *request,
    VentuAutoFillPlan *out_plan
) {
    uint8_t chosen[VENTU_AUTOFILL_MAX_CANDIDATES] = {0u};
    uint64_t covered;
    uint64_t missing;
    uint32_t total = 0u;

    if (request == NULL || out_plan == NULL ||
        request->candidate_count > VENTU_AUTOFILL_MAX_CANDIDATES ||
        (request->candidate_count != 0u && request->candidates == NULL)) {
        return -1;
    }
    for (size_t i = 0u; i < request->candidate_count; ++i) {
        const VentuPluginCandidate *candidate = &request->candidates[i];
        if (candidate->quality > VENTU_AUTOFILL_MAX_QUALITY ||
            candidate->available > 1u || candidate->user_approved > 1u) {
            return -1;
        }
    }

    memset(out_plan, 0, sizeof(*out_plan));
    covered = request->available_capabilities;
    missing = request->required_capabilities & ~covered;

    while (missing != 0u &&
           out_plan->selected_count < VENTU_AUTOFILL_MAX_SELECTED) {
        uint64_t needed = missing;
        int expanded = 1;
        size_t best = request->candidate_count;
        uint64_t best_score = 0u;

        while (expanded) {
            expanded = 0;
            for (size_t i = 0u; i < request->candidate_count; ++i) {
                const VentuPluginCandidate *candidate = &request->candidates[i];
                uint64_t next_needed;

                /*
                 * Do not pull dependencies for a consumer that cannot fit
                 * in the remaining budget even before its prerequisites.
                 */
                if (!chosen[i] && candidate->available && candidate->user_approved &&
                    candidate->cost <= request->budget - total &&
                    (candidate->provides & needed) != 0u) {
                    next_needed = needed | (candidate->requires & ~covered);
                    if (next_needed != needed) {
                        needed = next_needed;
                        expanded = 1;
                    }
                }
            }
        }

        for (size_t i = 0u; i < request->candidate_count; ++i) {
            const VentuPluginCandidate *candidate = &request->candidates[i];
            const uint64_t adds = candidate->provides & needed & ~covered;
            uint64_t candidate_score;

            if (chosen[i] || !candidate->available || !candidate->user_approved ||
                (candidate->requires & ~covered) != 0u ||
                candidate->cost > request->budget - total || adds == 0u) {
                continue;
            }

            candidate_score = score(adds, candidate->quality, candidate->cost);
            if (best == request->candidate_count ||
                candidate_score > best_score ||
                (candidate_score == best_score &&
                 (candidate->cost < request->candidates[best].cost ||
                  (candidate->cost == request->candidates[best].cost && i < best)))) {
                best = i;
                best_score = candidate_score;
            }
        }

        if (best == request->candidate_count) break;

        chosen[best] = 1u;
        out_plan->selected_indices[out_plan->selected_count++] = best;
        total += request->candidates[best].cost;
        covered |= request->candidates[best].provides;
        missing = request->required_capabilities & ~covered;
    }

    out_plan->covered_capabilities = covered;
    out_plan->missing_capabilities = missing;
    out_plan->total_cost = total;
    return 0;
}
