# Copyright and source-provenance audit — VentuSample

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 797 tracked paths.  
**Root license:** Apache-2.0 (root LICENSE).

## Result

No obvious external audio/sample library dump, vendored third-party source directory, or externally hosted art/photo payload was identified by the tracked-path inventory.

## Reviewed provenance
- The source and native DSP modules are maintained in the project tree; audio-related contracts and tests are present as project files.
- No `vendor/`, `third_party/` or `upstream/` source tree was identified.
- The inventory did not reveal stored MP3/WAV/OGG sample packs or third-party image/font files. This is a path-based finding, not a binary content inspection.

## Risk and limits

Build tools, compiler packages and any transitive dependencies declared through the build system remain external dependency surfaces. Their licenses and notices are not certified by this source-tree audit.

This is a current-tree path and document review, not a legal opinion, trademark clearance, exhaustive source-similarity scan, binary/media rights review, or audit of every historical branch and commit. Where provenance is unknown, confirm it with the author/rightsholder; do not infer infringement from a filename or license difference.

## Maintainer checklist

- Keep attribution and license notices with any permitted third-party component.
- Do not describe third-party package dependencies as project-authored source.
- Keep the root project license aligned with verified ownership.
- Run a dependency license/SBOM review when package manifests or build configuration change.
