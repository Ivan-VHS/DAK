#include "framework_catalog.h"

#include <string.h>

#define ARRAY_COUNT(items) (sizeof(items) / sizeof((items)[0]))

static const pl_framework_descriptor kFrameworks[] = {
    {
        "processor.inventory", "Processor Inventory", "processor",
        PL_FRAMEWORK_IMPLEMENTED,
        "Read-only CPU, memory and usable instruction-set inventory.",
        "src/processor.c;tests/test_core.c", ""
    },
    {
        "processor.topology-placement", "Topology and Placement", "processor",
        PL_FRAMEWORK_IN_REVIEW,
        "Read-only topology, placement and typed processor-resource evidence.",
        "Pytyliki PR #314;Pytyliki PR #307", "processor.inventory"
    },
    {
        "processor.isa-vector-state", "ISA and Vector State", "processor",
        PL_FRAMEWORK_IMPLEMENTED,
        "Checks processor features together with operating-system vector-state support.",
        "src/processor.c;tests/test_core.c", "processor.inventory"
    },
    {
        "benchmark.bounded-workloads", "Bounded Workloads", "performance",
        PL_FRAMEWORK_IMPLEMENTED,
        "Repeatable CPU, memory and matrix workloads with explicit run limits.",
        "src/cpu_suite.c;tests/test_cpu_suite.c", "processor.inventory"
    },
    {
        "benchmark.statistics", "Benchmark Statistics", "performance",
        PL_FRAMEWORK_IMPLEMENTED,
        "Stable statistical summaries for measured benchmark samples.",
        "src/benchmark_stats.c;tests/test_benchmark_stats.c", "benchmark.bounded-workloads"
    },
    {
        "memory.views-arenas-pools", "Memory Views, Arenas and Pools", "memory",
        PL_FRAMEWORK_IMPLEMENTED,
        "Typed views, checked slices, bounded arenas, checkpoints and fixed-block pools.",
        "src/memory.c;tests/test_memory.c", ""
    },
    {
        "memory.cache-numa-model", "Cache and NUMA Cost Model", "memory",
        PL_FRAMEWORK_PLANNED,
        "Target-aware cache and NUMA cost descriptions backed by measured evidence.",
        "Planned; no runtime claim", "processor.topology-placement"
    },
    {
        "platform.thermal-energy-evidence", "Thermal and Energy Evidence", "hardware",
        PL_FRAMEWORK_PLANNED,
        "Read-only thermal and energy observations with provenance and sampling bounds.",
        "Planned; platform adapters require explicit qualification", "processor.inventory"
    },
    {
        "metrics.vector-geometry", "Vector and Geometry Metrics", "numerics",
        PL_FRAMEWORK_IMPLEMENTED,
        "C11 vector, distance, geometry and quadratic-form metrics.",
        "src/metric_geometry.c;tests/test_metric_geometry.c", ""
    },
    {
        "metrics.matrix-compute", "Matrix and Compute Kernels", "numerics",
        PL_FRAMEWORK_IMPLEMENTED,
        "Bounded numerical kernels with explicit dimensions and overflow checks.",
        "src/compute_ops.c;tests/test_compute_ops.c", "memory.views-arenas-pools"
    },
    {
        "metrics.tensor-dimensional-ir", "Tensor and Dimensional IR", "numerics",
        PL_FRAMEWORK_IN_REVIEW,
        "Typed hardware and tensor descriptors with dimensional consistency checks.",
        "Pytyliki PR #306", "metrics.vector-geometry;metrics.matrix-compute"
    },
    {
        "runtime.snapshot-store", "Snapshot Store", "runtime",
        PL_FRAMEWORK_IMPLEMENTED,
        "Durable snapshots with bounded recovery and explicit ownership.",
        "src/snapshot_store.c;tests/test_snapshot_store.c", "memory.views-arenas-pools"
    },
    {
        "runtime.trace-provenance", "Trace and Provenance", "runtime",
        PL_FRAMEWORK_IMPLEMENTED,
        "Structured measurement traces with source and run provenance.",
        "src/trace.c;tests/test_trace.c", "runtime.snapshot-store"
    },
    {
        "diagnostics.versioned-c-abi", "Versioned Diagnostics ABI", "interop",
        PL_FRAMEWORK_IMPLEMENTED,
        "Versioned C ABI records with caller-owned buffers and bounded diagnostics.",
        "src/diagnostics_abi.c;src/interop.h;tests/test_diagnostics_abi.c", ""
    },
    {
        "diagnostics.qcs-source-inspection", "QCS Source Inspection", "language",
        PL_FRAMEWORK_IMPLEMENTED,
        "Static source inspection and syntax validation without executing inspected input.",
        "src/qcs.c;tests/test_qcs.c", "diagnostics.versioned-c-abi"
    },
    {
        "language.system-array-frontend", "System-Array Frontend", "language",
        PL_FRAMEWORK_IMPLEMENTED,
        "Bounded framed-syntax parsing and canonical system(array) normalization.",
        "src/system_array.c;tests/test_system_array.c", ""
    },
    {
        "language.gorn-heterogeneous-mathematics", "GORN Heterogeneous Mathematics", "mathematics",
        PL_FRAMEWORK_IN_REVIEW,
        "Domain-specific mathematical grammars linked through explicit adapters and bounded IR.",
        "Pytyliki PR #322", "mathematics.research-workbench"
    },
    {
        "mathematics.research-workbench", "Mathematical Research Workbench", "mathematics",
        PL_FRAMEWORK_IN_REVIEW,
        "Bounded numerical and symbolic research workflows with explicit evidence limits.",
        "Pytyliki PR #311", "metrics.vector-geometry;metrics.matrix-compute"
    },
    {
        "language.rfs-rhythm-field", "Rhythm-Field Syntax", "language",
        PL_FRAMEWORK_IN_REVIEW,
        "Operator and timing notation for bounded rhythm-field descriptions.",
        "Pytyliki PR #292", "language.system-array-frontend"
    },
    {
        "language.nijra-operator-notation", "Nijra Operator Notation", "language",
        PL_FRAMEWORK_IN_REVIEW,
        "Operator-first notation inspection with stable source positions.",
        "Pytyliki PR #321", "language.gorn-heterogeneous-mathematics"
    },
    {
        "language.iron-syntax-frontend", "IRON Syntax Frontend", "language",
        PL_FRAMEWORK_IN_REVIEW,
        "Structured syntax and metadata frontend for hardware-oriented source.",
        "Pytyliki PR #300", "diagnostics.versioned-c-abi"
    },
    {
        "language.processor-hardware-dsl", "Processor Hardware DSL", "hardware",
        PL_FRAMEWORK_IN_REVIEW,
        "Explicit processor and physical-model descriptions with a bounded semantic boundary.",
        "Pytyliki PR #299;Pytyliki PR #304", "processor.inventory"
    },
    {
        "hardware.processor-fabric-ppf", "Processor Fabric and PPF", "hardware",
        PL_FRAMEWORK_IN_REVIEW,
        "Versioned processor-fabric resource descriptions and import qualification.",
        "Pytyliki PR #315;Pytyliki PR #307", "hardware.low-level-device-contracts"
    },
    {
        "hardware.resource-topology-api", "Hardware Resource Topology API", "hardware",
        PL_FRAMEWORK_IN_REVIEW,
        "Typed, read-only topology and resource snapshots for platform adapters.",
        "Pytyliki PR #314", "processor.topology-placement"
    },
    {
        "hardware.low-level-device-contracts", "Low-Level Device Contracts", "hardware",
        PL_FRAMEWORK_PARTIAL,
        "Target descriptors, bounded memory regions, capability-gated fake MMIO and fixed-capacity IRQ dispatch.",
        "src/low_level_contract.c;tests/test_low_level_contract.c", "processor.inventory"
    },
    {
        "embedded.silicon-runtime", "Embedded Silicon Runtime", "embedded",
        PL_FRAMEWORK_IN_REVIEW,
        "Bounded embedded runtime primitives and target-specific capability descriptions.",
        "Pytyliki PR #287", "hardware.low-level-device-contracts"
    },
    {
        "science.atomic-quantum-simulator", "Atomic and Quantum State Simulator", "science",
        PL_FRAMEWORK_IMPLEMENTED,
        "Bounded state-vector simulation and measurement primitives; not physical atom control.",
        "src/atomic_quantum.c;tests/test_atomic_quantum.c", "metrics.vector-geometry"
    },
    {
        "hardware.atomic-memory-order", "Atomic Memory Ordering", "hardware",
        PL_FRAMEWORK_PEER,
        "Memory-order validation and synchronization contracts for native kernel consumers.",
        "DAK/duckos/kernel/atomic.rpr", "hardware.low-level-device-contracts"
    },
    {
        "neural.system-profile-suite", "Neural Systems Profile Suite", "science",
        PL_FRAMEWORK_IN_REVIEW,
        "Six bounded neural and compute profile families with explicit capability limits.",
        "Pytyliki PR #295", "processor.inventory;metrics.vector-geometry"
    },
    {
        "robotics.motion-control", "Robotics and Motion Control", "robotics",
        PL_FRAMEWORK_IN_REVIEW,
        "Typed motion, kinematic and control contracts with explicit actuator boundaries.",
        "Pytyliki PR #279", "hardware.processor-fabric-ppf"
    },
    {
        "runtime.realtime-irq-context", "Real-Time and IRQ Context", "runtime",
        PL_FRAMEWORK_PLANNED,
        "Deterministic interrupt-context rules, bounded work and non-blocking service contracts.",
        "Planned; requires target and scheduler evidence", "hardware.low-level-device-contracts"
    },
    {
        "hardware.device-evidence-adapter", "Device Evidence Adapter", "hardware",
        PL_FRAMEWORK_PEER,
        "Read-only device and driver evidence consumed through versioned local snapshots.",
        "OPlague issue #241;OPlague/docs/PYTYLIKI_DIAGNOSTICS_ABI.md",
        "diagnostics.versioned-c-abi;hardware.resource-topology-api"
    },
    {
        "kernel.platform-abi-bridge", "Kernel Platform ABI Bridge", "interop",
        PL_FRAMEWORK_PEER,
        "Versioned platform and kernel contracts owned by the DAK and Reaper repositories.",
        "DAK/duckos/kernel;Reaper/docs/SYSTEM_RUNTIME_ABI_V1.md",
        "diagnostics.versioned-c-abi;hardware.low-level-device-contracts"
    },
    {
        "audio.dsp-native-engine", "Native Audio and DSP Engine", "audio",
        PL_FRAMEWORK_PEER,
        "Audio processing remains owned by VentuSample and is not duplicated in Pytyliki.",
        "VentuSample/src;VentuSample/docs/MULTI_SYNTAX_DSP_CHAIN.md",
        "metrics.vector-geometry;metrics.matrix-compute"
    },
    {
        "audio.transactional-chain-bridge", "Transactional DSP Chain Bridge", "audio",
        PL_FRAMEWORK_PEER,
        "Syntax-neutral, transactional DSP-chain interchange owned by VentuSample.",
        "VentuSample/docs/MULTI_SYNTAX_DSP_CHAIN.md",
        "audio.dsp-native-engine;diagnostics.versioned-c-abi"
    },
    {
        "resources.budget-planner", "Resource Budget Planner", "performance",
        PL_FRAMEWORK_IMPLEMENTED,
        "Explicit workload, memory and time budgets with bounded planning.",
        "src/budget.c;tests/test_budget.c", "processor.inventory"
    },
    {
        "embedded.device-models", "Embedded Device Models", "embedded",
        PL_FRAMEWORK_PARTIAL,
        "MCU profiles, memory estimates and simulated MMIO masks; no physical mapping or flashing.",
        "src/embedded.c;src/embedded_kernel.c;tests/test_embedded.c",
        "hardware.low-level-device-contracts"
    },
    {
        "security.capability-admission", "Capability Admission and Isolation", "security",
        PL_FRAMEWORK_PLANNED,
        "Explicit capability grants and isolation boundaries for future device-facing adapters.",
        "Planned; no new privilege path in this catalogue",
        "diagnostics.versioned-c-abi"
    },
    {
        "runtime.resilience-recovery", "Resilience and Fault Recovery", "runtime",
        PL_FRAMEWORK_PARTIAL,
        "Bounded recovery policy and failure-state handling; not an OS fault-containment claim.",
        "src/resilience.c;tests/test_resilience.c", "runtime.transactional-execution"
    },
    {
        "runtime.transactional-execution", "Transactional Execution", "runtime",
        PL_FRAMEWORK_IMPLEMENTED,
        "Stage-and-commit execution helpers that preserve caller state on failure.",
        "src/runtime_transaction.c;tests/test_runtime_transaction.c",
        "memory.views-arenas-pools"
    },
    {
        "governance.native-contract-validation", "Native Contract Validation", "governance",
        PL_FRAMEWORK_PARTIAL,
        "Versioned project and quality contracts; native Reaper/Pytyliki parity is still required.",
        "project-contract.json;.github/workflows/project-contract.yml",
        "runtime.trace-provenance"
    },
    {
        "federation.versioned-peer-interop", "Versioned Peer Interoperability", "interop",
        PL_FRAMEWORK_PARTIAL,
        "Versioned peer contracts and explicit local interfaces; no implicit library loading.",
        "federation/octa-pyramid.v1.json;src/interop.h",
        "diagnostics.versioned-c-abi"
    },
    {
        "catalog.framework-capability-graph", "Framework Catalog and Capability Graph", "governance",
        PL_FRAMEWORK_IN_REVIEW,
        "Fixed-capacity C11 registry for 43 framework slots, maturity states and evidence links.",
        "src/framework_catalog.c;tests/test_framework_catalog.c",
        "processor.inventory;diagnostics.versioned-c-abi"
    }
};

static int write_json_string(FILE *output, const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;

    if (output == NULL || value == NULL) return 0;
    if (fputc('"', output) == EOF) return 0;

    while (*cursor != 0u) {
        unsigned char byte = *cursor++;
        if (byte == (unsigned char)'"' || byte == (unsigned char)'\\') {
            if (fputc('\\', output) == EOF ||
                fputc((int)byte, output) == EOF) return 0;
        } else if (byte == (unsigned char)'\b') {
            if (fputs("\\b", output) == EOF) return 0;
        } else if (byte == (unsigned char)'\f') {
            if (fputs("\\f", output) == EOF) return 0;
        } else if (byte == (unsigned char)'\n') {
            if (fputs("\\n", output) == EOF) return 0;
        } else if (byte == (unsigned char)'\r') {
            if (fputs("\\r", output) == EOF) return 0;
        } else if (byte == (unsigned char)'\t') {
            if (fputs("\\t", output) == EOF) return 0;
        } else if (byte < 0x20u) {
            if (fprintf(output, "\\u%04x", (unsigned)byte) < 0) return 0;
        } else if (fputc((int)byte, output) == EOF) {
            return 0;
        }
    }

    return fputc('"', output) != EOF;
}

size_t pl_framework_catalog_count(void) {
    return ARRAY_COUNT(kFrameworks);
}

const pl_framework_descriptor *pl_framework_catalog_at(size_t index) {
    return index < pl_framework_catalog_count() ? &kFrameworks[index] : NULL;
}

const pl_framework_descriptor *pl_framework_catalog_find(const char *id) {
    size_t index;

    if (id == NULL || id[0] == '\0') return NULL;
    for (index = 0u; index < pl_framework_catalog_count(); ++index) {
        if (strcmp(kFrameworks[index].id, id) == 0) return &kFrameworks[index];
    }
    return NULL;
}

const char *pl_framework_status_name(pl_framework_status status) {
    switch (status) {
        case PL_FRAMEWORK_IMPLEMENTED: return "implemented";
        case PL_FRAMEWORK_PARTIAL: return "partial";
        case PL_FRAMEWORK_IN_REVIEW: return "in-review";
        case PL_FRAMEWORK_PEER: return "peer";
        case PL_FRAMEWORK_PLANNED: return "planned";
        default: return "unknown";
    }
}

int pl_framework_catalog_validate(void) {
    size_t index;
    if (pl_framework_catalog_count() != PL_FRAMEWORK_CATALOG_LIMIT) return 0;

    for (index = 0u; index < pl_framework_catalog_count(); ++index) {
        const pl_framework_descriptor *item = &kFrameworks[index];
        size_t earlier;

        if (item->id == NULL || item->id[0] == '\0' ||
            item->name == NULL || item->name[0] == '\0' ||
            item->domain == NULL || item->domain[0] == '\0' ||
            item->summary == NULL || item->evidence == NULL ||
            item->dependencies == NULL ||
            pl_framework_status_name(item->status)[0] == 'u') {
            return 0;
        }

        for (earlier = 0u; earlier < index; ++earlier) {
            if (strcmp(item->id, kFrameworks[earlier].id) == 0) return 0;
        }
    }

    return 1;
}

int pl_framework_catalog_write_json(FILE *output) {
    size_t index;

    if (output == NULL || !pl_framework_catalog_validate()) return 0;
    if (fprintf(output,
                "{\n  \"schema\": \"pytyliki.framework-catalog.v1\",\n"
                "  \"version\": %u,\n  \"count\": %zu,\n  \"frameworks\": [\n",
                PL_FRAMEWORK_CATALOG_VERSION, pl_framework_catalog_count()) < 0) {
        return 0;
    }

    for (index = 0u; index < pl_framework_catalog_count(); ++index) {
        const pl_framework_descriptor *item = &kFrameworks[index];

        if (fprintf(output, "    { \"id\": ") < 0 ||
            !write_json_string(output, item->id) ||
            fputs(", \"name\": ", output) == EOF ||
            !write_json_string(output, item->name) ||
            fputs(", \"domain\": ", output) == EOF ||
            !write_json_string(output, item->domain) ||
            fputs(", \"status\": ", output) == EOF ||
            !write_json_string(output, pl_framework_status_name(item->status)) ||
            fputs(", \"summary\": ", output) == EOF ||
            !write_json_string(output, item->summary) ||
            fputs(", \"evidence\": ", output) == EOF ||
            !write_json_string(output, item->evidence) ||
            fputs(", \"requires\": ", output) == EOF ||
            !write_json_string(output, item->dependencies) ||
            fputs(index + 1u == pl_framework_catalog_count() ? " }\n" : " },\n",
                  output) == EOF) {
            return 0;
        }
    }

    if (fputs("  ]\n}\n", output) == EOF) return 0;
    return ferror(output) == 0;
}
