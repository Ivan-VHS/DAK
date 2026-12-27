/*
 * Purpose: inspect the current CPU and memory profile without changing host state.
 * Build/run: cmake --build build --target pytyliki-example-processor-profile
 * Expected marker: PYTYLIKI_EXAMPLE_PROCESSOR:PASS
 */
#include "processor.h"

#include <stdio.h>

int main(void) {
    pl_processor_snapshot snapshot;

    if (pl_processor_scan(&snapshot) != 0 || snapshot.base.logical_cpus == 0u) {
        fputs("processor scan failed or returned no logical CPUs\n", stderr);
        return 1;
    }

    printf("architecture=%s\n", snapshot.architecture);
    printf("vendor=%s\n", snapshot.base.vendor);
    printf("model=%s\n", snapshot.base.model);
    printf("logical_cpus=%u\n", snapshot.base.logical_cpus);
    printf("physical_memory_mib=%llu\n",
           (unsigned long long)snapshot.physical_memory_mib);
    puts("PYTYLIKI_EXAMPLE_PROCESSOR:PASS");
    return 0;
}
