# Potreby project-data validation migration receipt v1

**Status:** PARTIAL — pure cross-manifest validation rules are represented in Reaper.
**Target:** `reaper/tools/validate_project_data.rpr`
**Compatibility source retained:** `tools/validate_data.py`

## Ported

The Reaper module validates project/fighter/arena schemas, non-empty roster/records, unique fighter and numeric IDs, exact roster order, portrait metadata and unique atlas indices, unique arena IDs, stage/count consistency, the canonical 60 Hz rate, selected content-policy invariants, and safe source-of-truth path membership.

Path availability is provided as a normalized list by the host adapter. Reaper validates canonical relative paths and confirms that every required path is present in that supplied list.

## Retained host responsibilities

The Python script loads JSON from disk, resolves real filesystem paths, follows filesystem semantics, tests file existence and prints CLI output. Those operations are deliberately not replaced here: the Reaper filesystem capability and host adapter must perform the authoritative secure directory walk and JSON loading.

## Parity gaps and retirement gate

- Python `isinstance(x, int)` excludes floats and booleans. Reaper's current `kind()` maps integer and floating-point values to `number`; this first port requires whole-valued numbers but cannot reject `1.0` as distinct from integer `1`.
- Python `Path.resolve/is_relative_to/is_file` semantics, including symlinks and platform-specific path handling, must be implemented in a qualified Reaper host adapter. A provided path list alone is not a secure filesystem proof.
- The Reaper fixture has been authored but not executed in this run; no differential test against the Python validator has been run.
- The CLI caller has not been switched and the Python file remains.

Do not retire the Python validator until JSON/file host effects are available, path resolution is verified against traversal and symlink cases on target platforms, all validation branches pass differential tests, the Reaper fixture runs in CI, and a clean release invokes the Reaper validator.
