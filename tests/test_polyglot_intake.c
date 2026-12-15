#include "dak/polyglot/intake.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static dak_polyglot_status analyze(dak_polyglot_format format, dak_polyglot_mode mode,
                                   const char *source, dak_polyglot_result *result)
{
    dak_polyglot_request request;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.abi_version = DAK_POLYGLOT_ABI_VERSION;
    request.format = format;
    request.mode = mode;
    request.source = (const uint8_t *)source;
    request.source_bytes = strlen(source);
    return dak_polyglot_analyze(&request, result);
}

static void test_html(void)
{
    dak_polyglot_result result;
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_PLAN_IR,
                   "<main><h1>Duck</h1><p>Welcome</p></main>", &result) == DAK_POLYGLOT_OK);
    assert(result.stage == DAK_POLYGLOT_STAGE_IR_CANDIDATE);
    assert(result.ir_kind == DAK_POLYGLOT_IR_HTML_DOCUMENT);
    assert(result.required_capabilities == DAK_POLYGLOT_CAP_UI_RENDER);
    assert(result.max_nesting == 2u);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<main><script>alert(1)</script></main>", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<img src=\"https://example.invalid/a.png\" />", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<a href=\"//remote.invalid\">remote</a>", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<img srcset=\"data:image/png;base64,AAAA\">", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<style>body{color:red}</style>", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<form action=\"/submit\"></form>", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<div onclick=\"run()\"></div>", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_HTML, DAK_POLYGLOT_MODE_INSPECT,
                   "<div><span></div>", &result) == DAK_POLYGLOT_INVALID_SOURCE);
}

static void test_sql(void)
{
    dak_polyglot_result result;
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   "SELECT id, name FROM apps WHERE enabled = 1; -- local read\n", &result) == DAK_POLYGLOT_OK);
    assert(result.stage == DAK_POLYGLOT_STAGE_IR_CANDIDATE);
    assert(result.ir_kind == DAK_POLYGLOT_IR_SQL_READ_QUERY);
    assert(result.required_capabilities == DAK_POLYGLOT_CAP_DATABASE_READ);
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   "DELETE FROM apps WHERE id = 1", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   "SELECT * FROM apps; DROP TABLE apps", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   "SELECT load_extension('unsafe')", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   "WITH x AS (SELECT 1) SELECT * FROM x", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   "SELECT 'unfinished''", &result) == DAK_POLYGLOT_INVALID_SOURCE);
}

static void test_json(void)
{
    dak_polyglot_result result;
    assert(analyze(DAK_POLYGLOT_FORMAT_JSON, DAK_POLYGLOT_MODE_PLAN_IR,
                   "{\"name\":\"Duck\",\"version\":1,\"features\":[true,false,null,2.5e+2]}", &result) == DAK_POLYGLOT_OK);
    assert(result.stage == DAK_POLYGLOT_STAGE_IR_CANDIDATE);
    assert(result.ir_kind == DAK_POLYGLOT_IR_JSON_VALUE);
    assert(analyze(DAK_POLYGLOT_FORMAT_JSON, DAK_POLYGLOT_MODE_INSPECT,
                   "{\"x\":01}", &result) == DAK_POLYGLOT_INVALID_SOURCE);
    assert(analyze(DAK_POLYGLOT_FORMAT_JSON, DAK_POLYGLOT_MODE_INSPECT,
                   "{\"x\":\"\\uD800\"}", &result) == DAK_POLYGLOT_INVALID_SOURCE);
    assert(analyze(DAK_POLYGLOT_FORMAT_JSON, DAK_POLYGLOT_MODE_INSPECT,
                   "[1,]", &result) == DAK_POLYGLOT_INVALID_SOURCE);
    assert(analyze(DAK_POLYGLOT_FORMAT_JSON, DAK_POLYGLOT_MODE_INSPECT,
                   "true false", &result) == DAK_POLYGLOT_INVALID_SOURCE);
}

static void test_malbolge(void)
{
    dak_polyglot_result result;
    assert(analyze(DAK_POLYGLOT_FORMAT_MALBOLGE, DAK_POLYGLOT_MODE_PLAN_IR,
                   "('&%:9]!~}z2Vx{y", &result) == DAK_POLYGLOT_OK);
    assert(result.stage == DAK_POLYGLOT_STAGE_INSPECTED);
    assert(result.ir_kind == DAK_POLYGLOT_IR_MALBOLGE_ARCHIVE);
    assert(analyze(DAK_POLYGLOT_FORMAT_MALBOLGE, DAK_POLYGLOT_MODE_EXECUTE,
                   "('&%:9]!~}z2Vx{y", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(result.stage == DAK_POLYGLOT_STAGE_EXECUTION_DENIED);
}

static void test_limits_and_detection(void)
{
    dak_polyglot_result result;
    dak_polyglot_request request;
    static const uint8_t invalid_utf8[] = {0xc0u, 0xafu};
    uint8_t too_large[DAK_POLYGLOT_MAX_SOURCE_BYTES + 1u];
    assert(analyze(DAK_POLYGLOT_FORMAT_AUTO, DAK_POLYGLOT_MODE_PLAN_IR,
                   "{\"x\":1}", &result) == DAK_POLYGLOT_OK);
    assert(result.format == DAK_POLYGLOT_FORMAT_JSON);
    assert(analyze(DAK_POLYGLOT_FORMAT_AUTO, DAK_POLYGLOT_MODE_INSPECT,
                   "!!not a supported format!!", &result) == DAK_POLYGLOT_UNSUPPORTED_FORMAT);
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.abi_version = DAK_POLYGLOT_ABI_VERSION;
    request.format = DAK_POLYGLOT_FORMAT_JSON;
    request.mode = DAK_POLYGLOT_MODE_INSPECT;
    request.source = invalid_utf8;
    request.source_bytes = sizeof invalid_utf8;
    assert(dak_polyglot_analyze(&request, &result) == DAK_POLYGLOT_INVALID_SOURCE);
    memset(too_large, ' ', sizeof too_large);
    request.source = too_large;
    request.source_bytes = sizeof too_large;
    assert(dak_polyglot_analyze(&request, &result) == DAK_POLYGLOT_LIMIT_EXCEEDED);
}

static void test_sql_token_budget(void)
{
    dak_polyglot_result result;
    const size_t capacity = (size_t)DAK_POLYGLOT_MAX_TOKENS * 2u + 16u;
    char *source = (char *)malloc(capacity);
    size_t cursor = 0u;
    uint32_t index;
    assert(source != NULL);
    memcpy(source, "SELECT ", 7u);
    cursor = 7u;
    for (index = 0u; index < DAK_POLYGLOT_MAX_TOKENS; ++index) {
        source[cursor++] = '1';
        if (index + 1u < DAK_POLYGLOT_MAX_TOKENS) source[cursor++] = ',';
    }
    assert(cursor < capacity);
    source[cursor] = '\0';
    assert(analyze(DAK_POLYGLOT_FORMAT_SQL, DAK_POLYGLOT_MODE_PLAN_IR,
                   source, &result) == DAK_POLYGLOT_LIMIT_EXCEEDED);
    free(source);
}

static void test_execution_denied(void)
{
    dak_polyglot_result result;
    assert(analyze(DAK_POLYGLOT_FORMAT_JSON, DAK_POLYGLOT_MODE_EXECUTE,
                   "{\"enabled\":true}", &result) == DAK_POLYGLOT_POLICY_DENIED);
    assert(result.stage == DAK_POLYGLOT_STAGE_EXECUTION_DENIED);
    assert((result.possible_effects & DAK_POLYGLOT_EFFECT_CODE_EXECUTION) != 0u);
}

int main(void)
{
    test_html();
    test_sql();
    test_json();
    test_malbolge();
    test_limits_and_detection();
    test_sql_token_budget();
    test_execution_denied();
    puts("Duck polyglot intake contracts: OK");
    return 0;
}
