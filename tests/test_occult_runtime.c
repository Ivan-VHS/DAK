#include "dak/occult/runtime.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_registry_is_stable_and_complete(void) {
    CHECK(dak_occult_symbol_count() >= 400u);
    const dak_occult_symbol_v1 *first = dak_occult_symbol_at(0u);
    CHECK(first != NULL);
    CHECK(first->id == 1u);
    CHECK(first->term_utf8 != NULL && first->term_utf8[0] != '\0');
    CHECK(first->reaper_function != NULL && strncmp(first->reaper_function, "occ_", 4u) == 0);
    CHECK(dak_occult_symbol_at(dak_occult_symbol_count()) == NULL);
    CHECK(dak_occult_find_id(1u) == first);
    CHECK(dak_occult_find_id(0u) == NULL);
    return 1;
}

static int test_safe_lore_resolution_is_pure(void) {
    dak_occult_result_v1 result = {0};
    CHECK(dak_occult_dispatch("люцифер", 0u, &result) == DAK_OCCULT_STATUS_OK);
    CHECK(result.abi_version == DAK_OCCULT_RUNTIME_ABI_VERSION);
    CHECK(result.symbol_id != 0u);
    CHECK(result.handler == DAK_OCCULT_HANDLER_LORE);
    CHECK(result.required_capabilities == 0u);
    CHECK(!result.host_action_performed);
    CHECK(strcmp(result.operation_id, "lore.entity.resolve") == 0);
    return 1;
}

static int test_hazard_and_health_terms_fail_to_safety_gate(void) {
    dak_occult_result_v1 result = {0};
    CHECK(dak_occult_dispatch("яд", 0u, &result) == DAK_OCCULT_STATUS_SAFETY_GATE);
    CHECK(result.handler == DAK_OCCULT_HANDLER_HAZARD);
    CHECK(dak_occult_dispatch("галлюцинации", 16u, &result) == DAK_OCCULT_STATUS_SAFETY_GATE);
    CHECK(result.handler == DAK_OCCULT_HANDLER_HEALTH);
    CHECK(!result.host_action_performed);
    return 1;
}

static int test_harm_terms_are_denied(void) {
    dak_occult_result_v1 result = {0};
    CHECK(dak_occult_dispatch("пытки", 0u, &result) == DAK_OCCULT_STATUS_DENIED);
    CHECK(result.handler == DAK_OCCULT_HANDLER_HARM);
    CHECK(result.required_capabilities == 0u);
    CHECK(!result.host_action_performed);
    return 1;
}

static int test_invalid_and_unknown_requests_fail_closed(void) {
    dak_occult_result_v1 result = {0};
    CHECK(dak_occult_dispatch(NULL, 0u, &result) == DAK_OCCULT_STATUS_INVALID_ARGUMENT);
    CHECK(dak_occult_dispatch("люцифер", DAK_OCCULT_RUNTIME_MAX_CONTEXT_BYTES + 1u, &result)
          == DAK_OCCULT_STATUS_INVALID_ARGUMENT);
    CHECK(dak_occult_dispatch("unknown-term", 0u, &result) == DAK_OCCULT_STATUS_NOT_FOUND);
    CHECK(dak_occult_dispatch("люцифер", 0u, NULL) == DAK_OCCULT_STATUS_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    CHECK(test_registry_is_stable_and_complete());
    CHECK(test_safe_lore_resolution_is_pure());
    CHECK(test_hazard_and_health_terms_fail_to_safety_gate());
    CHECK(test_harm_terms_are_denied());
    CHECK(test_invalid_and_unknown_requests_fail_closed());
    puts("DAK Occult Runtime: all tests passed");
    return 0;
}
