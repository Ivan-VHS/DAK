#ifndef DAK_X86_64_POWER_DISCOVERY_H
#define DAK_X86_64_POWER_DISCOVERY_H

#include "dak/power_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Read-only CPUID discovery. It records hardware features but never grants
 * the power-control capability or writes a model-specific register.
 */
DakProcessorStatus dak_x86_64_power_discover(
    DakProcessorPowerRuntime *runtime
);

#ifdef __cplusplus
}
#endif

#endif
