# VentuSample Asset Workbench — NEXT-10

## Outcome
Apply file-workbench controls to audio assets and sample packs: inspect metadata, verify checksums, compare pack revisions and preview export changes. Preserve offline operation, deterministic rendering and existing pack contracts.

## Known / Inferred / Unknown
- **Known:** VentuSample has a C++20 audio core, WAV diagnostics, source evidence and versioned pack formats; Reaper owns project/preset/render orchestration.
- **Inferred:** A file asset inventory can be linked to existing creative-session and pack-audit records without changing audio engine behavior.
- **Unknown:** A future native Pytyliki audio/file adapter must prove bit-exact and output parity before replacing the declared C++20 domain implementation.

## Ten stages
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define audio asset evidence record | Existing pack manifest and audio diagnostics; schema vectors | Preserve pack v1/v2 compatibility | High | Ready |
| 2 | Record source file identity and SHA-256 | Existing evidence adapter; known payload digest | Hash is not provenance authenticity | High | Predicted |
| 3 | Compare pack revisions by manifest and content digest | Existing pack audit; add/remove/change fixtures | Distinguish metadata from audio render changes | High | Predicted |
| 4 | Preview export file list before writing | Reaper render orchestration; deterministic preview | No overwrite by default | Medium | Predicted |
| 5 | Add conflict-free output planning | Stage 4; same-name and case-collision tests | Recheck at execution boundary | Medium | Predicted |
| 6 | Preserve seed/preset/render identity in reports | ADR-0002; deterministic reference vectors | Do not rewrite render provenance | High | Predicted |
| 7 | Add bounded batch inspection for large audio folders | Streaming inventory; resource limits | Avoid decoding entire collections | Medium | Predicted |
| 8 | Add cross-repo native adapter contract | Reaper/Pytyliki boundary; schema parity | No new audio device or driver claims | Medium | Predicted |
| 9 | Verify numerical/audio output parity across changes | Named WAV fixtures; tolerances and hashes | Keep C++20 until proven parity | High | Predicted |
| 10 | Publish offline asset-workbench status and examples | Stages 1–9; CI and docs | Separate preview from final export | High | Predicted |
