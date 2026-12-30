# Duck application compatibility and Mora personalization v1

**Owner:** Duck OS integration, with Reaper as the policy language  
**Contracts:** \`duck.application-compatibility.v1\`, \`duck.application-attestation.v1\`, \`duck.desktop-personalization.v1\`  
**Status:** Reaper policy and conformance fixtures added; platform effects remain adapter-gated.

## Scope and ownership

Reaper owns deterministic manifest validation, compatibility decisions, user-profile validation and request composition. Duck's native services and kernel remain the only owners of process creation, file installation, privilege changes, font registration, display composition and persistent settings. This is a policy layer, not a second OS runtime.

The new source modules are:

- \`DAK/compat/application_compatibility.rpr\` — application manifests, ABI/architecture matching, adapter maturity, attestation binding, launch admission and installer policy.
- \`DAK/ui/personalization.rpr\` — Mora theme, typography, font, wallpaper and profile export policy.
- \`examples/compatibility-personalization.rpr\` — positive and negative conformance fixtures.

The matching JSON contracts are in \`schemas/duck-application-compatibility.v1.schema.json\` and \`schemas/duck-desktop-personalization.v1.schema.json\`.

## Application compatibility

An application manifest binds an ID and generation to its package kind, binary format, source architecture, ABI, compatibility mode, adapter ID, installed path, argument vector, SHA-256 digest, signer identity, requested capabilities, privilege level and install state.

The adapter registry describes the exact source format, source architecture, host architecture, ABI and mode it accepts. A mode name is not implementation evidence. Admission rejects stale generations, unsafe path components, capability amplification, invalid argument vectors, untrusted attestations, privileged requests and automatic execution.

The first compatibility catalogue is deliberately conservative:

| Surface | Policy maturity | Meaning |
|---|---|---|
| Duck x86_64 static ELF64 / DABI64 v1 | \`policy-only\` | Reaper can validate a manifest and compose a DABI64 launch request. The active native kernel still lacks the complete process-spawn dispatcher and user-mode loader, so this is not a running application. |
| PE32 / PE32+ | \`inspect-only\` | Existing PE metadata inspection can be used for bounded format/section/import review. This entry does not execute Windows binaries. |
| Wine / Proton / WoW64 | \`unavailable\` | No corresponding native runtime adapter is registered. A profile or prefix alone cannot make a binary executable. |
| Rosetta 2 / ARM64EC / x86-to-ARM translation | \`unavailable\` | These are foreign platform mechanisms and are not implied by CPU architecture labels. |
| Script isolation | \`planned\` | Script manifests are data-only until a bounded interpreter and sandbox adapter are implemented. |

DXVK, VKD3D, DirectX translation, Glide wrappers, shader injectors, anti-cheat compatibility and graphics post-processing remain separate graphics/runtime adapter work. They are not launch privileges and are not enabled by this change.

## Installer and executable safety

The launch contract never builds a shell command. The command line is an argument array, the working directory and executable path are component arrays, and paths must stay inside an approved installed root. A request is not allowed to auto-run, self-elevate or bypass UAC/SmartScreen/Gatekeeper, Mark of the Web, signature policy or application-control policy.

Installer admission requires a staged package, a matching trusted attestation, a malware state of \`clear\`, explicit user approval and \`package.install\` plus \`fs.write\` capabilities. Unattended switches such as \`/S\`, \`/quiet\`, \`/qn\`, \`/verysilent\`, \`--silent\` and \`--unattended\` are denied by this initial policy. No MSI/MSIX/AppX/Setup.exe/deb/rpm/Flatpak/Snap/AppImage/DMG/PKG installer is run: the native package service is not connected to this policy yet.

SHA-256 identifies the file bytes. It does not establish publisher identity or malware safety by itself. The attestation must come from the native digest/signature/provenance and security verifiers and must bind the exact application ID, generation, digest and signer. Missing, mismatched, revoked, suspicious or unknown evidence fails closed; a contextual text match is not a malware verdict.

## Mora personalization

Theme profiles support dark, light and high-contrast presentation while retaining the canonical Duck black/white/yellow palette. Profiles also describe density, opaque/acrylic/mica/frosted material preference, corner radius, 25-percent display-scale steps, reduced motion, taskbar/dock, icon pack, cursor theme and sound scheme. An unavailable material renderer degrades to an opaque surface rather than claiming glass effects were applied.

Typography profiles record family, TTF/OTF/TTC or web WOFF/WOFF2 format, weight, pixel size, tracking, hinting, grayscale/subpixel smoothing, fallback families and Unicode coverage for Latin, Cyrillic, CJK, emoji, symbols and Arabic. WOFF/WOFF2 remain web assets; system-font registration is not implemented here. User-font installation and cache rebuilds wait for a native font service.

Wallpaper profiles cover static images, slideshows, time-of-day, dynamic, animated, live and parallax modes; fill/contain/tile/stretch/center fitting; per-monitor/span/mirror layout; and an explicit SHA-256 digest. Unsafe path components are rejected. When reduced motion is enabled, animated/live/dynamic/parallax requests are downgraded to a static presentation. Actual image decoding, slideshow scheduling, video playback and compositor integration remain native service work.

The profile store export path is local-user-profile only in this slice. Cloud sync, MDM, GPO, SCCM/Intune, profile replication and cross-device settings sync require separate authenticated services and conflict/recovery contracts.

## Verification

From the DAK repository root, with the pinned Reaper checkout available at \`ecosystem/Reaper\`:

~~~sh
PYTHONPATH=ecosystem/Reaper python -m reaper --check DAK/compat/application_compatibility.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --check DAK/ui/personalization.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper examples/compatibility-personalization.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --engine vm examples/compatibility-personalization.rpr
~~~

The fixtures cover native DABI64 request composition, PE metadata-only inspection, unavailable Wine, missing capabilities, path traversal, automatic execution, non-clear scanner states, silent installer flags, unavailable package/font/wallpaper services, the canonical color palette, user-font/web-font separation, reduced-motion fallback and combined profile validation.

A passing Reaper fixture demonstrates the reference-policy behavior only. It does not prove a PE loader, Wine/Proton runtime, installer, font service, compositor, kernel process dispatcher or booted Duck desktop integration. Those features can be promoted only after their native adapter, integration tests and exact-target evidence land.
