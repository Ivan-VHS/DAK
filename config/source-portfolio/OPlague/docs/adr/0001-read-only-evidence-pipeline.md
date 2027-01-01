# ADR-0001: Read-only evidence pipeline

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** OPlague inspection and reporting

## Context

OPlague observes device and package metadata. Imported packages are untrusted, and a metadata match can be mistaken for a safety or compatibility verdict if collection, analysis and action are coupled.

## Decision

The pipeline is separated into domain records, bounded inspection use cases, platform acquisition adapters, pure analysis, deterministic reporting and presentation. Platform adapters provide observations; they do not decide compatibility. Candidate graphs and metric comparisons remain advisory evidence. Package payloads are never installed, extracted or executed.

## Consequences

Core parser/analysis/report tests must run without a Windows device or GUI session. Unknown, malformed and unsupported data remain explicit. Any device-changing capability remains out of scope and cannot be added as a hidden side effect.

## Verification

Run the offline unittest suite, parser-specific negative fixtures, schema validators and platform-gated Windows inventory tests separately.
