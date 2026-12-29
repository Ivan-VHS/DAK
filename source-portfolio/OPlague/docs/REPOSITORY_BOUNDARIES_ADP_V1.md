# OPlague — ADP repository boundary

**Canonical domain:** read-only device inventory and driver-package evidence.

## Owns
- PnP/device metadata, normalized hardware IDs and candidate matching evidence.
- Bounded INF/ZIP/UDRV inspection and selected signature metadata.
- OPL/OPLAG inspection semantics, typed inspection plans and ordered evidence records.

## Does not own
- Driver installation, loading, removal, enable/disable, firmware flashing or device mutation.
- Generic CPU/ISA/SIMD benchmarking or memory/ABI libraries (Pytyliki).
- OS kernel and device lifecycle (Duck OS).
- Audio workflows (VentuSample).
- General-purpose language semantics (Reaper).

## Permitted collaboration
- Consume Pytyliki generic bounded parsing/native primitives only through a versioned interface and parity evidence.
- Provide Duck OS with read-only, source-attributed device/package reports.
- Use its own OPL/OPLAG contracts without merging their grammars into Reaper or another peer language.

## Prohibitions
- No execution of inspected payloads, loading of inspected DLLs or modification of drivers.
- No statement that a signature or hash proves a package is safe or compatible.
- No copied kernel, generic benchmark or general security scanner implementation.

**Default:** read-only evidence; any device mutation remains outside OPlague.

Canonical policy: https://github.com/Ivan-VHS/Reaper/blob/main/docs/ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md
