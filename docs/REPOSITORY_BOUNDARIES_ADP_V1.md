# Duck OS — ADP repository boundary

**Canonical domain:** Duck OS boot/kernel/platform, device lifecycle and the canonical MORA desktop/session shell.

## Owns
- Boot chain, early kernel and platform-specific system contracts.
- Native OS services, device lifecycle, driver integration and platform authority.
- MORA desktop/session/compositor and OS-owned applications.
- OS packaging, system configuration and platform integration.

## Does not own
- General-purpose language semantics and compiler/runtime (Reaper).
- Generic CPU/ISA/SIMD measurement and bounded native libraries (Pytyliki).
- Read-only driver-package/device evidence (OPlague).
- Audio-domain processing or sample-generation modules (VentuSample).
- Fleet auto-merge control (SAM).

## Permitted collaboration
- Consume Reaper source-level policy contracts with maturity accurately stated.
- Consume Pytyliki native mechanisms only via pinned ABI/library contracts and target tests.
- Ingest OPlague reports as read-only evidence; device lifecycle decisions remain in Duck OS.
- Host MEMENTO panels through an explicit versioned adapter; the panel does not own the desktop shell.

## Prohibitions
- Do not infer kernel capability from browser or host desktop previews.
- Do not treat a policy document or capability ledger as native enforcement without implementation evidence.
- Do not create competing desktop/compositor implementations in peer repositories.
- Do not host audio-domain modules outside VentuSample.

**Default:** Duck OS owns platform execution; peer projects remain bounded providers or evidence sources.

Canonical policy: https://github.com/Ivan-VHS/Reaper/blob/main/docs/ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md
