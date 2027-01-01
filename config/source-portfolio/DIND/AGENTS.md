# Repository engineering instructions — DIND

## Product identity and boundaries

DIND is a hybrid animation and video-production pipeline. Its manifest-driven workflow coordinates visual references, character consistency, shots, keyframes, ComfyUI graph bindings, audio sources, finishing and Reaper integration. Keep it a pipeline/orchestration project rather than duplicating the full implementation of external runtimes.

The checked-in source bundle is assembled into host adapter sources by the repository's own assembly tool. Do not edit generated or extracted copies as the source of truth; change the tracked canonical inputs and regenerate through the documented workflow.

## Safety and correctness rules

- Resolve every user-provided path under the approved project root. Reject path traversal and symlink escapes; keep this fail-closed.
- Validate manifest schema, project bounds, character references, shot render modes, keyframe ordering and required first/last keyframes before invoking any external renderer.
- ComfyUI graph binding must update only declared node inputs and must fail closed for missing context or graph nodes.
- Keep deterministic seeds and frame-rate/dimension contracts explicit. Distinguish a planned graph from a submitted render and a submitted render from a verified output.
- Keep audio paths inside the project root and require referenced files to exist. Do not claim audio/video output quality without an actual render and output inspection.
- Reaper .rpr examples are source-level contracts. A syntax check is not proof that a host project opened or rendered successfully.

## Required validation

Run from the repository root:

~~~sh
python tools/assemble_source_bundle.py --extract
python -m compileall -q tools tests
python -m unittest discover -s tests -v
python tools/validate.py
~~~

For Reaper integration qualification, install the exact runtime commit pinned by .github/workflows/ci.yml, then run:

~~~sh
python -m reaper --check examples/short_anime.rpr
python -m reaper --check examples/audio_export.rpr
~~~

The GitHub Actions workflow verifies the checked-out DIND SHA-256 revision, installs the pinned Reaper runtime, and executes the Python and .rpr contract checks. Do not substitute a floating runtime version or bypass the SHA comparison.

## Change discipline

When changing a manifest or workflow, update its schema, validator and regression tests in the same change. Add negative tests for missing context, invalid boundaries and unsafe paths as well as positive-path tests. Preserve asset provenance, licenses and source attribution.

Report exact evidence: unit tests, manifest validation, syntax checks, actual renderer submission, rendered output and human inspection are different stages. Never describe a syntax pass as a completed render.
