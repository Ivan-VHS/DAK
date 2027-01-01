# VENTU language federation profile v1

**Canonical profile:** federation/language-profile.v1.json  
**Schema:** schemas/ivan-vhs.language-profile.v1.schema.json  
**Federation coordinator:** https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FEDERATION_4X_V1.md

## Language ownership

VENTU owns audio-project meaning: typed audio graphs, sample/frame/time domains, channel layouts, sample formats, DSP-domain algorithms, offline render planning, budgets and provenance. The existing C++20 renderer and C11 DSP base are implementation assets; they do not imply that the proposed .vnt source compiler is finished.

The Sonic Language is a descriptive vocabulary/metadata layer for sound identity, style, articulation, expression, structure and terminology. It is not a command language and does not compile descriptions into DSP calls implicitly.

## Compiler maturity

| Layer | VENTU .vnt | Sonic metadata |
|---|---|---|
| Source grammar | Specified | Vocabulary specified |
| Lexer/parser | Not implemented | Not implemented |
| AST / typed graph | Typed graph contract specified | Metadata model specified |
| Type/unit analysis | Specified | Descriptive constraints only |
| Compiler / lowering | Not implemented as a source pipeline | Not applicable |
| Renderer | Existing C++20 offline renderer | Not applicable |
| CLI / IDE | Product tooling exists; source-language services remain partial | Documentation/UI surfaces only |

Do not label the audio renderer as a .vnt compiler. Do not treat JSON Schema or Quantum Audio Chain contracts as proof that every source adapter exists.

## Cross-language boundaries

- REAPER may orchestrate bounded audio work through a future explicit graph/chain envelope. The current exchange is specified-only; there is no general REAPER-to-VENTU runtime gateway.
- PYTYLIKI may provide generic CPU/SIMD/memory primitives only after an explicit C ABI, target, ownership and deadline contract is implemented. It does not own VENTU's audio-domain algorithms.
- OPlague/OPLAG has no direct audio-domain dependency. VENTU does not inspect, load or mutate platform drivers.
- A DSP operation must be owned by exactly one repository. Existing migrated audio algorithms remain VENTU-owned; reusable generic system primitives remain PYTYLIKI-owned.

## Runtime and safety

The default execution model is offline rendering. Graph cycles require declared delay; formats, rates, layouts, frame counts, units and resource budgets are explicit. Deterministic render claims require fixed inputs, seed, toolchain, parameters and provenance. No external language adapter is allowed inside an audio callback unless a separate real-time admission contract proves preallocation, bounded execution, nonblocking behavior and target-specific worst-case deadlines.

All imported manifests are untrusted data. Native dynamic loading, network access, driver operations and hardware writes are denied by default.

## Verification

The machine-readable profile is intentionally honest about missing .vnt frontend layers. It can be inspected with the repository's existing JSON tooling; the same profile schema is mirrored by all federation peers for offline validation.
