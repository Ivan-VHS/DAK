# Visual Pipeline Adoption — DAK Graphics

**Role:** shared graphics capability contracts, native compositor integration and platform backends for DAK desktop and DAK Anthem.

## Adopted work

- Consolidate renderer feature negotiation behind a versioned graphics capability record. Record active backend (CPU reference, Vulkan, Direct3D 12, Metal), adapter capabilities, memory budget and fallback reason.
- Keep desktop and mobile product targets independent while sharing only stable renderer-neutral material, frame, accessibility and resource contracts.
- Define a render-graph ABI for opaque/translucent/UI passes, depth and color attachments, resource barriers, async compute eligibility, GPU timestamps, device-loss recovery and explicit lifetime management.
- Implement scalable presets from Economy to Cinematic. Unsupported or power-expensive features must be disabled with a visible reason.
- Preserve screen-space UI and accessibility layers outside scene-only camera shake, blur, grading and other post effects.
- Add visual regression scenes and a backend conformance matrix; CPU reference output is the deterministic comparison baseline where practical.
- Treat neural rendering, ray tracing, foveated VR, virtual texturing and multi-bounce GI as optional backend features requiring capability detection and visual/performance evidence.

## Acceptance gates

1. The graphics API contract is versioned and validated on desktop and mobile separately.
2. Every optional feature declares capability, memory cost, performance tier and fallback.
3. Device loss and resource rebuild tests pass without leaking or corrupting state.
4. UI accessibility, touch/keyboard input and high-contrast themes remain independent of scene effects.
5. DAK never reports a backend feature as implemented until a runnable test and captured evidence exist.

## Consumers

Potreby and HopeYouRise consume the renderer-neutral contracts; Reaper authors typed render graphs; Pytyliki supplies hardware evidence; OPlague supplies driver compatibility evidence; Builder-UPT packages deterministic assets.
