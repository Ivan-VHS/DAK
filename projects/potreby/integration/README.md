# Potreby ecosystem integration

The build owner is DAK. The current native game target uses the C17 combat core and the vendored HopeYouRise runtime. Reaper remains the policy/toolchain layer; it does not replace the native combat implementation.

## Connected input contract

SAM's Apache-2.0 `EcosystemFrameInputV1` header is vendored at `vendor/sam/`. The C17 adapter `sam_frame_input_v1.h` validates the v1.0 record, checks the ABI layout and converts it to the DAK-owned `DakGameInputEvent`. The push helper delivers the event through `dak_game_input_push`. The CTest `potreby-sam-frame-input-abi` covers layout, invalid headers, conversion and queue delivery.

## Other repository material

See `ecosystem-dependencies.v1.json` and `ECOSYSTEM_BUILD_MAP.md` for exact pins and roles. Reaper is a build-time compiler/toolchain and policy input. OPlague and Pytyliki are isolated QA tools. VentuSample can generate an optional audio review artifact; it is not automatically copied into the game package. Kaskad and Kungen remain documentation/research references.

## Animation bridge status

`PotrebyDakAnimationBridge` is **not build-integrated**. Its checked-in source currently references `DakGameAnimationPlayer` and APIs that are absent from the current `include/dak/game/animation.h`. The render header/source also disagree about the animation pose/frame types, and the existing bridge CI expected CMake targets that are not declared. See `animation-bridge-status.v1.json`.

The native game therefore continues through the current `dak_potreby_hyr_engine` / HopeYouRise integration. The animation bridge must remain out of the build until the public animation/render contracts and tests are reconciled.

## Artwork status

The first 15-fighter full-body atlas from Potreby is now vendored at `assets/fighters/fighter-sprite-atlas-1.png`. Its 1280×864 PNG checksum matches the DAK sprite index exactly; the current index and asset manifest now describe the 15-fighter roster and mark those source poses ready. The package target verifies the hash and includes the atlas plus index.

This is one source pose per fighter, not a sequence of animation frames or authored hitbox/timing data. The 64×64 atlas elsewhere in Potreby is portrait artwork and is not used as a fight sprite. The separate second atlas for fighter IDs 16–30 is unavailable and not part of the current 15-fighter roster.

## Native build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build --parallel --target \
  dak_game_engine_tests \
  dak_potreby_combat_tests \
  dak_potreby_round_director_tests \
  dak_potreby_hyr_ai_tests \
  dak_potreby_hyr_engine_tests \
  potreby_sam_frame_input_abi_tests \
  potreby_native potreby-package
ctest --test-dir build --output-on-failure \
  -R 'dak-potreby|dak-game-engine-core|potreby-sam-frame-input-abi|potreby-native-smoke'
```
