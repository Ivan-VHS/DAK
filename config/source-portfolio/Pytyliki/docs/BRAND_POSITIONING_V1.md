# Pytyliki — Brand Positioning and Communication v1

**Brand status:** existing product name retained; positioning refinement  
**Canonical spelling:** Pytyliki  
**Repository:** Ivan-VHS/Pytyliki  
**Portfolio standard:** [Ivan-VHS Brand, Naming and Market Communication Standard v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/BRAND_MARKET_STANDARD_V1.md)  
**Category:** native processor-systems workstation for read-only discovery, bounded measurements and local diagnostics

## Brand statement

**Tagline:** Know your machine. Measure with bounds. Trust only evidence.

**Positioning:** Pytyliki is a native workstation for developers and technical teams who need to inspect processor capabilities and run bounded local measurements without opaque machine changes.

**Promise:** Make local processor-system inspection understandable, bounded and reproducible.

The name Pytyliki is an established coined product identifier. Preserve its exact Latin spelling and capitalization. Do not substitute transliterations in repository names, release assets or product headers. Because the name does not explain the product category by itself, always pair it with the descriptor above in search-facing titles, release notes and first-contact descriptions.

## Priority audiences

| Audience | Job to be done | Value to communicate |
|---|---|---|
| Systems developers and performance engineers | Inspect CPU capabilities and compare bounded local measurements | Traceable measurements with workload context |
| IT labs, QA teams and technical educators | Repeat diagnostic workflows and explain machine-specific outcomes | Structured output, explicit boundaries and reproducible commands |
| Native-tool and DSP developers | Reuse documented memory, numerical and audio primitives | Native interfaces with bounded operations |

## Message pillars

1. **Read-only by default.** Discovery reports what the machine exposes; it does not overclock, reconfigure or silently change devices.
2. **Measurements with context.** Workload, repeat count, checksum and runtime conditions matter.
3. **Native modular tooling.** Processor inspection, memory/numerical utilities, source diagnostics and local audio operations share one workstation.
4. **Evidence, not spectacle.** Results are machine-specific observations, not universal rankings or certification.

## Proof points to keep linked to implementation

- Native C11 core, portable CLI and Windows desktop surface.
- Processor discovery and ISA usability checks.
- Bounded CPU, memory and numerical workloads with integrity data.
- Source diagnostics and documented hardware reference contracts.
- Local PCM/DSP operations within the shipped feature boundary.

Use the current feature matrix, engineering gates and tests as the source for exact capability status. A reference hardware contract is not a physical driver or a privileged hardware backend.

## Claims to avoid

Do not claim universal benchmark accuracy, hardware certification, guaranteed speed gains, ARM64 certification, automatic system optimization, driver management, paid adoption or profitability without separate evidence. Never turn one benchmark run into a cross-device ranking.

## Naming and search presentation

Use the canonical form **Pytyliki**. Pair it with category phrases such as “processor diagnostics”, “bounded CPU benchmark”, “native systems workstation” and “local hardware inspection”. These are descriptive search terms, not extra product names or claims of category leadership.

The next naming decision should focus on validating pronunciation, spelling recall and product-category association with target users. Do not rename the established product on the basis of internal preference alone.

## Visual and verbal identity

Keep the restrained technical, measured and transparent voice already used in the README. Reuse the shared Mora/Anatidae desktop semantics where the actual desktop surface applies; do not create a disconnected marketing palette. Use screenshots from real builds, clearly label host/platform scope, and never fabricate telemetry or benchmark charts.

### Imperial Noir & Glass visual layer

Pytyliki uses the shared Mora graphite/gold shell treatment where it improves the native workstation: near-black workspace (`#050505`), shell/header (`#070707`), opaque cards and logs (`#101010`), warm-white information, graphite borders and Signal Gold (`#FFD700`) for primary action, focus and selection. The light profile remains the warm-paper/walnut companion already defined by the native theme contract.

The visual hierarchy is task-first: processor/device overview, a dominant selected measurement or diagnostic workspace, provenance and bounded workload context, then labelled actions and related reports. Glass is limited to transient chrome and compact context cards. CPU values, benchmark traces, hardware identifiers, logs, tables and report evidence stay opaque and high-contrast.

Blue information, green success and red critical meaning remain semantic and explicitly labelled. Gold is not a universal status colour. Never add fictional live telemetry, decorative benchmark scores, playback controls or media-player metadata. Preserve read-only discovery, bounded measurement and native C11/Win32 ownership.

## Promotion sequence

- Publish one short, reproducible “inspect → measure → export report” walkthrough.
- Add versioned release notes that state tested OS, CPU family and exact workload conditions.
- Prepare sanitized example reports and a compatibility/limitations page.
- Ask developers and lab operators to complete one documented task and record consent-based feedback.
- Report downloads, completed first tasks and repeat use separately.

## Review metrics

Track exposure and referral, first successful diagnostic workflow, repeat workflow use, support resolution and consented audience recognition as separate measures. Mark unknown values **not_assessed**. Do not add hidden telemetry or collect machine-identifying data for marketing.
