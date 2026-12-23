# DAK Universal Loader — import bundle

This PR carries one validated project artifact available in the ChatGPT file library. It is **not** a reconstruction of the last 1,000 conversation threads.

Download the ZIP from this directory and extract it at the repository root. The archive contains the intended source paths under `tools/dak-universal-loader/` and a root-level `.github/workflows/dak-universal-loader-verify.yml`.

Expected archive SHA-256:
`f3c47e0a57ec0c978bae0eb40f368a24e3c72f272d668f5394cfb9e3fb3d4955`

The 17-entry source bundle excludes Python caches and the locally compiled host-probe executable.

## Validation performed

- Python unit tests: **10 passed**.
- C11 host probe compiled with `-std=c11 -Wall -Wextra -Werror -pedantic`; Linux x86_64 execution reported `device_mutations: 0`.
- JSON schema/example documents: parsed successfully.
- Reaper flow structural checks: passed.
- ZIP integrity check: passed.

Windows and macOS execution were not performed. This tool downloads and validates packages and supports dry-run planning; it does not flash devices, unlock bootloaders, install operating systems or write device partitions. Signature-required packages remain blocked until publisher-signature verification is implemented.
