# Copyright and source-provenance audit — OPlague

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 820 tracked paths.  
**Root license:** Apache-2.0 (root LICENSE).

## Result

No obvious vendored third-party source tree, external image/font payload, or upstream code directory was found in the tracked-path inventory.

## Reviewed provenance
- The Rust workspace is split into project-owned crates; their manifests describe package/dependency boundaries.
- No `vendor/`, `third_party/` or `upstream/` source directory was identified in the recursive tree.
- Shared `Ivan-VHS` branding and local SVG documentation are internal project assets, not evidence of an outside source.

## Risk and limits

Cargo crate dependencies and desktop build dependencies are external packages, not source copies visible in this tree. Their direct and transitive license compatibility, notices and SBOM coverage need a separate dependency-level review.

This is a current-tree path and document review, not a legal opinion, trademark clearance, exhaustive source-similarity scan, binary/media rights review, or audit of every historical branch and commit. Where provenance is unknown, confirm it with the author/rightsholder; do not infer infringement from a filename or license difference.

## Maintainer checklist

- Keep attribution and license notices with any permitted third-party component.
- Do not describe third-party package dependencies as project-authored source.
- Keep the root project license aligned with verified ownership.
- Run a dependency license/SBOM review when package manifests or build configuration change.
