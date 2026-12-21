# NEXT-10 — Kavun Vision Search v1

**Task:** Add a consent-first similar-image search capability to Kavun, with the compact overlapping preview shown in the supplied UI reference.
**Repository:** Ivan-VHS/DAK
**Working branch:** `feat/kavun-vision-search-v1`
**Outcome boundary:** Implement and test the provider-independent native C core and its contract. Specify the overlay interaction. Do not claim that live web search is connected until a provider adapter and a real Kavun viewer exist.

## Known / Inferred / Unknown

- **Known:** `mora/apps.json` registers Kavun as the photo application. The current `ecosystem/mora/app.js` panel is a demo album with selectable text tiles, not a real photo viewer. The Qt native Mora window is an application catalogue, not a photo viewer. No reverse-image provider adapter is registered in the DAK tree.
- **Known:** DAK's engineering agreement requires bounded inputs, fail-closed external boundaries, a meaningful C implementation and regression tests for executable changes.
- **Inferred:** The requested small, slightly overlapping image card belongs inside the main photo viewer, anchored to the photo's upper-right/lower-right area with a close/collapse affordance and an expand-to-results action.
- **Inferred:** Automatic lookup should be available when the user enables it, but network access and upload of a derived image preview must be separate explicit permissions.
- **Unknown:** Which image-search provider will be used, whether credentials or a local service are available, and whether provider terms permit the intended query workflow.
- **Unknown:** The final native UI host/viewer integration point. Existing repository evidence does not show a production Kavun viewer.

## Rolling ten-stage forecast

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect Kavun, Mora, C build/test conventions and task rules | Required before defining ownership or writing | Repository tree, Kavun panel, CMake test pattern and `AGENTS.md` inspected | Search index is unavailable; use direct repository fetches | High | Verified |
| 2 | Specify viewer overlay, search states and privacy boundary | Locks observable behavior before the API | Feature contract documents overlay placement, loading/empty/error states, local-first search, consent and metadata stripping | Live search provider is not known; keep provider API abstract | High | Verified |
| 3 | Implement provider-independent C search planner | Provides an enforceable fail-closed native boundary | C API selects disabled/text/reverse-image mode from explicit preferences; original file is never marked for upload; sanitized-preview readiness is required | No network transport is part of this stage | High | Verified |
| 4 | Validate and rank external candidates | Prevents unsafe links and unstable preview selection | Bounded HTTPS-only URL/title/provider validation and stable descending score order; malformed host, user-info, control characters and overlong fields rejected | This is validation, not proof that a provider result is truthful | Medium | Verified |
| 5 | Add focused C regression tests | Every policy branch and hostile boundary needs executable evidence | Standalone C11 compile passed with -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror; contract tests passed for consent, sanitized-preview readiness, URL rejection, bounds and stable ranking | Full repository build remains unverified | High | Verified |
| 6 | Integrate the C library and tests into CMake | Makes the feature core buildable in the repository | Dedicated C11 library, compiler warnings, optional sanitizers and CTest entry are present in branch CMakeLists.txt | Full configure/build of the repository was not possible because the container could not resolve github.com | High | In progress |
| 7 | Register Kavun's feature contract and maturity accurately | Makes the capability discoverable without claiming a finished UI | Mora catalogue parses and points Kavun to the feature contract, native target and explicit partial maturity | Schema assumptions; preserve existing catalogue structure | Medium | Verified |
| 8 | Implement the actual viewer overlay and provider adapter | Required for real on-screen Internet results | Native/host viewer displays a real provider result and handles loading, no-match, error and open-source actions | Blocked by absent production viewer and unselected provider; do not substitute fabricated results | Low | Blocked |
| 9 | Run security and integration review | Confirms network consent, file privacy and link handling | Core is fail-closed; only HTTPS bounded URLs pass; original upload remains false; preview sanitization is explicitly a future adapter obligation, not verified by this core | Provider policies, image-byte scrubbing and remote content remain external trust boundaries | Medium | In progress |
| 10 | Build, run relevant tests and report exact maturity | Closes the task with reproducible evidence | Standalone C11 compile/test and isolated CMake configure/build/CTest passed; full repository CMake/CTest remains unrun; branch is ready for review | Full UI/provider acceptance remains blocked until stage 8 is unblocked | High | In progress |

## Acceptance invariants

1. The original photo remains local and is never uploaded by this core.
2. Network search is disabled unless the user enables it.
3. Uploading a resized, metadata-stripped preview requires a separate explicit permission.
4. Text-only search is allowed only when network permission and a local description are both available.
5. No provider result is shown as genuine until it comes from a configured adapter; no fabricated fallback imagery.
6. Candidate preview and source URLs must be HTTPS and bounded; invalid candidates are rejected.
7. The overlay is non-modal, dismissible and must not obscure the main subject or essential viewer controls.
8. UI must distinguish loading, match, no-match, offline/disabled and provider-error states.
9. Selecting/opening an external result is user initiated; source attribution remains visible.
10. This task must not claim full online search or completed native UI while the provider and viewer integration are absent.


## Milestone evidence — 2026-12-07

- **Implemented:** C11 request planner, explicit automatic/network/preview consent gates, never-upload-original invariant, readiness gate for sanitized derived previews, HTTPS-only bounded candidate validation and stable candidate ranking.
- **Integrated:** dedicated CMake library/test target with warning flags and optional ASan/UBSan; Kavun catalogue metadata points to the contract and accurately marks provider/viewer integration as pending.
- **Tested:** the C11 core/test logic compiled under GCC with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`; the contract tests passed.
- **Not tested:** full repository CMake configure/build/CTest; the execution container could not resolve `github.com` to clone the full tree.
- **Not implemented:** actual photo-viewer overlay, provider network transport, caption/vision model and EXIF/GPS byte-level scrubber. The repository currently contains only a demo Kavun panel and a native app catalogue, so stage 8 remains blocked.
- **Correction to the privacy claim:** `sanitized_preview_available` is a trusted caller assertion. The future adapter must demonstrate actual image resizing and EXIF/GPS removal before any upload implementation is accepted.


### Additional verification — 2026-12-07

- Recompiled the local C11 source and test with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`: passed.
- Configured, built and ran CTest in an isolated minimal CMake fixture using the same C source, public header and regression test: 1/1 passed.
- This fixture verifies the dedicated target pattern, not the full repository's configure/build.
