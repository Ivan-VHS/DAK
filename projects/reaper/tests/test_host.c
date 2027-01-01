#include "reaper/host.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

static void join_path(char *output, size_t capacity,
                      const char *directory, const char *name) {
#ifdef _WIN32
    const int count = snprintf(output, capacity, "%s\\%s", directory, name);
#else
    const int count = snprintf(output, capacity, "%s/%s", directory, name);
#endif
    assert(count > 0 && (size_t)count < capacity);
}

static void test_sha256(void) {
    static const char expected[] =
        "ba7816bf8f01cfea414140de5dae2223"
        "b00361a396177a9cb410ff61f20015ad";
    char actual[65];
    ReaperHostError error;
    assert(reaper_host_sha256_bytes("abc", 3u, actual, &error) == REAPER_HOST_OK);
    assert(strcmp(actual, expected) == 0);
}

static void test_files(const char *directory) {
    char path[REAPER_HOST_PATH_MAX];
    char readback[64] = {0};
    char digest[65];
    size_t read_count = 0u;
    ReaperHostFileInfo info;
    ReaperHostError error;
    static const char payload[] = "Reaper native host API";

    join_path(path, sizeof path, directory, "host-api-data.bin");
    assert(reaper_host_write_atomic(path, payload, sizeof payload - 1u, &error) == REAPER_HOST_OK);
    assert(reaper_host_path_info(path, &info, &error) == REAPER_HOST_OK);
    assert(info.exists && info.is_regular_file && !info.is_symlink);
    assert(info.size_bytes == sizeof payload - 1u);
    assert(reaper_host_read_bytes(path, 7u, 6u, (unsigned char *)readback,
                                  sizeof readback, &read_count, &error) == REAPER_HOST_OK);
    assert(read_count == 6u && memcmp(readback, "native", 6u) == 0);
    assert(reaper_host_read_bytes(path, 0u, sizeof readback, (unsigned char *)readback,
                                  4u, &read_count, &error) == REAPER_HOST_INVALID_ARGUMENT);
    assert(reaper_host_sha256_file(path, digest, &error) == REAPER_HOST_OK);
    assert(strlen(digest) == 64u);
}

static void test_inspection(const char *directory) {
    char path[REAPER_HOST_PATH_MAX];
    unsigned char elf_header[64] = {0};
    unsigned char pe_file[90] = {0};
    ReaperHostBinaryInfo info;
    ReaperHostError error;

    join_path(path, sizeof path, directory, "host-api-test.elf");
    elf_header[0] = 0x7fu;
    elf_header[1] = 'E';
    elf_header[2] = 'L';
    elf_header[3] = 'F';
    elf_header[4] = 2u;
    elf_header[5] = 1u;
    elf_header[6] = 1u;
    elf_header[16] = 2u;
    elf_header[18] = 62u;
    assert(reaper_host_write_atomic(path, elf_header, sizeof elf_header, &error) == REAPER_HOST_OK);
    assert(reaper_host_inspect_executable(path, &info, &error) == REAPER_HOST_OK);
    assert(info.format == REAPER_HOST_FORMAT_ELF64);
    assert(info.architecture == REAPER_HOST_ARCH_X86_64);
    assert(info.machine == 62u);
    assert(strlen(info.sha256) == 64u);

    join_path(path, sizeof path, directory, "host-api-test.exe");
    pe_file[0] = 'M';
    pe_file[1] = 'Z';
    pe_file[0x3c] = 64u;
    pe_file[64] = 'P';
    pe_file[65] = 'E';
    pe_file[68] = 0x64u;
    pe_file[69] = 0x86u;
    pe_file[88] = 0x0bu;
    pe_file[89] = 0x02u;
    assert(reaper_host_write_atomic(path, pe_file, sizeof pe_file, &error) == REAPER_HOST_OK);
    assert(reaper_host_inspect_executable(path, &info, &error) == REAPER_HOST_OK);
    assert(info.format == REAPER_HOST_FORMAT_PE32_PLUS);
    assert(info.architecture == REAPER_HOST_ARCH_X86_64);
    assert(info.machine == 0x8664u);
}

static void test_program_lookup(void) {
    char path[REAPER_HOST_PATH_MAX];
    ReaperHostError error;
#ifdef _WIN32
    const char *program = "cmake";
#else
    const char *program = "cmake";
#endif
    assert(reaper_host_find_program(program, path, sizeof path, &error) == REAPER_HOST_OK);
    assert(path[0] != '\0');
    assert(reaper_host_find_program("reaper-host-program-that-does-not-exist",
                                    path, sizeof path, &error) == REAPER_HOST_NOT_FOUND);
}

static void test_child_process(const char *self) {
    const char *arguments[2];
    ReaperHostProcess process;
    ReaperHostError error;
    ReaperHostStatus status;
    arguments[0] = self;
    arguments[1] = "--host-child";
    assert(reaper_host_process_spawn(arguments, 2u, NULL, &process, &error) == REAPER_HOST_OK);
    status = reaper_host_process_wait(&process, 5000u, &error);
    assert(status == REAPER_HOST_OK);
    assert(process.running == 0);
    assert(process.exit_code == 23);
    reaper_host_process_close(&process);
}

int main(int argc, char **argv) {
    char directory[REAPER_HOST_PATH_MAX];
    if (argc == 2 && strcmp(argv[1], "--host-child") == 0) return 23;
#ifdef _WIN32
    {
        DWORD count = GetTempPathA((DWORD)sizeof directory, directory);
        assert(count > 0u && count < sizeof directory);
    }
#else
    (void)snprintf(directory, sizeof directory, "/tmp");
#endif
    assert(reaper_host_api_version() == REAPER_HOST_API_VERSION);
    test_sha256();
    test_files(directory);
    test_inspection(directory);
    test_program_lookup();
    test_child_process(argv[0]);
    puts("Reaper native Host API v1 tests passed.");
    return 0;
}
