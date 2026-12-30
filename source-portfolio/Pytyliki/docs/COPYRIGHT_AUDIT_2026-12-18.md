# Copyright and source-provenance audit — Pytyliki

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 1,366 tracked paths.  
**Root license:** MIT (root LICENSE).

## Result

The tracked tree contains explicit internal integrations rather than unmarked external imports.

## Reviewed provenance
- `THIRD_PARTY_NOTICES.md` identifies the bounded K3 implementation as a C11 adaptation from the sibling `Ivan-VHS/Kaskad` repository and points to the retained Apache-2.0 license text at `licenses/Kaskad-APACHE-2.0.txt`.
- `vendor/reaper_frontend/` identifies the lexer/parser/AST frontend as an internal snapshot from `Ivan-VHS/Reaper`, including the upstream commit, Apache-2.0 LICENSE and a NOTICE describing integration changes.
- These are same-owner project integrations. They are not relabelled as newly authored Pytyliki code; source provenance and license notices remain.

## Risk and limits

The repository contains Python tooling metadata and adapter manifests, but no obvious external vendored source tree or stored third-party photo/font/music payload was found by the tracked-path inventory. Transitive package licenses still require their own dependency/SBOM review.

This is a current-tree path and document review, not a legal opinion, trademark clearance, exhaustive source-similarity scan, binary/media rights review, or audit of every historical branch and commit. Where provenance is unknown, confirm it with the author/rightsholder; do not infer infringement from a filename or license difference.

## Maintainer checklist

- Keep third-party notices adjacent to copied components.
- Preserve upstream copyright and license texts where a permitted component is retained.
- Do not change the root project license to cover material whose rights have not been verified.
- Re-run the dependency license/SBOM review when package manifests or vendored sources change.
