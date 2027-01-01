# DarkNight Letter Functions

Additive standalone C++20 component. Existing project files and README documents remain untouched.

- 59 independent callable functions: 26 Latin and 33 Cyrillic letters, including Ё.
- Strict UTF-8 decoding and malformed-sequence reporting.
- Case-insensitive letter dispatch through unique function pointers.
- Per-codepoint call records, byte offsets, vowel/consonant totals and non-letter counts.
- C ABI exports dn_resolve_letter_utf8 and dn_analyze_utf8 for FFI consumers.

Build:
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
  cmake --build build --parallel 2
  ctest --test-dir build --output-on-failure

The original DarkNightLoreEngine archive is separately preserved byte-for-byte.