#include "dak/system_layer.h"

#define LBIT(id) DAK_SYSTEM_LAYER_BIT(id)
#define CAP_BOOT (DAK_CAP_FIRMWARE_READ | DAK_CAP_BOOT_MEASURE)
#define CAP_EXEC (DAK_CAP_CPU_INIT | DAK_CAP_MEMORY_MAP)
#define CAP_SCHED (DAK_CAP_CPU_INIT | DAK_CAP_SCHEDULER)
#define CAP_MEMORY (DAK_CAP_MEMORY_MAP | DAK_CAP_MEMORY_ALLOC)
#define CAP_HAL (DAK_CAP_DEVICE_ENUM | DAK_CAP_HARDWARE_INSPECT)
#define CAP_DRIVER DAK_CAP_DRIVER_BIND
#define CAP_VFS (DAK_CAP_FILESYSTEM_MOUNT | DAK_CAP_BLOCK_IO)
#define CAP_INIT (DAK_CAP_SERVICE_CONTROL | DAK_CAP_PROCESS_ISOLATE)
#define CAP_SECURITY DAK_CAP_PROCESS_ISOLATE
#define CAP_ABI DAK_CAP_SYSCALL_DISPATCH
#define CAP_NET DAK_CAP_NETWORK_ACCESS
#define CAP_GFX DAK_CAP_DISPLAY_PRESENT
#define CAP_PKG DAK_CAP_PACKAGE_INSTALL
#define CAP_RESCUE DAK_CAP_RECOVERY_WRITE
#define CAP_PART DAK_CAP_STORAGE_PARTITION
#define CAP_DEPLOY (DAK_CAP_SYSTEM_DEPLOY | DAK_CAP_RECOVERY_WRITE)
#define CAP_DETECT (DAK_CAP_DEVICE_ENUM | DAK_CAP_HARDWARE_INSPECT)
#define CAP_OOBE DAK_CAP_USER_CONFIGURATION
#define CAP_QA DAK_CAP_QA_EXECUTE
#define CAP_STRESS DAK_CAP_FAULT_INJECT
#define CAP_SECURE DAK_CAP_SECURE_VERIFY
#define CAP_BUILD DAK_CAP_BUILD_RELEASE

static const dak_system_layer_descriptor LAYERS[DAK_SYSTEM_LAYER_COUNT] = {
    { DAK_LAYER_FIRMWARE, DAK_PILLAR_BOOT_FIRMWARE, DAK_MATURITY_SPECIFIED, 0u,
      CAP_BOOT, "firmware", "Firmware & GPT handoff", "DAK Boot",
      "Validated firmware handoff, UEFI tables and GPT metadata contracts.",
      "Direct firmware-owned partition mutation and a native EFI stub are not claimed." },
    { DAK_LAYER_BOOTSTRAP, DAK_PILLAR_BOOT_FIRMWARE, DAK_MATURITY_BUILD_INTEGRATED,
      LBIT(DAK_LAYER_FIRMWARE), CAP_EXEC, "bootstrap", "Early bootstrap",
      "DAK Boot", "Limine handoff validation, early kernel entry and boot trace.",
      "The current image uses the pinned Limine path; it is not the sample long-mode jump stub." },
    { DAK_LAYER_SCHEDULER_SMP, DAK_PILLAR_KERNEL_EXECUTION, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_BOOTSTRAP) | LBIT(DAK_LAYER_MEMORY) | LBIT(DAK_LAYER_DABI64_SYSCALL),
      CAP_SCHED, "scheduler-smp", "Scheduler & SMP policy", "DAK Kernel",
      "Bounded CPU/thread scheduling policy, affinity and lifecycle contracts.",
      "Host-tested scheduler code is not proof of AP startup or a booted SMP scheduler." },
    { DAK_LAYER_MEMORY, DAK_PILLAR_KERNEL_EXECUTION, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_BOOTSTRAP), CAP_MEMORY, "memory", "Physical & virtual memory",
      "DAK Kernel", "Memory-map validation, frame allocation and page-table contracts.",
      "The Stage 1 image does not yet expose a complete user-space virtual-memory lifecycle." },
    { DAK_LAYER_HAL_BUS, DAK_PILLAR_DEVICE_FABRIC, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_FIRMWARE) | LBIT(DAK_LAYER_BOOTSTRAP) | LBIT(DAK_LAYER_MEMORY),
      CAP_HAL, "hal-bus", "HAL & bus fabric", "DAK Device Fabric",
      "Read-only PCI/ACPI inventory and resource-description contracts.",
      "Enumeration does not imply that every discovered device has a working driver." },
    { DAK_LAYER_BASE_DRIVERS, DAK_PILLAR_DEVICE_FABRIC, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_HAL_BUS) | LBIT(DAK_LAYER_MEMORY), CAP_DRIVER,
      "base-drivers", "Base driver contracts", "DAK Device Fabric",
      "Device registry, driver binding and framebuffer handoff boundaries.",
      "NVMe queues, MSI-X activation and vendor GPU acceleration are not hardware-qualified." },
    { DAK_LAYER_VFS, DAK_PILLAR_SERVICE_STORAGE, DAK_MATURITY_POLICY_IMPLEMENTED,
      LBIT(DAK_LAYER_MEMORY) | LBIT(DAK_LAYER_BASE_DRIVERS), CAP_VFS,
      "vfs", "VFS & filesystem boundary", "DAK Storage",
      "Path safety, bounded storage accounting and filesystem adapter contracts.",
      "A RAM VFS or storage policy is not a persistent on-disk filesystem driver." },
    { DAK_LAYER_SERVICE_SUPERVISOR, DAK_PILLAR_SERVICE_STORAGE, DAK_MATURITY_SPECIFIED,
      LBIT(DAK_LAYER_SCHEDULER_SMP) | LBIT(DAK_LAYER_VFS) |
      LBIT(DAK_LAYER_SECURITY) | LBIT(DAK_LAYER_DABI64_SYSCALL),
      CAP_INIT, "service-supervisor", "Init & service supervisor", "DAK Services",
      "Dependency-ordered service graph, restart policy and bounded lifecycle.",
      "A complete PID 1 process supervisor is not yet connected to the Stage 1 kernel." },
    { DAK_LAYER_SECURITY, DAK_PILLAR_KERNEL_EXECUTION, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_MEMORY), CAP_SECURITY, "security", "Capability & isolation core",
      "DAK Security", "Deny-by-default capability ledger and bounded isolation policy.",
      "Sandbox policy is not equivalent to a fully enforced process isolation boundary." },
    { DAK_LAYER_DABI64_SYSCALL, DAK_PILLAR_KERNEL_EXECUTION, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_BOOTSTRAP) | LBIT(DAK_LAYER_MEMORY) | LBIT(DAK_LAYER_SECURITY),
      CAP_ABI, "dabi64-syscall", "DABI64 syscall boundary", "DAK ABI",
      "Versioned syscall descriptors, argument bounds and ReaperSystem operation ownership.",
      "Host ABI conformance does not prove every syscall is live-dispatched by the booted kernel." },
    { DAK_LAYER_NETWORK, DAK_PILLAR_NETWORK_EXPERIENCE, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_BASE_DRIVERS) | LBIT(DAK_LAYER_SERVICE_SUPERVISOR) |
      LBIT(DAK_LAYER_DABI64_SYSCALL), CAP_NET, "network", "Network stack",
      "DAK Network", "IPv4/UDP/firewall policy and explicit network capability admission.",
      "No complete NIC DMA datapath or DHCP client is claimed by this layer." },
    { DAK_LAYER_GRAPHICS, DAK_PILLAR_NETWORK_EXPERIENCE, DAK_MATURITY_POLICY_IMPLEMENTED,
      LBIT(DAK_LAYER_BASE_DRIVERS) | LBIT(DAK_LAYER_SERVICE_SUPERVISOR) |
      LBIT(DAK_LAYER_DABI64_SYSCALL), CAP_GFX, "graphics", "Display & compositor",
      "Mora Graphics", "Framebuffer contracts, display presentation and compositor/session boundary.",
      "A boot framebuffer or host compositor target is not proof of a booted accelerated Mora session." },
    { DAK_LAYER_PACKAGE_MANAGER, DAK_PILLAR_SERVICE_STORAGE, DAK_MATURITY_SPECIFIED,
      LBIT(DAK_LAYER_VFS) | LBIT(DAK_LAYER_SERVICE_SUPERVISOR) |
      LBIT(DAK_LAYER_SECURITY), CAP_PKG, "package-manager", "Package manager",
      "DAK Packages", "Signed-manifest, bounded extraction and transactional package contract.",
      "The illustrative installer is not a complete, live package database and rollback engine." },
    { DAK_LAYER_LIVE_RESCUE, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_BUILD_INTEGRATED,
      LBIT(DAK_LAYER_FIRMWARE) | LBIT(DAK_LAYER_BOOTSTRAP) |
      LBIT(DAK_LAYER_MEMORY) | LBIT(DAK_LAYER_VFS), CAP_RESCUE,
      "live-rescue", "Live & rescue environment", "DAK Recovery",
      "Initramfs validation and a build-integrated recovery image boundary.",
      "Rescue shell and recovery tools are not automatically present in every boot image." },
    { DAK_LAYER_PARTITIONER, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_BASE_DRIVERS) | LBIT(DAK_LAYER_VFS) |
      LBIT(DAK_LAYER_SECURITY), CAP_PART, "partitioner", "Safe disk partitioner",
      "DAK Installer", "Add-only GPT planning, separate backup and destructive-action review.",
      "No implicit disk formatting, filesystem shrinking or whole-disk overwrite is permitted." },
    { DAK_LAYER_DEPLOYER, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_LIVE_RESCUE) | LBIT(DAK_LAYER_PARTITIONER), CAP_DEPLOY,
      "deployer", "System deployer", "DAK Installer",
      "Transactional image deployment, boot-entry preservation and recovery journal.",
      "The Linux installer adapter is not a native kernel block-device driver." },
    { DAK_LAYER_HARDWARE_DETECTOR, DAK_PILLAR_DEVICE_FABRIC, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_HAL_BUS) | LBIT(DAK_LAYER_BASE_DRIVERS), CAP_DETECT,
      "hardware-detector", "Hardware detector", "DAK Device Fabric",
      "Stable device identity, inventory, driver matching and explicit unavailable states.",
      "A matched driver descriptor does not prove that its driver can safely bind hardware." },
    { DAK_LAYER_OOBE, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_SPECIFIED,
      LBIT(DAK_LAYER_SERVICE_SUPERVISOR) | LBIT(DAK_LAYER_GRAPHICS) |
      LBIT(DAK_LAYER_PACKAGE_MANAGER), CAP_OOBE, "oobe", "First-run setup",
      "Mora Setup", "Locale, account, timezone and privacy-preference setup contracts.",
      "A complete first-boot wizard is not claimed by the kernel bring-up path." },
    { DAK_LAYER_QA_MATRIX, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_HOST_TESTED,
      LBIT(DAK_LAYER_NETWORK) | LBIT(DAK_LAYER_GRAPHICS) |
      LBIT(DAK_LAYER_DEPLOYER) | LBIT(DAK_LAYER_HARDWARE_DETECTOR),
      CAP_QA, "qa-matrix", "Compatibility & QA matrix", "DAK QA",
      "Host/virtual-device test plans, boot evidence and explicit target profiles.",
      "QEMU evidence must remain separate from physical-device qualification." },
    { DAK_LAYER_STRESS_RECOVERY, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_SPECIFIED,
      LBIT(DAK_LAYER_VFS) | LBIT(DAK_LAYER_SERVICE_SUPERVISOR) |
      LBIT(DAK_LAYER_QA_MATRIX), CAP_STRESS, "stress-recovery",
      "Stress & recovery verification", "DAK QA",
      "Bounded fault-injection plans, journal recovery checks and crash-loop tests.",
      "Power loss is tested with controlled virtual/fault-injection fixtures, never by unsafe live-disk interruption." },
    { DAK_LAYER_SECURE_BOOT, DAK_PILLAR_BOOT_FIRMWARE, DAK_MATURITY_SPECIFIED,
      LBIT(DAK_LAYER_FIRMWARE) | LBIT(DAK_LAYER_BOOTSTRAP), CAP_SECURE,
      "secure-boot", "Secure Boot trust chain", "DAK Security",
      "Signature policy, key identity and boot-chain verification contracts.",
      "Secure Boot deployment remains unsupported until signed loader, key custody and firmware tests pass." },
    { DAK_LAYER_BUILD_PIPELINE, DAK_PILLAR_RECOVERY_DELIVERY, DAK_MATURITY_BUILD_INTEGRATED,
      LBIT(DAK_LAYER_LIVE_RESCUE) | LBIT(DAK_LAYER_DEPLOYER) |
      LBIT(DAK_LAYER_QA_MATRIX) | LBIT(DAK_LAYER_SECURE_BOOT), CAP_BUILD,
      "build-pipeline", "Reproducible build & image pipeline", "DAK Delivery",
      "Kernel/initramfs/ISO build, checksum publication and evidence capture.",
      "A checksum is not a publisher signature; release signing remains a separate gate." }
};

const dak_system_layer_descriptor *dak_system_layer_catalog(size_t *out_count)
{
    if (out_count != NULL) *out_count = DAK_SYSTEM_LAYER_COUNT;
    return LAYERS;
}

const dak_system_layer_descriptor *dak_system_layer_find(uint16_t id)
{
    if (id == 0u || id > (uint16_t)DAK_SYSTEM_LAYER_COUNT) return NULL;
    if (LAYERS[id - 1u].id != id) return NULL;
    return &LAYERS[id - 1u];
}

const char *dak_system_maturity_name(uint8_t maturity)
{
    static const char *const NAMES[] = {
        "specified", "policy-implemented", "host-tested",
        "build-integrated", "boot-tested", "hardware-qualified",
        "release-verified"
    };
    return maturity < (uint8_t)(sizeof(NAMES) / sizeof(NAMES[0]))
        ? NAMES[maturity] : "unknown";
}

const char *dak_system_layer_result_name(dak_system_layer_result result)
{
    switch (result) {
    case DAK_SYSTEM_LAYER_OK: return "ok";
    case DAK_SYSTEM_LAYER_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_SYSTEM_LAYER_NOT_FOUND: return "not-found";
    case DAK_SYSTEM_LAYER_INVALID_CATALOG: return "invalid-catalog";
    case DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY: return "dependency-not-ready";
    case DAK_SYSTEM_LAYER_CAPABILITY_DENIED: return "capability-denied";
    case DAK_SYSTEM_LAYER_MATURITY_TOO_LOW: return "maturity-too-low";
    case DAK_SYSTEM_LAYER_INVALID_PROMOTION: return "invalid-promotion";
    case DAK_SYSTEM_LAYER_EVIDENCE_MISSING: return "evidence-missing";
    }
    return "unknown-result";
}

dak_system_layer_result dak_system_layer_validate_catalog(void)
{
    uint32_t resolved = 0u;
    uint32_t valid_mask = DAK_SYSTEM_LAYER_ALL_MASK;

    for (size_t i = 0u; i < DAK_SYSTEM_LAYER_COUNT; ++i) {
        const dak_system_layer_descriptor *layer = &LAYERS[i];
        if (layer->id != (uint16_t)(i + 1u) ||
            layer->pillar < DAK_PILLAR_BOOT_FIRMWARE ||
            layer->pillar > DAK_PILLAR_RECOVERY_DELIVERY ||
            layer->maturity > DAK_MATURITY_RELEASE_VERIFIED ||
            (layer->dependencies & ~valid_mask) != 0u ||
            layer->key == NULL || layer->name == NULL ||
            layer->owner == NULL || layer->scope == NULL ||
            layer->limitation == NULL ||
            layer->key[0] == '\0' || layer->name[0] == '\0' ||
            layer->owner[0] == '\0' || layer->scope[0] == '\0' ||
            layer->limitation[0] == '\0') {
            return DAK_SYSTEM_LAYER_INVALID_CATALOG;
        }
        if ((layer->dependencies & LBIT(layer->id)) != 0u) {
            return DAK_SYSTEM_LAYER_INVALID_CATALOG;
        }
    }

    /* Kahn-style bounded topological validation; no heap or recursion. */
    for (size_t pass = 0u; pass < DAK_SYSTEM_LAYER_COUNT; ++pass) {
        int progressed = 0;
        for (size_t i = 0u; i < DAK_SYSTEM_LAYER_COUNT; ++i) {
            const dak_system_layer_descriptor *layer = &LAYERS[i];
            const uint32_t bit = LBIT(layer->id);
            if ((resolved & bit) != 0u) continue;
            if ((layer->dependencies & ~resolved) == 0u) {
                resolved |= bit;
                progressed = 1;
            }
        }
        if (resolved == valid_mask) return DAK_SYSTEM_LAYER_OK;
        if (!progressed) break;
    }
    return DAK_SYSTEM_LAYER_INVALID_CATALOG;
}

dak_system_layer_result dak_system_layer_dependencies_ready(
    uint16_t id,
    const uint8_t *runtime_maturity,
    size_t maturity_count,
    uint8_t dependency_minimum_maturity,
    uint32_t *out_missing_dependencies)
{
    const dak_system_layer_descriptor *layer = dak_system_layer_find(id);
    uint32_t missing = 0u;

    if (out_missing_dependencies != NULL) *out_missing_dependencies = 0u;
    if (layer == NULL) return DAK_SYSTEM_LAYER_NOT_FOUND;
    if (runtime_maturity == NULL || maturity_count < DAK_SYSTEM_LAYER_COUNT ||
        dependency_minimum_maturity > DAK_MATURITY_RELEASE_VERIFIED) {
        return DAK_SYSTEM_LAYER_INVALID_ARGUMENT;
    }

    for (size_t dependency_index = 0u; dependency_index < DAK_SYSTEM_LAYER_COUNT; ++dependency_index) {
        const uint16_t dependency = (uint16_t)(dependency_index + 1u);
        const uint32_t bit = LBIT(dependency);
        if ((layer->dependencies & bit) == 0u) continue;
        if (runtime_maturity[dependency - 1u] > DAK_MATURITY_RELEASE_VERIFIED ||
            runtime_maturity[dependency - 1u] < dependency_minimum_maturity) {
            missing |= bit;
        }
    }
    if (out_missing_dependencies != NULL) *out_missing_dependencies = missing;
    return missing == 0u ? DAK_SYSTEM_LAYER_OK
                         : DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY;
}

dak_system_layer_result dak_system_layer_authorize(
    uint16_t id,
    uint8_t observed_maturity,
    uint8_t required_maturity,
    uint8_t dependency_minimum_maturity,
    const uint8_t *runtime_maturity,
    size_t maturity_count,
    uint64_t granted_capabilities,
    dak_system_layer_authorization *out_report)
{
    const dak_system_layer_descriptor *layer = dak_system_layer_find(id);
    uint32_t missing_dependencies = 0u;
    uint64_t missing_capabilities;
    dak_system_layer_result dependency_result;

    if (out_report != NULL) {
        out_report->missing_dependencies = 0u;
        out_report->missing_capabilities = 0u;
        out_report->observed_maturity = observed_maturity;
        out_report->required_maturity = required_maturity;
        out_report->authorized = 0u;
        out_report->reserved = 0u;
    }
    if (layer == NULL) return DAK_SYSTEM_LAYER_NOT_FOUND;
    if (out_report == NULL || runtime_maturity == NULL ||
        maturity_count < DAK_SYSTEM_LAYER_COUNT ||
        observed_maturity > DAK_MATURITY_RELEASE_VERIFIED ||
        required_maturity > DAK_MATURITY_RELEASE_VERIFIED ||
        dependency_minimum_maturity > DAK_MATURITY_RELEASE_VERIFIED) {
        return DAK_SYSTEM_LAYER_INVALID_ARGUMENT;
    }

    dependency_result = dak_system_layer_dependencies_ready(
        id, runtime_maturity, maturity_count, dependency_minimum_maturity,
        &missing_dependencies
    );
    missing_capabilities = layer->required_capabilities & ~granted_capabilities;
    out_report->missing_dependencies = missing_dependencies;
    out_report->missing_capabilities = missing_capabilities;

    if (observed_maturity < required_maturity)
        return DAK_SYSTEM_LAYER_MATURITY_TOO_LOW;
    if (dependency_result != DAK_SYSTEM_LAYER_OK)
        return dependency_result;
    if (missing_capabilities != 0u)
        return DAK_SYSTEM_LAYER_CAPABILITY_DENIED;

    out_report->authorized = 1u;
    return DAK_SYSTEM_LAYER_OK;
}

dak_system_layer_result dak_system_layer_check_promotion(
    uint16_t id,
    uint8_t current_maturity,
    uint8_t target_maturity,
    uint32_t evidence_flags)
{
    uint32_t required_evidence = 0u;

    if (dak_system_layer_find(id) == NULL) return DAK_SYSTEM_LAYER_NOT_FOUND;
    if (current_maturity > DAK_MATURITY_RELEASE_VERIFIED ||
        target_maturity > DAK_MATURITY_RELEASE_VERIFIED ||
        target_maturity != (uint8_t)(current_maturity + 1u)) {
        return DAK_SYSTEM_LAYER_INVALID_PROMOTION;
    }

    switch (target_maturity) {
    case DAK_MATURITY_POLICY_IMPLEMENTED:
        required_evidence = DAK_EVIDENCE_SOURCE_PRESENT |
                            DAK_EVIDENCE_POLICY_TESTS_PASS;
        break;
    case DAK_MATURITY_HOST_TESTED:
        required_evidence = DAK_EVIDENCE_HOST_TESTS_PASS;
        break;
    case DAK_MATURITY_BUILD_INTEGRATED:
        required_evidence = DAK_EVIDENCE_BUILD_TARGET_LINKED;
        break;
    case DAK_MATURITY_BOOT_TESTED:
        required_evidence = DAK_EVIDENCE_QEMU_BOOT_PASS;
        break;
    case DAK_MATURITY_HARDWARE_QUALIFIED:
        required_evidence = DAK_EVIDENCE_HARDWARE_REPORT;
        break;
    case DAK_MATURITY_RELEASE_VERIFIED:
        required_evidence = DAK_EVIDENCE_REPRODUCIBLE_BUILD |
                            DAK_EVIDENCE_RECOVERY_TESTS_PASS |
                            DAK_EVIDENCE_SIGNATURE_VERIFIED;
        break;
    default:
        return DAK_SYSTEM_LAYER_INVALID_PROMOTION;
    }

    return (evidence_flags & required_evidence) == required_evidence
        ? DAK_SYSTEM_LAYER_OK : DAK_SYSTEM_LAYER_EVIDENCE_MISSING;
}

#undef CAP_BUILD
#undef CAP_SECURE
#undef CAP_STRESS
#undef CAP_QA
#undef CAP_OOBE
#undef CAP_DETECT
#undef CAP_DEPLOY
#undef CAP_PART
#undef CAP_RESCUE
#undef CAP_PKG
#undef CAP_GFX
#undef CAP_NET
#undef CAP_ABI
#undef CAP_SECURITY
#undef CAP_INIT
#undef CAP_VFS
#undef CAP_DRIVER
#undef CAP_HAL
#undef CAP_MEMORY
#undef CAP_SCHED
#undef CAP_EXEC
#undef CAP_BOOT
#undef LBIT
