#include "aether_power.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static void print_snapshot(const pl_aether_snapshot *snapshot) {
    const char *source = "unknown";
    if ((snapshot->flags & PL_AETHER_FLAG_AC_ONLINE) != 0U) source = "ac";
    else if ((snapshot->flags & PL_AETHER_FLAG_ON_BATTERY) != 0U) source = "battery";

    printf("{\"schema\":\"pytyliki.aether-power.v1\","
           "\"abi_version\":%u,"
           "\"sample_monotonic_ns\":\"%" PRIu64 "\","
           "\"power_source\":\"%s\","
           "\"battery_present\":%s,"
           "\"battery_percent\":",
           snapshot->abi_version, snapshot->sample_monotonic_ns, source,
           (snapshot->flags & PL_AETHER_FLAG_BATTERY_PRESENT) != 0U ? "true" : "false");
    if ((snapshot->flags & PL_AETHER_FLAG_BATTERY_PERCENT_VALID) != 0U)
        printf("%u", snapshot->battery_percent);
    else
        printf("null");
    printf(",\"battery_discharge_uw\":");
    if ((snapshot->flags & PL_AETHER_FLAG_DISCHARGE_POWER_VALID) != 0U)
        printf("\"%" PRIu64 "\"", snapshot->power_battery_discharge_uw);
    else
        printf("null");
    printf(",\"online_cpu_count\":");
    if ((snapshot->flags & PL_AETHER_FLAG_CPU_COUNT_VALID) != 0U)
        printf("%u", snapshot->online_cpu_count);
    else
        printf("null");
    printf(",\"flags\":%u}\n", snapshot->flags);
}

int main(int argc, char **argv) {
    pl_aether_snapshot snapshot;
    pl_aether_status status;
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
                      strcmp(argv[1], "-h") == 0)) {
        puts("Usage: pytyliki-aetherctl --snapshot --json");
        puts("Collects read-only host power and online-CPU telemetry.");
        return 0;
    }
    if (argc != 3 || strcmp(argv[1], "--snapshot") != 0 ||
        strcmp(argv[2], "--json") != 0) {
        fputs("error: expected --snapshot --json (or --help)\n", stderr);
        return 2;
    }
    status = pl_aether_power_collect(&snapshot);
    if (status != PL_AETHER_OK) {
        fprintf(stderr, "error: power telemetry: %s\n", pl_aether_status_name(status));
        return 1;
    }
    print_snapshot(&snapshot);
    return ferror(stdout) ? 1 : 0;
}
