#include "dak/formats/format_service.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

typedef struct {
    uint8_t output[8];
    size_t output_length;
} TestIo;

static int test_read(void *context, uint8_t *value) {
    (void)context;
    (void)value;
    return 1;
}

static int test_write(void *context, uint8_t value) {
    TestIo *io = (TestIo *)context;
    if (io->output_length >= sizeof io->output) return -1;
    io->output[io->output_length++] = value;
    return 0;
}

static void test_broker(void) {
    static const uint8_t json[] = "{\"ready\":true}";
    static const uint8_t html[] = "<p>DAK & Reaper</p>";
    static const uint8_t sql[] = "SELECT id FROM apps WHERE id = ? LIMIT 5";
    static const uint8_t malbolge[] = "'&%$#\"!76543210/43,P0).'&%I6";
    DakFormatServiceConfig config = {
        DAK_FORMAT_SERVICE_ABI_VERSION,
        (uint32_t)sizeof(DakFormatServiceConfig),
        DAK_FORMAT_CAP_JSON_VALIDATE |
            DAK_FORMAT_CAP_HTML_SANITIZE |
            DAK_FORMAT_CAP_SQL_PLAN |
            DAK_FORMAT_CAP_MALBOLGE_INSPECT,
        4096U, 256U, 24U, 4096U, 10000U
    };
    DakFormatBroker broker;
    DakFormatServiceError error;
    ReaperFormatReport report;
    ReaperSqlSelectPlan plan;
    ReaperMalbolgeVm vm;
    ReaperMalbolgeIo vm_io;
    ReaperFormatStatus engine_status;
    TestIo output = {{0U}, 0U};
    size_t required = 0U;
    size_t written = 0U;
    char sanitized[64];

    assert(dak_format_broker_init(&broker, &config, &error) ==
           DAK_FORMAT_SERVICE_OK);
    assert(dak_format_json_validate(&broker, json, sizeof json - 1U,
                                    &report, &error) == DAK_FORMAT_SERVICE_OK);
    assert(dak_format_html_sanitize_fragment(&broker, html, sizeof html - 1U,
        NULL, 0U, &required, &report, &error) == DAK_FORMAT_SERVICE_OK);
    assert(dak_format_html_sanitize_fragment(&broker, html, sizeof html - 1U,
        sanitized, sizeof sanitized, &required, &report, &error) ==
        DAK_FORMAT_SERVICE_OK);
    assert(strcmp(sanitized, "<p>DAK &amp; Reaper</p>") == 0);
    assert(dak_format_sql_plan_select(&broker, sql, sizeof sql - 1U,
                                      &plan, &error) == DAK_FORMAT_SERVICE_OK);
    assert(plan.has_where == 1U && plan.has_limit == 1U);
    assert(dak_format_malbolge_load(&broker, &vm, malbolge,
        sizeof malbolge - 1U, &error) == DAK_FORMAT_SERVICE_OK);

    vm_io.read_byte = test_read;
    vm_io.write_byte = test_write;
    vm_io.context = &output;
    assert(dak_format_malbolge_run(&broker, &vm, &vm_io, &written, &error) ==
           DAK_FORMAT_SERVICE_CAPABILITY_DENIED);
    assert(output.output_length == 0U);

    config.granted_capabilities |= DAK_FORMAT_CAP_MALBOLGE_EXECUTE;
    assert(dak_format_broker_init(&broker, &config, &error) ==
           DAK_FORMAT_SERVICE_OK);
    engine_status = (ReaperFormatStatus)dak_format_malbolge_run(
        &broker, &vm, &vm_io, &written, &error);
    assert(engine_status == REAPER_FORMAT_OK);
    assert(written == 2U && output.output_length == 2U);
    assert(output.output[0] == (uint8_t)'4' && output.output[1] == (uint8_t)'2');
}

static void test_invalid_policy(void) {
    DakFormatServiceConfig config = {
        DAK_FORMAT_SERVICE_ABI_VERSION,
        (uint32_t)sizeof(DakFormatServiceConfig),
        DAK_FORMAT_CAP_ALL,
        DAK_FORMAT_SERVICE_MAX_SOURCE_BYTES + 1U,
        256U, 24U, 4096U, 10000U
    };
    DakFormatBroker broker;
    DakFormatServiceError error;
    assert(dak_format_broker_init(&broker, &config, &error) ==
           DAK_FORMAT_SERVICE_INVALID_ARGUMENT);
}

int main(void) {
    test_broker();
    test_invalid_policy();
    return 0;
}
