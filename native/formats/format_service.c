#include "dak/formats/format_service.h"

#include <stdio.h>
#include <string.h>

static void clear_error(DakFormatServiceError *error) {
    if (error == NULL) return;
    error->status = DAK_FORMAT_SERVICE_OK;
    (void)memset(&error->engine_error, 0, sizeof error->engine_error);
    error->message[0] = '\0';
}

static DakFormatServiceStatus fail(
    DakFormatServiceError *error,
    DakFormatServiceStatus status,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static int broker_valid(const DakFormatBroker *broker) {
    return broker != NULL &&
        broker->abi_version == DAK_FORMAT_SERVICE_ABI_VERSION &&
        broker->struct_size == (uint32_t)sizeof *broker &&
        broker->max_source_bytes > 0U &&
        broker->max_json_tokens > 0U &&
        broker->max_nesting > 0U &&
        broker->max_output_bytes > 0U &&
        broker->max_malbolge_steps > 0U &&
        (broker->granted_capabilities & ~DAK_FORMAT_CAP_ALL) == 0U;
}

static DakFormatServiceStatus require_capability(
    const DakFormatBroker *broker,
    uint64_t capability,
    DakFormatServiceError *error
) {
    clear_error(error);
    if (!broker_valid(broker))
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT,
                    "a valid host-owned DAK format broker is required");
    if ((broker->granted_capabilities & capability) != capability)
        return fail(error, DAK_FORMAT_SERVICE_CAPABILITY_DENIED,
                    "the host did not grant this format service capability");
    return DAK_FORMAT_SERVICE_OK;
}

static DakFormatServiceStatus engine_result(
    ReaperFormatStatus status,
    const ReaperFormatError *engine_error,
    DakFormatServiceError *error
) {
    if (status == REAPER_FORMAT_OK) {
        clear_error(error);
        return DAK_FORMAT_SERVICE_OK;
    }
    if (error != NULL) {
        error->status = DAK_FORMAT_SERVICE_ENGINE_REJECTED;
        if (engine_error != NULL) error->engine_error = *engine_error;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       engine_error != NULL && engine_error->message[0] != '\0'
                           ? engine_error->message
                           : reaper_format_status_name(status));
    }
    return DAK_FORMAT_SERVICE_ENGINE_REJECTED;
}

DakFormatServiceStatus dak_format_broker_init(
    DakFormatBroker *broker,
    const DakFormatServiceConfig *config,
    DakFormatServiceError *error
) {
    clear_error(error);
    if (broker == NULL || config == NULL ||
        config->abi_version != DAK_FORMAT_SERVICE_ABI_VERSION ||
        config->struct_size != (uint32_t)sizeof *config ||
        (config->granted_capabilities & ~DAK_FORMAT_CAP_ALL) != 0U ||
        config->max_source_bytes == 0U ||
        config->max_source_bytes > DAK_FORMAT_SERVICE_MAX_SOURCE_BYTES ||
        config->max_json_tokens == 0U ||
        config->max_json_tokens > REAPER_JSON_HARD_MAX_TOKENS ||
        config->max_nesting == 0U ||
        config->max_nesting > REAPER_JSON_HARD_MAX_DEPTH ||
        config->max_output_bytes == 0U ||
        config->max_output_bytes > DAK_FORMAT_SERVICE_MAX_OUTPUT_BYTES ||
        config->max_malbolge_steps == 0U ||
        config->max_malbolge_steps > DAK_FORMAT_SERVICE_MAX_VM_STEPS) {
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT,
                    "invalid DAK format service ABI, capability mask or resource limits");
    }
    broker->abi_version = DAK_FORMAT_SERVICE_ABI_VERSION;
    broker->struct_size = (uint32_t)sizeof *broker;
    broker->granted_capabilities = config->granted_capabilities;
    broker->max_source_bytes = config->max_source_bytes;
    broker->max_json_tokens = config->max_json_tokens;
    broker->max_nesting = config->max_nesting;
    broker->max_output_bytes = config->max_output_bytes;
    broker->max_malbolge_steps = config->max_malbolge_steps;
    clear_error(error);
    return DAK_FORMAT_SERVICE_OK;
}

DakFormatServiceStatus dak_format_json_validate(
    const DakFormatBroker *broker,
    const uint8_t *source, size_t source_size,
    ReaperFormatReport *report,
    DakFormatServiceError *error
) {
    ReaperFormatBudget budget;
    ReaperFormatError engine_error;
    ReaperFormatStatus status;
    DakFormatServiceStatus gate = require_capability(
        broker, DAK_FORMAT_CAP_JSON_VALIDATE, error);
    if (gate != DAK_FORMAT_SERVICE_OK) return gate;
    if (source == NULL || source_size == 0U)
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT, "JSON source is required");
    budget.max_source_bytes = broker->max_source_bytes;
    budget.max_tokens = broker->max_json_tokens;
    budget.max_depth = broker->max_nesting;
    budget.max_output_bytes = broker->max_output_bytes;
    status = reaper_json_validate_v1(source, source_size, &budget, report, &engine_error);
    return engine_result(status, &engine_error, error);
}

DakFormatServiceStatus dak_format_html_sanitize_fragment(
    const DakFormatBroker *broker,
    const uint8_t *source, size_t source_size,
    char *output, size_t output_capacity, size_t *required_capacity,
    ReaperFormatReport *report,
    DakFormatServiceError *error
) {
    ReaperFormatBudget budget;
    ReaperFormatError engine_error;
    ReaperFormatStatus status;
    DakFormatServiceStatus gate = require_capability(
        broker, DAK_FORMAT_CAP_HTML_SANITIZE, error);
    if (gate != DAK_FORMAT_SERVICE_OK) return gate;
    if (source == NULL || source_size == 0U || required_capacity == NULL)
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT,
                    "HTML source and required-size output are required");
    budget.max_source_bytes = broker->max_source_bytes;
    budget.max_tokens = broker->max_json_tokens;
    budget.max_depth = broker->max_nesting;
    budget.max_output_bytes = broker->max_output_bytes;
    status = reaper_html_sanitize_fragment_v1(
        source, source_size, output, output_capacity, required_capacity,
        &budget, report, &engine_error);
    return engine_result(status, &engine_error, error);
}

DakFormatServiceStatus dak_format_sql_plan_select(
    const DakFormatBroker *broker,
    const uint8_t *query, size_t query_size,
    ReaperSqlSelectPlan *plan,
    DakFormatServiceError *error
) {
    ReaperFormatError engine_error;
    ReaperFormatStatus status;
    DakFormatServiceStatus gate = require_capability(
        broker, DAK_FORMAT_CAP_SQL_PLAN, error);
    if (gate != DAK_FORMAT_SERVICE_OK) return gate;
    if (query == NULL || query_size == 0U || plan == NULL)
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT,
                    "SQL query and plan output are required");
    status = reaper_sql_plan_select_v1(
        query, query_size, broker->max_source_bytes, plan, &engine_error);
    return engine_result(status, &engine_error, error);
}

DakFormatServiceStatus dak_format_malbolge_load(
    const DakFormatBroker *broker,
    ReaperMalbolgeVm *vm,
    const uint8_t *source, size_t source_size,
    DakFormatServiceError *error
) {
    ReaperFormatError engine_error;
    ReaperFormatStatus status;
    DakFormatServiceStatus gate = require_capability(
        broker, DAK_FORMAT_CAP_MALBOLGE_INSPECT, error);
    if (gate != DAK_FORMAT_SERVICE_OK) return gate;
    if (vm == NULL || source == NULL || source_size == 0U)
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT,
                    "Malbolge VM and source are required");
    status = reaper_malbolge_load_v1(
        vm, source, source_size, broker->max_source_bytes, &engine_error);
    return engine_result(status, &engine_error, error);
}

DakFormatServiceStatus dak_format_malbolge_run(
    const DakFormatBroker *broker,
    ReaperMalbolgeVm *vm,
    const ReaperMalbolgeIo *io,
    size_t *output_bytes,
    DakFormatServiceError *error
) {
    ReaperMalbolgeBudget budget;
    ReaperFormatError engine_error;
    ReaperFormatStatus status;
    DakFormatServiceStatus gate = require_capability(
        broker, DAK_FORMAT_CAP_MALBOLGE_EXECUTE, error);
    if (gate != DAK_FORMAT_SERVICE_OK) return gate;
    if (vm == NULL || output_bytes == NULL)
        return fail(error, DAK_FORMAT_SERVICE_INVALID_ARGUMENT,
                    "Malbolge VM and output counter are required");
    budget.max_steps = broker->max_malbolge_steps;
    budget.max_output_bytes = broker->max_output_bytes;
    status = reaper_malbolge_run_v1(vm, io, &budget, output_bytes, &engine_error);
    return engine_result(status, &engine_error, error);
}

const char *dak_format_service_status_name(DakFormatServiceStatus status) {
    switch (status) {
        case DAK_FORMAT_SERVICE_OK: return "ok";
        case DAK_FORMAT_SERVICE_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_FORMAT_SERVICE_CAPABILITY_DENIED: return "capability-denied";
        case DAK_FORMAT_SERVICE_ENGINE_REJECTED: return "engine-rejected";
        default: return "unknown";
    }
}
