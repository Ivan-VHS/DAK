/* Portable C11 host descriptor. It reports OS/architecture only; no serials. */
#include <stdio.h>
#include <string.h>
#if defined(_WIN32)
#  include <windows.h>
#else
#  include <sys/utsname.h>
#endif

static const char *arch_name(void) {
#if defined(_M_X64) || defined(__x86_64__) || defined(_M_AMD64)
    return "x86_64";
#elif defined(_M_ARM64) || defined(__aarch64__)
    return "arm64";
#elif defined(__arm__) || defined(_M_ARM)
    return "arm";
#elif defined(__i386__) || defined(_M_IX86)
    return "x86";
#else
    return "unknown";
#endif
}

static void json_string(const char *value) {
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)value; *p; ++p) {
        if (*p == '"' || *p == '\\') { putchar('\\'); putchar(*p); }
        else if (*p < 0x20) { printf("\\u%04x", (unsigned int)*p); }
        else putchar(*p);
    }
    putchar('"');
}

int main(void) {
    const char *os_name = "unknown";
    const char *release = "unknown";
#if defined(_WIN32)
    os_name = "windows";
    /* Version probing is intentionally omitted; avoid deprecated/manifest-sensitive APIs. */
    release = "native";
#elif defined(__APPLE__)
    os_name = "macos";
    struct utsname info;
    if (uname(&info) == 0) release = info.release;
#elif defined(__linux__)
    os_name = "linux";
    struct utsname info;
    if (uname(&info) == 0) release = info.release;
#endif
    printf("{\"platform\":"); json_string(os_name);
    printf(",\"arch\":"); json_string(arch_name());
    printf(",\"kernel_release\":"); json_string(release);
    printf(",\"device_mutations\":0}\n");
    return 0;
}