# DAK native boot evidence

Host-side Swift 6 inspector with a small C11 exact-marker recognizer. It reads captured serial text and distinguishes no marker, the precise currently implemented `DAK_BOOT_OK stage=1` marker, duplicates and malformed/future marker claims.

This tool is not linked into the freestanding kernel and does not infer later boot stages from a Stage 1 message. It has no privileged operations and performs no device access.

Run `swift test --package-path native-boot-evidence` from the repository root.