# DAK read-only game detection migration receipt v1

**Status:** PARTIAL — profile catalogue validation and process-snapshot matching are represented in Reaper.
**Target:** `DAK/gaming/reaper_detection_policy.rpr`
**Compatibility source retained:** `DAK/gaming/detection.py`

## Ported

- Exact top-level catalogue schema and field set.
- Profile count bounds, safe profile/engine IDs, unique IDs, name bounds, optional engine fallback, and 1..32 executable names per profile.
- Safe basename-only executable profile entries and case-insensitive duplicate detection.
- Process snapshot bounds, positive whole-number PID checks, executable-name bounds and basename normalization for Windows/Unix paths.
- Exact executable-basename matching, ambiguous candidate reporting and the read-only/no-auto-activation result contract.

## Host responsibilities retained

Reading and validating the profile JSON file, secure file bounds/symlink checks, Linux `/proc` enumeration, Windows `tasklist.exe`, macOS `ps`, subprocess timeouts/output bounds, process path acquisition, window state, graphics context, user-session confirmation and actual gaming-policy activation remain host operations. The Reaper module accepts a process snapshot and never invokes OS commands or reads process memory.

## Known gaps

- Python uses Unicode `casefold()`; Reaper currently uses `lower()`, so exact Unicode caseless matching is not guaranteed.
- NUL/control-character validation in names and executable paths must be enforced by the JSON/process host provider; this Reaper policy validates bounds and path separators but does not yet implement a complete Unicode control-character predicate.
- Reaper's `number` kind does not distinguish integer-valued floats from integers.
- The Reaper fixture is authored but has not yet been observed executing in CI. No Python/Reaper differential run or caller switch is claimed.

Keep `DAK/gaming/detection.py` until the filesystem/process providers remain read-only and bounded, Unicode normalization and malformed-input parity are tested, the Reaper fixture executes in CI, and session confirmation remains mandatory at the consumer boundary.