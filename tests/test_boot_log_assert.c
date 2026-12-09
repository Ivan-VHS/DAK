#ifdef NDEBUG
#undef NDEBUG
#endif

#include "boot_log_assert.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static FILE *make_log(const char *contents) {
    FILE *log = tmpfile();
    assert(log != NULL);
    assert(fputs(contents, log) >= 0);
    rewind(log);
    return log;
}

static void test_success_and_all_required_markers(void) {
    dak_boot_log_policy policy = {0};
    dak_boot_log_result result;
    FILE *log;
    policy.required[0] = "gdt=owned";
    policy.required[1] = "DAK_BOOT_OK stage=1";
    policy.required_count = 2U;
    policy.forbidden[0] = "DAK_BOOT_ERROR";
    policy.forbidden[1] = "DAK_EXCEPTION";
    policy.forbidden_count = 2U;
    log = make_log("gdt=owned tss=loaded\nDAK_BOOT_OK stage=1 handoff=v1\n");
    assert(dak_boot_log_validate(log, &policy, &result) == DAK_BOOT_LOG_OK);
    assert(result.line_count == 2U);
    assert(fclose(log) == 0);
}

static void test_missing_marker_is_pending(void) {
    dak_boot_log_policy policy = {0};
    dak_boot_log_result result;
    FILE *log;
    policy.required[0] = "DAK_BOOT_OK stage=1";
    policy.required_count = 1U;
    log = make_log("DAK_BOOT begin\n");
    assert(dak_boot_log_validate(log, &policy, &result) == DAK_BOOT_LOG_MISSING_REQUIRED);
    assert(result.missing_required_index == 0U);
    assert(fclose(log) == 0);
}

static void test_forbidden_marker_is_case_insensitive(void) {
    dak_boot_log_policy policy = {0};
    dak_boot_log_result result;
    FILE *log;
    policy.required[0] = "DAK_BOOT_OK stage=1";
    policy.required_count = 1U;
    policy.forbidden[0] = "DAK_EXCEPTION";
    policy.forbidden_count = 1U;
    log = make_log("dak_exception vector=14\nDAK_BOOT_OK stage=1\n");
    assert(dak_boot_log_validate(log, &policy, &result) == DAK_BOOT_LOG_FORBIDDEN_FOUND);
    assert(result.forbidden_index == 0U && result.forbidden_line == 1U);
    assert(fclose(log) == 0);
}

static void test_invalid_policy_is_rejected(void) {
    dak_boot_log_policy policy = {0};
    dak_boot_log_result result;
    FILE *log = make_log("DAK_BOOT_OK stage=1\n");
    policy.required_count = DAK_BOOT_LOG_MAX_MARKERS + 1U;
    assert(dak_boot_log_validate(log, &policy, &result) == DAK_BOOT_LOG_INVALID_ARGUMENT);
    assert(fclose(log) == 0);
}

static void test_unbounded_serial_line_is_rejected(void) {
    dak_boot_log_policy policy = {0};
    dak_boot_log_result result;
    FILE *log = tmpfile();
    assert(log != NULL);
    policy.required[0] = "DAK_BOOT_OK stage=1";
    policy.required_count = 1U;
    for (size_t index = 0U; index < 5000U; ++index) assert(fputc('A', log) != EOF);
    assert(fputc('\n', log) != EOF);
    rewind(log);
    assert(dak_boot_log_validate(log, &policy, &result) == DAK_BOOT_LOG_LINE_TOO_LONG);
    assert(fclose(log) == 0);
}

int main(void) {
    test_success_and_all_required_markers();
    test_missing_marker_is_pending();
    test_forbidden_marker_is_case_insensitive();
    test_invalid_policy_is_rejected();
    test_unbounded_serial_line_is_rejected();
    puts("DAK boot log assertion tests passed");
    return 0;
}
