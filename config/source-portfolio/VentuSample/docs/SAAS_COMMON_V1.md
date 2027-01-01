# SaaS Common v1 — VentuSample offline adapter

VentuSample vendors the canonical pure-policy Reaper module at
`integrations/reaper/saas_common.rpr`.
Source: `Ivan-VHS/Reaper/stdlib/saas_common.rpr`
at reviewed Reaper integration commit `f8a4e1d001ca89bf70a81364824ff3e2a984257a`.

The native C++20/C17 engine remains the only DSP/render implementation. The Reaper adapter
uses common helpers for manifest metadata validation, safe display text, local asset
filtering/pagination, allowlisted metadata projection and bounded offline render-budget
decisions. The quota helper is an in-process numeric policy calculation, not subscription
billing, a network quota service or persistent accounting.

The common library also defines SaaS-only data contracts; this offline product does not
activate identity providers, remote storage, payments, distributed queues, telemetry upload
or outbound webhooks. No code executes in the audio callback.

CI parses and executes `integrations/reaper/audio_shell_tests.rpr` using the pinned Reaper runtime
and checks `VENTUSAMPLE_SAAS_COMMON_V1:PASS`.
