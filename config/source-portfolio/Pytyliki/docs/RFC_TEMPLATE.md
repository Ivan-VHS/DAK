# RFC-XXXX: <concise title>

- **Status:** Draft | Proposed | Accepted | Rejected | Deferred | Superseded
- **Owner:** <maintainer or domain>
- **Created:** YYYY-MM-DD
- **Target release:** <SemVer or none>
- **Target profile:** <triple/profile ID and version>
- **ABI/object format:** <exact ABI and format>
- **Affected contracts:** <IDs and versions>

## Summary and motivation

Describe the hardware, binary-layout or toolchain problem and the evidence requiring a change.

## Scope and ownership

Identify the Pytyliki component and, when relevant, the KREMNIY profile surface. State what remains Reaper policy, DAK kernel authority or Repository OS lifecycle responsibility.

## Normative semantics

Specify exact token/EBNF changes only when a source frontend exists. For layout changes, define scalar widths, size, natural/effective alignment, array stride, struct member order, packing, explicit offsets, union behavior, tail padding, bit-field status and overflow rules.

## Target and ABI

Pin architecture, data model, endianness, calling convention, object format, freestanding/hosted model, allocator policy, red-zone/stack rules and target-specific exceptions. Never conflate SYSV64 with DAK DABI64.

## Address and hardware domains

Define `phys`, `virt`, `mmio`, `port` and `dma` semantics, extent, permissions, ordering, mapping evidence, capability requirements and trusted adapter boundary. No declaration may create hardware authority.

## Diagnostics and error behavior

List stable error IDs, invalid inputs, ordering/precedence and any source-span requirements.

## Safety and resource constraints

State allocation behavior, fixed capacities, integer bounds, interrupt-context restrictions, volatile/atomic/fence rules and failure containment.

## Compatibility and migration

Explain ABI/schema/source compatibility, versioning decision, target-profile impact, migration sequence and deprecation.

## Conformance evidence

List positive and negative test fixtures, exact status codes, static assertions, compiler-reference comparisons, ELF/object inspection, repeat-build hashes and CI jobs. Distinguish external reference-compiler evidence from a native Pytyliki emitter.

## Implementation plan and rollback

Identify code/header/docs/build changes and how the change can be reverted safely.

## Open questions

- <question, owner and evidence needed>
