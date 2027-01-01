#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "dak/native/system_adapter.h"
#include "dak/native/diagnostics_redact.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static DakNativeSystemAdapterV1 adapter;
static const DakNativePrincipalV1 owner = {4242U, 7U};

static void write_file(const char *path, const void *data, size_t size) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    assert(write(fd, data, size) == (ssize_t)size);
    assert(close(fd) == 0);
}

static void test_process_and_clock(const char *root) {
    DakNativeSystemAdapterConfigV1 cfg = {DAK_NATIVE_SYSTEM_ADAPTER_ABI, sizeof(cfg), root, owner,
        DAK_SYSTEM_CAP_PROCESS_INSPECT | DAK_SYSTEM_CAP_CLOCK, 0U, 4096U};
    DakSystemError error = {0};
    assert(dak_native_system_adapter_init(&adapter, &cfg, &error) == DAK_SYSTEM_OK);
    DakNativeSystemSnapshotV1 snap = {0};
    size_t out = 0U;
    assert(dak_native_system_program_execute(&adapter, &owner, "sysinfo-snapshot", 0U, NULL, 0U,
        &snap, sizeof(snap), &out, &error) == DAK_SYSTEM_OK);
    assert(snap.process_id == (uint64_t)(unsigned long)getpid());
    assert(snap.monotonic_ns > 0U && snap.realtime_ns > 0U);
    assert(dak_native_system_program_execute(&adapter, &owner, "sysinfo-snapshot",
        DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE, NULL, 0U,
        &snap, sizeof(snap), &out, &error) == DAK_SYSTEM_ACCESS_DENIED);
    DakNativeClockJitterRequestV1 req = {32U, 0U};
    DakNativeClockJitterResultV1 result = {0};
    assert(dak_native_system_program_execute(&adapter, &owner, "clock-jitter", 0U, &req, sizeof(req),
        &result, sizeof(result), &out, &error) == DAK_SYSTEM_OK);
    assert(result.samples == 31U && result.minimum_delta_ns <= result.average_delta_ns &&
           result.average_delta_ns <= result.maximum_delta_ns);
    DakNativePrincipalV1 impostor = {4243U, 7U};
    assert(dak_native_system_program_execute(&adapter, &impostor, "sysinfo-snapshot", 0U, NULL, 0U,
        &snap, sizeof(snap), &out, &error) == DAK_SYSTEM_ACCESS_DENIED);
    dak_native_system_adapter_destroy(&adapter);
}

static void test_sandbox_read_and_write(const char *root) {
    char path[512], linkpath[512], outside[512];
    const unsigned char elf[] = {0x7f, 'E', 'L', 'F', 2, 1, 1, 0};
    snprintf(path, sizeof(path), "%s/sample.elf", root);
    write_file(path, elf, sizeof(elf));
    snprintf(outside, sizeof(outside), "%s/escaped", root);
    write_file(outside, "outside", 7U);
    DakNativeSystemAdapterConfigV1 cfg = {DAK_NATIVE_SYSTEM_ADAPTER_ABI, sizeof(cfg), root, owner,
        DAK_SYSTEM_CAP_PROCESS_INSPECT | DAK_SYSTEM_CAP_CLOCK | DAK_SYSTEM_CAP_FS_HANDLE |
        DAK_SYSTEM_CAP_FS_READ | DAK_SYSTEM_CAP_FS_WRITE,
        DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE | DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE, 4096U};
    DakSystemError error = {0};
    assert(dak_native_system_adapter_init(&adapter, &cfg, &error) == DAK_SYSTEM_OK);
    DakNativeFsPathRequestV1 read_req = {10U, "sample.elf"};
    DakNativeFileMagicResultV1 magic = {0};
    size_t out = 0U;
    assert(dak_native_system_program_execute(&adapter, &owner, "file-magic-db", 0U, &read_req,
        sizeof(read_req), &magic, sizeof(magic), &out, &error) == DAK_SYSTEM_OK);
    assert(magic.kind == DAK_NATIVE_FILE_ELF && strcmp(magic.type, "ELF") == 0);
    DakNativeFsPathRequestV1 traversal = {10U, "../escaped"};
    assert(dak_native_system_program_execute(&adapter, &owner, "file-magic-db", 0U, &traversal,
        sizeof(traversal), &magic, sizeof(magic), &out, &error) != DAK_SYSTEM_OK);
    snprintf(linkpath, sizeof(linkpath), "%s/host-link", root);
    assert(symlink("/etc/passwd", linkpath) == 0);
    DakNativeFsPathRequestV1 symlink_req = {9U, "host-link"};
    assert(dak_native_system_program_execute(&adapter, &owner, "file-magic-db", 0U, &symlink_req,
        sizeof(symlink_req), &magic, sizeof(magic), &out, &error) != DAK_SYSTEM_OK);
    DakNativeAtomicWriteRequestV1 request = {0};
    request.path_bytes = 11U;
    request.data_bytes = 12U;
    memcpy(request.path, "created.txt", 12U);
    memcpy(request.data, "duck-native", 11U);
    uint64_t written = 0U;
    assert(dak_native_system_program_execute(&adapter, &owner, "atomic-write", 0U, &request,
        sizeof(request), &written, sizeof(written), &out, &error) == DAK_SYSTEM_ACCESS_DENIED);
    assert(dak_native_system_program_execute(&adapter, &owner, "atomic-write",
        DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE, &request,
        sizeof(request), &written, sizeof(written), &out, &error) == DAK_SYSTEM_OK);
    assert(written == 12U);
    snprintf(path, sizeof(path), "%s/created.txt", root);
    int fd = open(path, O_RDONLY);
    assert(fd >= 0);
    char content[16] = {0};
    assert(read(fd, content, sizeof(content)) == 12);
    close(fd);
    assert(memcmp(content, "duck-native", 11U) == 0);
    request.data[0] = 'X';
    assert(dak_native_system_program_execute(&adapter, &owner, "atomic-write", DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE, &request,
        sizeof(request), &written, sizeof(written), &out, &error) == DAK_SYSTEM_HOST_FAILURE);

    /* Replacement is a separate, explicit effect and only accepts a regular file. */
    snprintf(path, sizeof(path), "%s/replace.txt", root);
    write_file(path, "old-value", 9U);
    memset(&request, 0, sizeof(request));
    request.path_bytes = 11U;
    request.data_bytes = 11U;
    memcpy(request.path, "replace.txt", 12U);
    memcpy(request.data, "new-content", 11U);
    assert(dak_native_system_program_execute(&adapter, &owner, "atomic-write",
        DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE, &request, sizeof(request),
        &written, sizeof(written), &out, &error) == DAK_SYSTEM_OK);
    assert(written == 11U);
    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    memset(content, 0, sizeof(content));
    assert(read(fd, content, sizeof(content)) == 11);
    close(fd);
    assert(memcmp(content, "new-content", 11U) == 0);

    /* Reject a symlink target instead of following it. */
    memset(&request, 0, sizeof(request));
    request.path_bytes = 9U;
    request.data_bytes = 3U;
    memcpy(request.path, "host-link", 10U);
    memcpy(request.data, "bad", 3U);
    assert(dak_native_system_program_execute(&adapter, &owner, "atomic-write",
        DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE, &request, sizeof(request),
        &written, sizeof(written), &out, &error) == DAK_SYSTEM_ACCESS_DENIED);

    assert(dak_native_system_program_execute(&adapter, &owner, "tmp-reaper", 0U, NULL, 0U,
        &written, sizeof(written), &out, &error) == DAK_SYSTEM_UNKNOWN_OPERATION);
    dak_native_system_adapter_destroy(&adapter);
}

static void test_environment_redaction(void) {
    static const unsigned char environment[] =
        "HOME=/home/user\0PATH=/usr/bin\0TOKEN=top-secret-token\0"
        "DATABASE_URL=postgres://admin:password@db/private\0";
    char output[512] = {0};
    size_t output_bytes = 0U;
    assert(dak_diagnostics_redact_environment_v1(
        environment, sizeof(environment) - 1U, output, sizeof(output),
        &output_bytes) == DAK_DIAGNOSTICS_REDACT_OK);
    assert(output_bytes == strlen(output));
    assert(strstr(output, "HOME=[REDACTED]\n") != NULL);
    assert(strstr(output, "TOKEN=[REDACTED]\n") != NULL);
    assert(strstr(output, "DATABASE_URL=[REDACTED]\n") != NULL);
    assert(strstr(output, "top-secret-token") == NULL);
    assert(strstr(output, "postgres://") == NULL);
    assert(strstr(output, "/home/user") == NULL);

    char too_small[4] = {'x', 'x', 'x', 'x'};
    assert(dak_diagnostics_redact_environment_v1(
        environment, sizeof(environment) - 1U, too_small, sizeof(too_small),
        &output_bytes) == DAK_DIAGNOSTICS_REDACT_OUTPUT_TOO_SMALL);
    assert(too_small[0] == '\0');

    static const unsigned char malformed[] = "NOT_AN_ASSIGNMENT\0";
    assert(dak_diagnostics_redact_environment_v1(
        malformed, sizeof(malformed) - 1U, output, sizeof(output),
        &output_bytes) == DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT);
    assert(output[0] == '\0');

    char overlapping[] = "PRIVATE_VALUE=secret\0";
    assert(dak_diagnostics_redact_environment_v1(
        overlapping, sizeof(overlapping), overlapping, sizeof(overlapping),
        &output_bytes) == DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT);
}

int main(void) {
    char template[] = "/tmp/duck-native-adapter-XXXXXX";
    char *root = mkdtemp(template);
    assert(root != NULL);
    test_process_and_clock(root);
    test_sandbox_read_and_write(root);
    test_environment_redaction();
    char path[512];
    snprintf(path, sizeof(path), "%s/sample.elf", root); unlink(path);
    snprintf(path, sizeof(path), "%s/escaped", root); unlink(path);
    snprintf(path, sizeof(path), "%s/host-link", root); unlink(path);
    snprintf(path, sizeof(path), "%s/created.txt", root); unlink(path);
    snprintf(path, sizeof(path), "%s/replace.txt", root); unlink(path);
    assert(rmdir(root) == 0);
    puts("Duck native system adapter tests passed");
    return 0;
}
