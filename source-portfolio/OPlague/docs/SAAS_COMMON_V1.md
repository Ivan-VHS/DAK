# SaaS Common v1 — OPlague read-only application adapter

OPlague vendors the canonical pure-policy Reaper module at
`integrations/reaper/saas_common.rpr`.
Source: `Ivan-VHS/Reaper/stdlib/saas_common.rpr`
at Reaper integration commit `f8a4e1d001ca89bf70a81364824ff3e2a984257a`.

The workbench uses only safe local metadata operations: required-field validation,
display escaping, filtering/pagination and public-field projection. No device state is
changed and no package is extracted, loaded, installed or executed.

The complete common module contains other pure SaaS policy helpers, but this app does not
activate billing, authentication, persistent rate limits, network access, webhooks or remote
storage. Reaper is a canonical source mirror; update the vendored file only from a reviewed
Reaper commit and keep the source commit recorded here.

CI parses and executes `integrations/reaper/workbench_shell_tests.rpr` against the pinned
Reaper runtime and checks `OPLAGUE_SAAS_COMMON_V1:PASS`.
