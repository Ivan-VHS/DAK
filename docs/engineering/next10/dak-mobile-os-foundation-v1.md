# NEXT-10 — DAK Mobile OS standalone foundation v1

**Task:** `dak-mobile-os-foundation-v1`  
**Repository:** `Ivan-VHS/DAK`  
**Branch:** `feat/dak-mobile-os-standalone-v1`

## Observed baseline

- Existing `mobile-dak/` is DAK ANTHEM PWA/Android companion, not a bootable OS.
- DAK repository already owns kernel, services, CMake and C11 tests.
- The exact mobile reference device/codename is not selected.
- The uploaded mobile OS engineering guide recommends an AOSP/GKI/Treble first platform for practical smartphone hardware support.

## Ten-stage rolling forecast

| # | Stage | State | Acceptance / dependency |
|---:|---|---|---|
| 1 | Separate DAK Mobile OS from DAK ANTHEM | Implemented | Independent `mobile-os/` product tree and explicit boundary docs |
| 2 | Define platform and ownership architecture | Implemented | AOSP/GKI/Treble baseline; Vendor/BSP separation; DAK service ownership |
| 3 | Define all 13 feature contracts | Implemented | Feature descriptions, bounds, integration boundaries and acceptance rules |
| 4 | Implement portable C11 policy core | Implemented | 13 bounded policy decisions; strict warning build |
| 5 | Add native regression coverage | Verified locally | CMake build and CTest pass |
| 6 | Add machine-readable mobile system contract | Implemented | Valid JSON contract and release gates |
| 7 | Document device port, security and OTA | Implemented as design | No device-specific or release claim without target hardware |
| 8 | Select and qualify reference phone | Blocked / input required | Exact model, codename, unlock/restore proof, BSP/kernel provenance |
| 9 | Build and boot base image on hardware | Blocked by stage 8 | Platform build, signed test image, serial/pstore and hardware smoke evidence |
| 10 | Integrate privileged services and qualify release | Planned | SELinux, HAL, Mora Mobile, A/B OTA, CTS/VTS and physical regression |

## Language selection

- C11: native bounded policy engine and regression tests.
- JSON: machine-readable mobile system contract and task metadata.
- Markdown: architecture, feature, porting, security and roadmap documentation.

No new Reaper or Pytyliki compiler/runtime feature is introduced by this foundation slice. Service-policy routing and hardware adapters remain governed by the DAK language profile.

## Verification

Host commands:

```sh
cmake -S mobile-os/native -B build/dak-mobile-policy -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
cmake --build build/dak-mobile-policy --parallel
ctest --test-dir build/dak-mobile-policy --output-on-failure
```

A successful host test validates only the portable policy library. It is not proof of Android build, system service privilege, image generation, bootloader compatibility or physical-device behavior.

## Known / inferred / unknown

- **Known:** mobile ANTHEM is a companion shell; the new policy core is portable C11; the host regression suite passes.
- **Inferred:** AOSP/GKI/Treble is the most practical initial smartphone port route described in the uploaded engineering guide.
- **Unknown:** reference phone, chipset/BSP access, exact partition map, vendor licensing, modem/camera/GPU readiness, signed AVB chain and physical boot status.

## Next execution loop

The next ready stage is reference-device selection and source/BSP reconnaissance. It cannot be completed by guessing: a concrete supported model and codename are required. All ordinary documentation and host-side work in this foundation slice is complete; hardware and release actions remain gated.
