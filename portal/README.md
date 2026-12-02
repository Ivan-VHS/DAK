# Ivan-VHS ecosystem portal

A dependency-free, responsive static website introducing the six public Ivan-VHS repositories and their explicit integration boundaries:

- [DAK](https://github.com/Ivan-VHS/DAK) — experimental x86_64 operating-system foundation and release coordinator
- [Kaskad](https://github.com/Ivan-VHS/Kaskad) — mathematical source of truth, proof records and reference vectors
- [Reaper](https://github.com/Ivan-VHS/Reaper) — systems language, semantic specification and developer workbench
- [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) — native C11 processor-systems workstation
- [OPlague](https://github.com/Ivan-VHS/OPlague) — read-only device, driver-package and telemetry workbench
- [VentuSample](https://github.com/Ivan-VHS/VentuSample) — procedural offline audio workstation

## Local preview

Open `index.html` directly in a modern browser. The page has no build step, package manager, remote font, analytics script or runtime dependency.

## Languages

The interface supports English, Ukrainian, Russian and Simplified Chinese. The first visit follows the browser language; the selected language is stored locally in the browser when storage is available.

## GitHub Pages

The workflow at `.github/workflows/portal-pages.yml` publishes this directory to GitHub Pages when changes reach `main`.

Before deployment, open **DAK → Settings → Pages** and set **Build and deployment → Source** to **GitHub Actions**. The published URL is determined by the repository's Pages configuration; verify it in Settings after Pages is enabled.

## Vercel

The repository-root `vercel.json` sets `portal` as the static output directory. Import the DAK repository in Vercel and deploy from the repository root; no build command or framework is required.

## Unified Flow

The canonical dependency and migration topology lives in [`federation/unified-flow.v1.json`](../federation/unified-flow.v1.json); the accepted package envelope is defined by [`schemas/migration-package.v1.schema.json`](../schemas/migration-package.v1.schema.json). The portal presents the declared topology and maturity boundaries. Live workflow state remains authoritative in each repository's GitHub Actions and is not fabricated as a static dashboard metric.

## Content policy

The portal describes the repository state documented on the default branches. It distinguishes `DONE`, `PARTIAL`, `STUB`, `MISSING` and `DEPRECATED` work and does not imply that every peer project already runs natively inside DAK. Repository documentation remains the source of truth.
