#include "verse_product_catalog.hpp"

#include <cstdio>
#include <string>

namespace ventu::portfolio {
namespace {

constexpr std::array<ProductDefinition, kProductCount> kCatalog{{
    {
        "VentuSample-L01",
        "L01",
        "sample-cable-studio",
        "Sample Cable Studio",
        ProductKind::Application,
        "resource composition and routing",
        "Route and compose sample assets, stems and layers through explicit bounded paths.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L02",
        "L02",
        "audio-artifact-forensics",
        "Audio Artifact Forensics",
        ProductKind::Tool,
        "causal analysis and hidden failure evidence",
        "Inspect signal artifacts and preserve reproducible evidence about their causes.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L03",
        "L03",
        "sound-design-academy",
        "Sound Design Academy",
        ProductKind::Application,
        "progressive technical learning",
        "Teach sound design and DSP through staged repeatable exercises.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L04",
        "L04",
        "tension-and-resolution-studio",
        "Tension & Resolution Studio",
        ProductKind::Application,
        "failure disclosure and recovery",
        "Shape musical tension and resolution as explicit arrangement and signal structures.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L05",
        "L05",
        "sample-intelligence-extractor",
        "Sample Intelligence Extractor",
        ProductKind::Tool,
        "incremental information discovery",
        "Extract bounded features and metadata from selected sample material.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L06",
        "L06",
        "feedback-loop-guard",
        "Feedback Loop Guard",
        ProductKind::Framework,
        "cycle and runaway-loop control",
        "Bound feedback paths and reject unstable or unbounded processing graphs.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L07",
        "L07",
        "source-diversity-and-intake-guard",
        "Source Diversity & Intake Guard",
        ProductKind::Framework,
        "fair treatment of heterogeneous inputs",
        "Validate source format, origin and consent without profiling people.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L08",
        "L08",
        "transient-collision-dsp",
        "Transient Collision DSP",
        ProductKind::Framework,
        "collision and safe-update handling",
        "Detect and shape overlapping transients while preserving bounded signal levels.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L09",
        "L09",
        "modulation-network-engine",
        "Modulation Network Engine",
        ProductKind::Framework,
        "cybernetic communication and defense",
        "Compose modulation networks with explicit graph and feedback constraints.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L10",
        "L10",
        "render-incident-debugger",
        "Render Incident Debugger",
        ProductKind::Tool,
        "incident triage and accountability",
        "Trace failed renders and identify reproducible processing-stage failures.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L11",
        "L11",
        "preset-provenance-registry",
        "Preset Provenance Registry",
        ProductKind::Tool,
        "trust and reputation verification",
        "Track preset origin, version, author attribution and input dependencies.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L12",
        "L12",
        "sound-library-atlas",
        "Sound Library Atlas",
        ProductKind::Application,
        "future knowledge and reference atlas",
        "Index sound profiles and documented, uncertainty-qualified production capabilities.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L13",
        "L13",
        "render-recovery-engine",
        "Render Recovery Engine",
        ProductKind::Framework,
        "graceful degradation and resilience",
        "Recover bounded offline render work without corrupting committed outputs.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L14",
        "L14",
        "echo-and-feedback-engine",
        "Echo & Feedback Engine",
        ProductKind::Framework,
        "event streams and echoes",
        "Provide deterministic echo and bounded feedback processing.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L15",
        "L15",
        "rhythm-training-studio",
        "Rhythm Training Studio",
        ProductKind::Application,
        "hands-on training and practice",
        "Provide interactive rhythmic and timing exercises using offline material.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L16",
        "L16",
        "render-headroom-monitor",
        "Render Headroom Monitor",
        ProductKind::Tool,
        "thermal and resource headroom",
        "Estimate and report processing headroom and signal clipping risk.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L17",
        "L17",
        "project-snapshot-and-recovery",
        "Project Snapshot & Recovery",
        ProductKind::Application,
        "snapshots, repayments and migration",
        "Create versioned project snapshots and validate recoverable transitions.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L18",
        "L18",
        "dsp-dependency-ledger",
        "DSP Dependency Ledger",
        ProductKind::Framework,
        "dependency debt and resource obligations",
        "Track graph dependencies, processing costs and explicit resource budgets.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L19",
        "L19",
        "sample-licensing-and-pack-provenance",
        "Sample Licensing & Pack Provenance",
        ProductKind::Tool,
        "supply-chain provenance and false engagement",
        "Preserve sample licensing, origin and manifest evidence.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L20",
        "L20",
        "sound-truth-validator",
        "Sound Truth Validator",
        ProductKind::Framework,
        "truthful capability and claim reporting",
        "Validate measurable sound claims and distinguish evidence from estimation.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L21",
        "L21",
        "arrangement-decision-studio",
        "Arrangement Decision Studio",
        ProductKind::Application,
        "policy and decision selection",
        "Select arrangement alternatives using explicit user-controlled criteria.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L22",
        "L22",
        "stem-and-format-federation-hub",
        "Stem & Format Federation Hub",
        ProductKind::Framework,
        "federation and collective interoperability",
        "Exchange stems and audio formats through versioned bounded contracts.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L23",
        "L23",
        "dynamic-tension-engine",
        "Dynamic Tension Engine",
        ProductKind::Framework,
        "load tension, latency and backpressure",
        "Control dynamic intensity, processing load and transition density.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L24",
        "L24",
        "creative-provenance-governance",
        "Creative Provenance Governance",
        ProductKind::Framework,
        "authority and governance",
        "Enforce explicit source, consent and attribution requirements in creative workflows.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L25",
        "L25",
        "preset-reality-auditor",
        "Preset Reality Auditor",
        ProductKind::Tool,
        "reality checks against popularity",
        "Compare declared preset characteristics with measured output.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L26",
        "L26",
        "dsp-graph-safety-analyzer",
        "DSP Graph Safety Analyzer",
        ProductKind::Tool,
        "threat surfaces and hidden seams",
        "Analyze graph topology for unsafe feedback, invalid nodes and resource hazards.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L27",
        "L27",
        "audio-overload-conformance-lab",
        "Audio Overload Conformance Lab",
        ProductKind::Application,
        "adversarial and overload containment",
        "Exercise invalid and worst-case audio inputs under strict memory and signal bounds.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L28",
        "L28",
        "waveform-and-spectrogram-studio",
        "Waveform & Spectrogram Studio",
        ProductKind::Application,
        "visual representation of complex states",
        "Visualize waveforms and spectral structure from bounded in-memory buffers.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L29",
        "L29",
        "dsp-chain-constraint-profiles",
        "DSP Chain Constraint Profiles",
        ProductKind::Framework,
        "capability limits and weighted constraints",
        "Describe supported DSP operations and their input, output and resource limits.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L30",
        "L30",
        "render-cost-profiler",
        "Render Cost Profiler",
        ProductKind::Tool,
        "resource abuse and hot-spot analysis",
        "Attribute CPU and memory cost to render stages and graph nodes.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L31",
        "L31",
        "procedural-dsp-kernel-library",
        "Procedural DSP Kernel Library",
        ProductKind::Framework,
        "safe acceleration and optimization",
        "Provide deterministic, tested DSP kernels for supported offline processing.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L32",
        "L32",
        "sample-production-pipeline",
        "Sample Production Pipeline",
        ProductKind::Framework,
        "controlled input-output pipelines",
        "Orchestrate import, chop, arrange, process and print stages.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L33",
        "L33",
        "sound-truth-regression-suite",
        "Sound Truth Regression Suite",
        ProductKind::Tool,
        "self-check and regression integrity",
        "Verify deterministic renders and bounded quality invariants against baselines.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L34",
        "L34",
        "acoustic-space-and-living-echo",
        "Acoustic Space & Living Echo",
        ProductKind::Framework,
        "trace mirrors and state history",
        "Model reproducible spatial and temporal echo structures.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L35",
        "L35",
        "corrupted-sample-guard",
        "Corrupted Sample Guard",
        ProductKind::Framework,
        "isolation and persistence-threat analysis",
        "Reject malformed or corrupted source material before processing.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L36",
        "L36",
        "silence-and-noise-floor-studio",
        "Silence & Noise Floor Studio",
        ProductKind::Application,
        "silence, minimalism and low-overhead execution",
        "Inspect silence, noise floor and low-level signal behavior.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L37",
        "L37",
        "hidden-signal-analyzer",
        "Hidden Signal Analyzer",
        ProductKind::Tool,
        "failure revelation and explanation",
        "Explain measurable signal artifacts while keeping inference uncertainty explicit.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L38",
        "L38",
        "vibration-and-modulation-matrix",
        "Vibration & Modulation Matrix",
        ProductKind::Framework,
        "fault lines and vibration",
        "Generate bounded vibrational and modulation signal structures.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L39",
        "L39",
        "genre-inference-uncertainty-engine",
        "Genre Inference Uncertainty Engine",
        ProductKind::Framework,
        "uncertainty and fictional-versus-evidenced claims",
        "Expose uncertainty and evidence limits in advisory genre-envelope scoring.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L40",
        "L40",
        "mythic-archetype-sound-engine",
        "Mythic Archetype Sound Engine",
        ProductKind::Framework,
        "identity and archetype templates",
        "Generate original parameterized thematic sound profiles.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L41",
        "L41",
        "veles-soundscape-engine",
        "Veles Soundscape Engine",
        ProductKind::Framework,
        "layered signatures and cultural soundscapes",
        "Compose original layered cultural and natural soundscape textures.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L42",
        "L42",
        "seasonal-nature-soundscape",
        "Seasonal Nature Soundscape",
        ProductKind::Application,
        "temporal cycles and seasonal sequences",
        "Generate deterministic seasonal and environmental audio sequences.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L43",
        "L43",
        "thunder-drum-and-polyrhythm-engine",
        "Thunder Drum & Polyrhythm Engine",
        ProductKind::Framework,
        "resource topology and rhythmic structures",
        "Build layered percussion topologies and deterministic polyrhythms.",
        ProductStatus::SpecifiedNotImplemented
    },
    {
        "VentuSample-L44",
        "L44",
        "myth-in-motion-arrangement-engine",
        "Myth-in-Motion Arrangement Engine",
        ProductKind::Application,
        "adaptive orchestration and evolving systems",
        "Create bounded evolving arrangements from explicit motifs and transitions.",
        ProductStatus::SpecifiedNotImplemented
    },
}};

void setError(std::string* error, const char* message) {
    if (error != nullptr) {
        *error = message;
    }
}

} // namespace

std::span<const ProductDefinition, kProductCount> catalog() noexcept {
    return kCatalog;
}

const ProductDefinition* find(std::string_view productId) noexcept {
    for (const auto& product : kCatalog) {
        if (product.id == productId) {
            return &product;
        }
    }
    return nullptr;
}

const ProductDefinition* findBySourceLine(std::string_view sourceLineId) noexcept {
    for (const auto& product : kCatalog) {
        if (product.sourceLineId == sourceLineId) {
            return &product;
        }
    }
    return nullptr;
}

bool validate(std::string* error) {
    if (kCatalog.size() != kProductCount) {
        setError(error, "product count does not match the versioned contract");
        return false;
    }

    for (std::size_t index = 0; index < kCatalog.size(); ++index) {
        const auto& product = kCatalog[index];
        char expectedLine[4]{};
        std::snprintf(expectedLine, sizeof(expectedLine), "L%02u",
                      static_cast<unsigned>(index + 1));

        if (product.id.empty() || product.slug.empty() || product.name.empty()
            || product.sourceConcept.empty() || product.responsibility.empty()) {
            setError(error, "product descriptor contains an empty required field");
            return false;
        }
        if (product.sourceLineId != expectedLine) {
            setError(error, "source lines must be ordered and cover L01 through L44");
            return false;
        }
        if (product.status != ProductStatus::SpecifiedNotImplemented) {
            setError(error, "unknown product maturity state");
            return false;
        }

        for (std::size_t other = index + 1; other < kCatalog.size(); ++other) {
            if (product.id == kCatalog[other].id
                || product.slug == kCatalog[other].slug
                || product.sourceLineId == kCatalog[other].sourceLineId) {
                setError(error, "product identifiers, slugs and source lines must be unique");
                return false;
            }
        }
    }

    if (error != nullptr) {
        error->clear();
    }
    return true;
}

} // namespace ventu::portfolio
