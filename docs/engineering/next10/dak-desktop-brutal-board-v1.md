# DAK native desktop brutal-board refresh

## Outcome
Replace the native host desktop dark rounded-card look with a flat, high-contrast editorial board: warm-white surfaces, hard black rules, cobalt action color and restrained red status. DAK remains the standalone desktop product surface; no wallpaper or nested shell is introduced.

## Ten-stage rolling forecast
1. **Palette boundary** — add a C11 host-UI palette API; acceptance: non-null semantic roles and valid hex colors. Status: implemented in branch; test added, not run here.
2. **Qt consumption** — use the C palette in native window and app-card styles. Acceptance: style roles come from one palette. Status: implemented in branch.
3. **Catalog interaction** — preserve search, category filtering and launcher behavior. Acceptance: existing native catalog tests pass. Status: pending CI.
4. **Accessibility** — retain keyboard focus and legible contrast. Acceptance: focus styling and palette contrast review. Status: pending.
5. **Window lifecycle** — preserve launch, process output and close behavior. Acceptance: existing desktop smoke test passes. Status: pending.
6. **Windows build** — compile with Qt 6.4+ and MSVC. Acceptance: CI Windows build. Status: pending.
7. **Linux build** — compile the portable host target. Acceptance: CI build. Status: pending.
8. **Kernel boundary** — verify the host desktop does not claim kernel compositor or device authority. Acceptance: README/status review. Status: pending.
9. **Visual evidence** — capture the native host window on a clean Windows desktop. Acceptance: screenshot from a real Windows run. Status: pending; current preview is illustrative.
10. **Release readiness** — review diff, PR checks and packaging impact. Acceptance: required checks green and human review. Status: pending.

## Known / inferred / unknown
- **Known:** desktop-native is a Qt 6 host application, distinct from the experimental kernel boot path; current catalog and launcher tests already exist.
- **Inferred:** the Brutal Board palette can be applied without changing catalog behavior.
- **Unknown:** final appearance across Windows scaling/DPI profiles until a native Windows build is run.
