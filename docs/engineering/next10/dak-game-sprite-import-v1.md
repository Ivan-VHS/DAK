# NEXT-10 — DAK Game Sprite Import v1

**Branch:** `feat/dak-game-sprite-import-v1`  
**Outcome:** user-space image decoding, generation-safe sprite asset registration, platform texture-provider hand-off and render-catalog publication.

## Known / Inferred / Unknown

### Known
- DAK already owns `DakGameAssetRegistry`, `DakGameRenderCatalog`, `dak_game_render_build_frame()` and animation/render packet contracts.
- The existing asset registry is metadata-only and explicitly does not perform file I/O, decompression or GPU upload.
- The renderer builds CPU draw packets; a real platform graphics backend remains a separate host contract.
- Reaper Sprite Forge emits decoded straight-alpha RGBA8 and does not own DAK asset or GPU resources.
- DAK uses C17 for the host game engine and requires OS/kernel boundaries to remain separate.

### Inferred
- A codec-independent RGBA8 importer callback is the smallest reusable contract between DAK assets and a platform renderer.
- The host should decode/normalize outside the frame loop and publish immutable catalog views at frame boundaries.

### Unknown
- Which current Potreby/host window renderer will first provide the texture upload callbacks.
- Which GPUs/backends will qualify for texture-array upload, sampler/blend configuration and present.
- Measured decode/import latency and maximum practical texture atlas size on target machines.

## Forecast

| # | Deliverable | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect asset registry and render catalog owners | Confirm public APIs and DAK ownership | Avoid duplicating resources or changing sprite.set | High | Verified |
| 2 | Define bounded decoder/importer and provider ABI | Header declares format, size, ownership and callback contracts | GPU driver API not present; preserve provider boundary | High | In progress |
| 3 | Add BMP/TGA decoder and optional PNG/WebP codecs | Valid/truncated/unsupported fixtures decode or fail with exact status | Keep optional codecs optional for portable builds | High | In progress |
| 4 | Register assets and commit catalog pages/frames transactionally | Registry ready state, sorted catalog and failure rollback tests | Provider must clean resources it partially creates before returning error | Medium | In progress |
| 5 | Integrate animation/render modules and CMake targets | DAK game targets compile and import test target links | Existing modules were not part of the game-engine target | Medium | In progress |
| 6 | Add workflow sanitizer and codec dependency coverage | CI installs system codecs and runs C17 ASan/UBSan importer tests | Package install availability; keep BMP/TGA built in | High | Predicted |
| 7 | Connect Reaper Sprite Forge output to DAK RGBA8 import | Host passes output buffer without file round-trip and uses resulting asset ID in sprite.set | Reaper submodule pin is behind; avoid bulk submodule update | High | Predicted |
| 8 | Implement first platform texture provider | Provider creates/deletes resident texture-array layers on a named host backend | No current upload callback contract proven; qualify per backend | Low | Blocked |
| 9 | Submit GPU instance/batch data to a visible game window | Screenshot and device-specific render tests prove actual on-screen sprite | Existing packet builder alone is not GPU renderer | Low | Blocked |
| 10 | Qualify streaming, hot reload, device loss and target memory budgets | ASan/UBSan, resource saturation, device removal and target hardware evidence | Keep device/kernel work under existing capability and driver owners | Low | Predicted |

## Execution record

- Importer implementation remains user-space only.
- Built-in decoding covers 24-bit BMP BI_RGB and 24/32-bit true-colour TGA (uncompressed/RLE).
- PNG/WebP are enabled only when host system libraries are found during CMake configuration.
- The host texture provider is an explicit upload/destroy callback; its presence is not proof that a real GPU backend is connected.
- Only test results from the exact branch/commit may be marked Verified.
