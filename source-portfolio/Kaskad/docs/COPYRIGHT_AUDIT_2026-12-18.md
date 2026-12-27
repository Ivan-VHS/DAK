# Copyright and source-provenance audit — Kaskad

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 709 tracked paths.  
**Root license:** Apache-2.0 (root LICENSE).

## Result

The repository contains an explicit provenance policy and bibliographic practice for separating original Kaskad research from cited external works.

## Reviewed provenance
- `docs/ATTRIBUTION_AND_RIGHTS.md` explicitly limits the Ivan-VHS authorship claim to original Kaskad materials and says not to claim classic mathematical results, publications, third-party code, data, images or separately contributed material.
- The same policy requires source repository/commit/date, transferred scope, license and limitations to be retained for integrations.
- The tracked-path inventory did not identify a third-party vendored source tree, external image/audio payload, or bundled font directory.

## Risk and limits

Mathematical references and research claims still need citation accuracy and careful quotation limits. A source-tree scan does not validate the originality or priority of every theorem, proof, formula, dataset or claim.

This is a current-tree path and document review, not a legal opinion, trademark clearance, exhaustive source-similarity scan, binary/media rights review, or audit of every historical branch and commit. Where provenance is unknown, confirm it with the author/rightsholder; do not infer infringement from a filename or license difference.

## Maintainer checklist

- Preserve author and source records for cited or integrated material.
- Do not extend the repository's copyright claim over external works.
- Keep a citation/attribution record for any future external code, data, text, image or font.
- Re-run the provenance review when new external research materials or source integrations are introduced.
