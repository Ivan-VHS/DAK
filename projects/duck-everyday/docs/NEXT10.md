# NEXT-10 — Duck Everyday

## Known / Inferred / Unknown

- **Known:** DAK exposes a browser shell under `desktop/` and integrated project sources under `projects/`. This suite is a separate user-space PWA.
- **Inferred:** A local-first shared shell is the smallest safe delivery path for ten unrelated product domains.
- **Unknown:** Target browser matrix, user volume, accessibility conformance in actual assistive technology, field microphone support and future authenticated collaboration provider.

## Rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Shared contracts and product boundaries | Manifest declares all ten apps, local data policy and non-implemented integrations | Scope inflation; keep external services out of this release | High | Implemented |
| 2 | Core arithmetic and deterministic domain helpers | Node tests cover cents, split, balance, dates, forecast and list operations | Date/time drift; inject deterministic dates in tests | High | Implemented |
| 3 | Persistent workspace and attachments | IndexedDB schema, bounded attachment sizes, JSON backup/import | Browser quota; surface failure and keep user informed | Medium | Implemented, browser durability pending |
| 4 | Ten app workflows and seeded first-use data | Each app supports its primary local scenario and explicit sample data | Generic CRUD could hide domain edge cases; add targeted regression cases | Medium | Implemented, UI E2E pending |
| 5 | Offline shell and local-only asset policy | Service worker caches static same-origin assets; no external runtime font fetch | Browser cache differences; verify on target browsers | High | Implemented, browser matrix pending |
| 6 | Native C11 money primitive | CMake builds parser and exact minor-unit splitter; boundary tests pass | Integer overflow; reject before multiplication | High | Implemented |
| 7 | Duck launcher integration | Browser shell opens suite in a separate tab; no kernel/native launch claim | Pop-up blocker; report blocked launch visibly | High | Ready |
| 8 | CI and portable verification | Node and CMake jobs run on pull request and branch push | CI image/compiler drift; pin supported standards, keep tests portable | High | Ready |
| 9 | Browser accessibility and device matrix | Keyboard-only, screen-reader, reduced-motion, mobile and offline smoke tests | Assistive tech unavailable in CI; keep manual test record | Medium | Predicted |
| 10 | Reviewed release and native adapter decision | Versioned release artifacts with hashes; separate decision for any OCR/bank/AR/server integration | Release and third-party integrations require review and explicit approval | Medium | Predicted |

## Delivery rule

A feature is called implemented only for the exact local workflow in the manifest. Remote collaboration, OCR, transcription, spatial AR, bank connectivity, payment execution, medical decisions and native system-level integration remain out of scope until separately implemented and tested.