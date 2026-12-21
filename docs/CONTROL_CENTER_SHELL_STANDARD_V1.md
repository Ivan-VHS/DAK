# Ivan-VHS Control Center Shell Standard v1.1.0

**Status:** proposed through the 2026-12-16 synchronization pull request.  
**Publisher / reference implementation:** `Ivan-VHS/DAK/control-center/`.

## Purpose

The portfolio uses one shared Control Center presentation and catalog-validation contract. Each product repository keeps a local, reviewable copy of the shell so its Control Center works from that repository checkout without fetching executable code from another repository.

The shell is a navigation and inventory surface. A catalog entry or file path is not proof that an application is production-ready; the catalog status must remain truthful.

## Shared implementation

The v1.1.0 shared files are:

- `control-center/app.js` — catalog rendering, filters, search, and navigation.
- `control-center/validate.py` — repository-side catalog validation.

The existing `index.html` and `styles.css` remain compatible with this release. They are not reformatted or replaced in this synchronization.

## Consumer repositories

The v1.1.0 rollout targets these repositories:

- `Ivan-VHS/DAK`
- `Ivan-VHS/Pytyliki`
- `Ivan-VHS/Reaper`
- `Ivan-VHS/OPlague`
- `Ivan-VHS/VentuSample`
- `Ivan-VHS/Kaskad`
- `Ivan-VHS/Ynifed`
- `Ivan-VHS/MEMENTO`
- `Ivan-VHS/SAM`
- `Ivan-VHS/Kungen`

Each consumer retains its own `control-center/catalog.json`, product identity, main application entry point, feature inventory, and domain-specific documentation.

## Non-negotiable boundaries

1. Do not replace or consolidate product source trees merely because their Control Center lists similar application names.
2. Do not copy one repository's `catalog.json` into another repository.
3. Do not turn this shell into a runtime dependency or network loader for another repository's JavaScript.
4. Do not change application ownership, public APIs, ABI, build graphs, or release contracts as part of a shell synchronization.
5. Keep product-specific status labels and paths accurate; a shell cannot upgrade a prototype to a production application.
6. Keep audio generation and DSP implementations in VentuSample. The common shell is not an audio module.

## Catalog and navigation contract

The local catalog must contain:

- product identity and repository name in `owner/name` form;
- a `links` object with repository, README, architecture, Actions, releases, and security URLs;
- a main application name, role, repository-relative path, and lifecycle status;
- uniquely identified groups of application or component entries.

All catalog links must use HTTPS and remain within that consumer's own `github.com/<owner>/<repo>` path. All source paths must be relative to the repository root and must not traverse outside it. The renderer uses text nodes rather than injecting catalog values as HTML and opens external tabs with `noopener noreferrer`.

## Updating the shared shell

1. Change the reference implementation in `DAK/control-center/app.js` and/or `DAK/control-center/validate.py`.
2. Increment the version in `federation/control-center-shell.v1.json` and update this standard when the contract changes.
3. Propagate the same source files to every consumer in a dedicated branch and pull request.
4. Preserve each consumer's `catalog.json`; run the local validator and relevant repository CI.
5. Merge only after review and required checks. Do not force-push or bypass branch protection.

This is a vendored, versioned distribution model: the DAK copy is the publisher/reference implementation, while each repository's checked-in copy remains the version actually executed in that repository.
