# Generation provider policy — local only

**Status:** enforced by the C++ request gate and a CMake/CTest contract check.

VentuSample does not call credit-billed model APIs. Remote generation is disabled, including services that advertise free tiers: those tiers, quotas and billing rules can change independently of the application.

## Disabled

- Remote model inference and cloud rendering.
- Remote music and sound-effects generation.
- Requests that consume provider credits or require a paid account.
- Automatic network fallback, retry, provider discovery or credential lookup.
- Unknown or newly added remote providers (fail closed).

## Kept available

- C++20 procedural music, sample and sound-effect synthesis.
- Local offline DSP, mastering, stem creation, WAV/MIDI export and pack manifests.
- The local game and Duck OS sound-theme pack renderer.

## Enforcement

- \`src/generation_provider_policy.hpp\` rejects remote backends, credit-consuming requests and network-dependent fallback.
- \`config/generation-provider-policy.v1.json\` is the machine-readable policy.
- \`schemas/generation-provider-policy.v1.schema.json\` constrains the policy to local-only values.
- \`tools/validate_generation_provider_policy.cmake\` fails CI if any remote/credit switch is changed or an allowlisted remote provider is added.
- \`tests/test_generation_provider_policy.cpp\` verifies local generation remains allowed and paid/remote requests are rejected.

The existing neural-system contract also keeps execution and inference disabled, while the ecosystem cloud adapter is disabled by default and has no implemented transport. These are not enabled by this policy.

To preserve the no-credit requirement, future provider work must not add an API key, remote SDK, billable fallback or hidden network request. The local generator remains the fallback because it is the only enabled backend.
