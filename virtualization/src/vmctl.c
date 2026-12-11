#include "dak/virtualization/vm_manager.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#include <process.h>
#include <windows.h>
#define access _access
#define PATH_SEPARATOR ';'
#define EXECUTE_ACCESS 0
#else
#include <unistd.h>
#define PATH_SEPARATOR ':'
#define EXECUTE_ACCESS X_OK
#endif

static int is_regular_file(const char *path)
{
    struct stat info;
    return path != NULL && stat(path, &info) == 0
#ifdef _WIN32
        && (info.st_mode & _S_IFREG) != 0;
#else
        && S_ISREG(info.st_mode);
#endif
}

static int has_path_separator(const char *path)
{
    return path != NULL && (strchr(path, '/') != NULL || strchr(path, '\\') != NULL);
}

static int executable_exists(const char *program)
{
    const char *path_env;
    char *path_copy;
    char *cursor;

    if (program == NULL || program[0] == '\0') return 0;
    if (has_path_separator(program)) return access(program, EXECUTE_ACCESS) == 0;

    path_env = getenv("PATH");
    if (path_env == NULL || path_env[0] == '\0') return 0;
    path_copy = (char *)malloc(strlen(path_env) + 1U);
    if (path_copy == NULL) return 0;
    (void)strcpy(path_copy, path_env);
    cursor = path_copy;

    while (cursor != NULL) {
        char *next = strchr(cursor, PATH_SEPARATOR);
        char candidate[4096];
        size_t directory_length;
        int written;

        if (next != NULL) *next++ = '\0';
        directory_length = strlen(cursor);
        if (directory_length == 0U) {
            cursor = next;
            continue;
        }
#ifdef _WIN32
        written = snprintf(candidate, sizeof(candidate), "%s\\%s.exe", cursor, program);
#else
        written = snprintf(candidate, sizeof(candidate), "%s/%s", cursor, program);
#endif
        if (written > 0 && (size_t)written < sizeof(candidate)
            && access(candidate, EXECUTE_ACCESS) == 0) {
            free(path_copy);
            return 1;
        }
#ifdef _WIN32
        written = snprintf(candidate, sizeof(candidate), "%s\\%s", cursor, program);
        if (written > 0 && (size_t)written < sizeof(candidate)
            && access(candidate, EXECUTE_ACCESS) == 0) {
            free(path_copy);
            return 1;
        }
#endif
        cursor = next;
    }

    free(path_copy);
    return 0;
}

#ifdef _WIN32
static int append_windows_argument(char *command_line, size_t capacity, size_t *used, const char *argument)
{
    size_t index;
    size_t backslashes = 0U;
    if (*used >= capacity) return 0;
    command_line[(*used)++] = '"';
    for (index = 0U; argument[index] != '\0'; ++index) {
        if (argument[index] == '\\') {
            ++backslashes;
            continue;
        }
        if (argument[index] == '"') {
            size_t emit = backslashes * 2U + 1U;
            while (emit-- > 0U) {
                if (*used + 1U >= capacity) return 0;
                command_line[(*used)++] = '\\';
            }
            if (*used + 1U >= capacity) return 0;
            command_line[(*used)++] = '"';
            backslashes = 0U;
            continue;
        }
        while (backslashes > 0U) {
            if (*used + 1U >= capacity) return 0;
            command_line[(*used)++] = '\\';
            --backslashes;
        }
        if (*used + 1U >= capacity) return 0;
        command_line[(*used)++] = argument[index];
    }
    backslashes *= 2U;
    while (backslashes-- > 0U) {
        if (*used + 1U >= capacity) return 0;
        command_line[(*used)++] = '\\';
    }
    if (*used + 2U >= capacity) return 0;
    command_line[(*used)++] = '"';
    command_line[(*used)++] = ' ';
    command_line[*used] = '\0';
    return 1;
}

static int run_program(char *const arguments[])
{
    char command_line[32768] = {0};
    size_t used = 0U;
    size_t index = 0U;
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits;
    HANDLE job;
    DWORD exit_code = 1U;

    while (arguments[index] != NULL) {
        if (!append_windows_argument(command_line, sizeof(command_line), &used, arguments[index])) {
            (void)fprintf(stderr, "command line is too long for Windows process creation\n");
            return 2;
        }
        ++index;
    }
    if (used > 0U) command_line[used - 1U] = '\0';

    (void)memset(&startup, 0, sizeof(startup));
    (void)memset(&process, 0, sizeof(process));
    (void)memset(&limits, 0, sizeof(limits));
    startup.cb = (DWORD)sizeof(startup);
    {
        HANDLE standard_input = GetStdHandle(STD_INPUT_HANDLE);
        HANDLE standard_output = GetStdHandle(STD_OUTPUT_HANDLE);
        HANDLE standard_error = GetStdHandle(STD_ERROR_HANDLE);
        if (standard_input != NULL && standard_input != INVALID_HANDLE_VALUE
            && standard_output != NULL && standard_output != INVALID_HANDLE_VALUE
            && standard_error != NULL && standard_error != INVALID_HANDLE_VALUE) {
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = standard_input;
            startup.hStdOutput = standard_output;
            startup.hStdError = standard_error;
        }
    }

    job = CreateJobObjectA(NULL, NULL);
    if (job == NULL) {
        (void)fprintf(stderr, "cannot create VM process job: Windows error %lu\n", (unsigned long)GetLastError());
        return 127;
    }
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, (DWORD)sizeof(limits))) {
        (void)fprintf(stderr, "cannot configure VM process job: Windows error %lu\n", (unsigned long)GetLastError());
        CloseHandle(job);
        return 127;
    }
    if (!CreateProcessA(arguments[0], command_line, NULL, NULL, TRUE,
            CREATE_SUSPENDED | CREATE_NEW_PROCESS_GROUP, NULL, NULL, &startup, &process)) {
        (void)fprintf(stderr, "cannot start %s: Windows error %lu\n",
            arguments[0], (unsigned long)GetLastError());
        CloseHandle(job);
        return 127;
    }
    if (!AssignProcessToJobObject(job, process.hProcess)) {
        (void)fprintf(stderr, "cannot attach VM to its cleanup job: Windows error %lu\n",
            (unsigned long)GetLastError());
        TerminateProcess(process.hProcess, 127U);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        CloseHandle(job);
        return 127;
    }
    (void)ResumeThread(process.hThread);
    (void)WaitForSingleObject(process.hProcess, INFINITE);
    (void)GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseHandle(job);
    return (int)exit_code;
}
#else
static int run_program(char *const arguments[])
{
    execvp(arguments[0], arguments);
    (void)fprintf(stderr, "cannot start %s: %s\n", arguments[0], strerror(errno));
    return errno == ENOENT ? 127 : 126;
}
#endif

static void print_usage(FILE *stream)
{
    (void)fprintf(stream,
        "DAK Virtualization Lab v1\n"
        "\n"
        "Commands:\n"
        "  dak-vmctl doctor\n"
        "  dak-vmctl launch --guest x86_64 --iso FILE [options]\n"
        "  dak-vmctl launch --guest arm64 --iso FILE --firmware FILE [options]\n"
        "  dak-vmctl android --avd NAME [--wipe-data | --persistent] [--emulator-bin FILE]\n"
        "  dak-vmctl android-list [--emulator-bin FILE]\n"
        "  dak-vmctl create-disk --path FILE.qcow2 --size 20G [--qemu-img-bin FILE]\n"
        "\n"
        "Launch options:\n"
        "  --disk FILE.qcow2       Existing virtual disk (qcow2)\n"
        "  --firmware FILE         UEFI firmware image (required for ARM64 ISO boot)\n"
        "  --ram MIB               Guest RAM, 512..131072 (default 2048)\n"
        "  --cpus COUNT            Guest vCPU count, 1..64 (default 2)\n"
        "  --accel auto|tcg|hardware (default auto; hardware where host/guest match)\n"
        "  --network               Enable isolated QEMU user-mode networking\n"
        "  --persistent            Write QEMU guest changes to the selected disk\n"
        "  --qemu-bin FILE         Explicit QEMU executable path\n"
        "\n"
        "Android options:\n"
        "  --wipe-data             Reset Android AVD userdata (destructive)\n"
        "  --persistent            Retain Android AVD guest disk changes instead of read-only test mode\n"
        "\n"
        "By default, network access is disabled and disk writes use QEMU snapshot mode.\n"
        "No host folders, USB devices, block devices or privileged drivers are passed through.\n");
}

static const char *take_value(int argc, char **argv, int *index)
{
    if (*index + 1 >= argc) return NULL;
    *index += 1;
    return argv[*index];
}

static int parse_unsigned(const char *text, unsigned int *value)
{
    char *end = NULL;
    unsigned long parsed;
    if (text == NULL || text[0] == '\0' || value == NULL) return 0;
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed > 131072UL) return 0;
    *value = (unsigned int)parsed;
    return 1;
}

static int valid_avd_name(const char *name)
{
    size_t index;
    const size_t length = name == NULL ? 0U : strlen(name);
    if (length == 0U || length > 64U) return 0;
    for (index = 0U; index < length; ++index) {
        const char ch = name[index];
        const int allowed =
            (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
            || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.';
        if (!allowed) return 0;
    }
    return 1;
}

static int valid_disk_size(const char *size)
{
    size_t index = 0U;
    size_t digits = 0U;
    if (size == NULL) return 0;
    while (size[index] >= '0' && size[index] <= '9') {
        if (index == 0U && size[index] == '0') return 0;
        ++index;
        ++digits;
    }
    if (digits == 0U || size[index] == '\0' || size[index + 1U] != '\0') return 0;
    if (size[index] != 'M' && size[index] != 'G' && size[index] != 'T'
        && size[index] != 'm' && size[index] != 'g' && size[index] != 't') return 0;
    return 1;
}

static const char *locate_android_emulator(void)
{
    static char candidate[4096];
    const char *sdk_root = getenv("ANDROID_SDK_ROOT");
    int written;

    if (sdk_root == NULL || sdk_root[0] == '\0') sdk_root = getenv("ANDROID_HOME");
    if (sdk_root != NULL && sdk_root[0] != '\0') {
#ifdef _WIN32
        written = snprintf(candidate, sizeof(candidate), "%s\\emulator\\emulator.exe", sdk_root);
#else
        written = snprintf(candidate, sizeof(candidate), "%s/emulator/emulator", sdk_root);
#endif
        if (written > 0 && (size_t)written < sizeof(candidate) && executable_exists(candidate))
            return candidate;
    }
#ifdef _WIN32
    {
        const char *local_app_data = getenv("LOCALAPPDATA");
        if (local_app_data != NULL && local_app_data[0] != '\0') {
            written = snprintf(candidate, sizeof(candidate),
                "%s\\Android\\Sdk\\emulator\\emulator.exe", local_app_data);
            if (written > 0 && (size_t)written < sizeof(candidate) && executable_exists(candidate))
                return candidate;
        }
    }
#else
    {
        const char *home = getenv("HOME");
        if (home != NULL && home[0] != '\0') {
#ifdef __APPLE__
            written = snprintf(candidate, sizeof(candidate), "%s/Library/Android/sdk/emulator/emulator", home);
#else
            written = snprintf(candidate, sizeof(candidate), "%s/Android/Sdk/emulator/emulator", home);
#endif
            if (written > 0 && (size_t)written < sizeof(candidate) && executable_exists(candidate))
                return candidate;
        }
    }
#endif
    return "emulator";
}

static int command_doctor(void)
{
    const char *android_emulator_path = locate_android_emulator();
    const int qemu_x86 = executable_exists("qemu-system-x86_64");
    const int qemu_arm = executable_exists("qemu-system-aarch64");
    const int qemu_img = executable_exists("qemu-img");
    const int android_emulator = executable_exists(android_emulator_path);
    (void)puts("DAK Virtualization Lab · host dependency check");
    (void)printf("%-24s %s\n", "qemu-system-x86_64", qemu_x86 ? "FOUND" : "NOT FOUND");
    (void)printf("%-24s %s\n", "qemu-system-aarch64", qemu_arm ? "FOUND" : "NOT FOUND");
    (void)printf("%-24s %s\n", "qemu-img", qemu_img ? "FOUND" : "NOT FOUND (optional)");
    (void)printf("%-24s %s\n", "Android Emulator", android_emulator ? android_emulator_path : "NOT FOUND (optional)");
    (void)puts("");
    (void)puts("Install at least one QEMU system target or Android Emulator.");
    (void)puts("Hardware acceleration is host/guest-architecture and OS dependent; TCG remains available.");
    return (qemu_x86 || qemu_arm || android_emulator) ? 0 : 1;
}

static int command_launch(int argc, char **argv)
{
    dak_vm_config config;
    dak_vm_command command;
    char error[DAK_VM_ERROR_CAP] = {0};
    int index;
    const char *guest = NULL;

    memset(&config, 0, sizeof(config));
    config.acceleration = DAK_VM_ACCEL_AUTO;
    config.memory_mib = 2048U;
    config.vcpus = 2U;
    config.test_mode = 1;

    for (index = 2; index < argc; ++index) {
        const char *value;
        const char *option = argv[index];
        if (strcmp(option, "--guest") == 0
            || strcmp(option, "--iso") == 0
            || strcmp(option, "--disk") == 0
            || strcmp(option, "--firmware") == 0
            || strcmp(option, "--ram") == 0
            || strcmp(option, "--cpus") == 0
            || strcmp(option, "--accel") == 0
            || strcmp(option, "--qemu-bin") == 0) {
            value = take_value(argc, argv, &index);
            if (value == NULL || value[0] == '\0') {
                (void)fprintf(stderr, "missing value for %s\n", option);
                return 2;
            }
            if (strcmp(option, "--guest") == 0) guest = value;
            else if (strcmp(option, "--iso") == 0) config.iso_path = value;
            else if (strcmp(option, "--disk") == 0) config.disk_path = value;
            else if (strcmp(option, "--firmware") == 0) config.firmware_path = value;
            else if (strcmp(option, "--qemu-bin") == 0) config.qemu_binary = value;
            else if (strcmp(option, "--ram") == 0) {
                if (!parse_unsigned(value, &config.memory_mib)) {
                    (void)fprintf(stderr, "invalid --ram value\n");
                    return 2;
                }
            } else if (strcmp(option, "--cpus") == 0) {
                if (!parse_unsigned(value, &config.vcpus)) {
                    (void)fprintf(stderr, "invalid --cpus value\n");
                    return 2;
                }
            } else if (strcmp(option, "--accel") == 0) {
                if (strcmp(value, "auto") == 0) config.acceleration = DAK_VM_ACCEL_AUTO;
                else if (strcmp(value, "tcg") == 0) config.acceleration = DAK_VM_ACCEL_SOFTWARE;
                else if (strcmp(value, "hardware") == 0) config.acceleration = DAK_VM_ACCEL_HARDWARE;
                else {
                    (void)fprintf(stderr, "invalid --accel value\n");
                    return 2;
                }
            }
        } else if (strcmp(option, "--network") == 0) {
            config.network_enabled = 1;
        } else if (strcmp(option, "--persistent") == 0) {
            config.test_mode = 0;
        } else {
            (void)fprintf(stderr, "unknown launch option: %s\n", option);
            return 2;
        }
    }

    if (guest != NULL && strcmp(guest, "x86_64") == 0) config.guest = DAK_VM_GUEST_X86_64;
    else if (guest != NULL && strcmp(guest, "arm64") == 0) config.guest = DAK_VM_GUEST_AARCH64;
    else {
        (void)fprintf(stderr, "--guest must be x86_64 or arm64\n");
        return 2;
    }
    if (!is_regular_file(config.iso_path)) {
        (void)fprintf(stderr, "ISO must refer to an existing regular file\n");
        return 2;
    }
    if (config.disk_path != NULL && !is_regular_file(config.disk_path)) {
        (void)fprintf(stderr, "disk image must refer to an existing regular file\n");
        return 2;
    }
    if (config.firmware_path != NULL && !is_regular_file(config.firmware_path)) {
        (void)fprintf(stderr, "firmware must refer to an existing regular file\n");
        return 2;
    }

    if (!dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))) {
        (void)fprintf(stderr, "VM configuration rejected: %s\n", error);
        return 2;
    }
    return run_program(command.argv);
}

static int command_android(int argc, char **argv, int list_only)
{
    const char *avd = NULL;
    const char *emulator = NULL;
    int wipe_data = 0;
    int persistent = 0;
    char *arguments[14];
    size_t count = 0U;
    int index;

    for (index = 2; index < argc; ++index) {
        if (strcmp(argv[index], "--avd") == 0) {
            avd = take_value(argc, argv, &index);
        } else if (strcmp(argv[index], "--emulator-bin") == 0) {
            emulator = take_value(argc, argv, &index);
        } else if (strcmp(argv[index], "--wipe-data") == 0) {
            wipe_data = 1;
        } else if (strcmp(argv[index], "--persistent") == 0) {
            persistent = 1;
        } else {
            (void)fprintf(stderr, "unknown Android option: %s\n", argv[index]);
            return 2;
        }
    }

    if (emulator == NULL) emulator = locate_android_emulator();
    if (!list_only && !valid_avd_name(avd)) {
        (void)fprintf(stderr, "AVD name is missing or contains unsupported characters\n");
        return 2;
    }
    arguments[count++] = (char *)emulator;
    if (list_only == 1) {
        arguments[count++] = (char *)"-list-avds";
    } else {
        char *avd_argument;
        const size_t length = strlen(avd);
        avd_argument = (char *)malloc(length + 2U);
        if (avd_argument == NULL) return 3;
        avd_argument[0] = '@';
        (void)memcpy(avd_argument + 1, avd, length + 1U);
        arguments[count++] = avd_argument;
        arguments[count++] = (char *)"-accel";
        arguments[count++] = (char *)"auto";
        arguments[count++] = (char *)"-gpu";
        arguments[count++] = (char *)"auto";
        arguments[count++] = (char *)"-no-snapshot";
        arguments[count++] = (char *)"-no-boot-anim";
        if (wipe_data) {
            arguments[count++] = (char *)"-wipe-data";
        } else if (!persistent) {
            arguments[count++] = (char *)"-read-only";
        }
    }
    arguments[count] = NULL;

    if (!executable_exists(emulator)) {
        (void)fprintf(stderr, "Android Emulator was not found. Add <Android SDK>/emulator to PATH or pass --emulator-bin.\n");
        if (!list_only) free(arguments[1]);
        return 127;
    }
    {
        const int status = run_program(arguments);
        if (list_only != 1) free(arguments[1]);
        return status;
    }
}

static int command_create_disk(int argc, char **argv)
{
    const char *path = NULL;
    const char *size = NULL;
    const char *qemu_img = "qemu-img";
    char *arguments[8];
    int index;

    for (index = 2; index < argc; ++index) {
        if (strcmp(argv[index], "--path") == 0) path = take_value(argc, argv, &index);
        else if (strcmp(argv[index], "--size") == 0) size = take_value(argc, argv, &index);
        else if (strcmp(argv[index], "--qemu-img-bin") == 0) qemu_img = take_value(argc, argv, &index);
        else {
            (void)fprintf(stderr, "unknown create-disk option: %s\n", argv[index]);
            return 2;
        }
    }
    if (path == NULL || path[0] == '\0' || !valid_disk_size(size)) {
        (void)fprintf(stderr, "create-disk requires --path FILE and --size such as 20G\n");
        return 2;
    }
    if (strchr(path, ',') != NULL || strchr(path, '\n') != NULL || strchr(path, '\r') != NULL) {
        (void)fprintf(stderr, "disk path cannot contain commas or line breaks\n");
        return 2;
    }
    if (access(path, 0) == 0) {
        (void)fprintf(stderr, "refusing to overwrite an existing disk image\n");
        return 2;
    }
    if (!executable_exists(qemu_img)) {
        (void)fprintf(stderr, "qemu-img was not found; install QEMU or pass --qemu-img-bin\n");
        return 127;
    }
    arguments[0] = (char *)qemu_img;
    arguments[1] = (char *)"create";
    arguments[2] = (char *)"-f";
    arguments[3] = (char *)"qcow2";
    arguments[4] = (char *)path;
    arguments[5] = (char *)size;
    arguments[6] = NULL;
    return run_program(arguments);
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage(stdout);
        return argc < 2 ? 2 : 0;
    }
    if (strcmp(argv[1], "doctor") == 0) return command_doctor();
    if (strcmp(argv[1], "launch") == 0) return command_launch(argc, argv);
    if (strcmp(argv[1], "android") == 0) return command_android(argc, argv, 0);
    if (strcmp(argv[1], "android-list") == 0) return command_android(argc, argv, 1);
    if (strcmp(argv[1], "create-disk") == 0) return command_create_disk(argc, argv);

    (void)fprintf(stderr, "unknown command: %s\n", argv[1]);
    print_usage(stderr);
    return 2;
}
