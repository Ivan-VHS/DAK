# DAK ANTHEM — device verification report

**Report date:** 2026-12-08  
**Scope:** Existing DAK ANTHEM Android companion and PWA, plus the separate Linux OS foundation  
**Repository:** `Ivan-VHS/DAK`  
**Working branch:** `feat/dak-anthem-linux-os-foundation-20261208`  
**PR:** [#442 — DAK ANTHEM Linux OS foundation](https://github.com/Ivan-VHS/DAK/pull/442)

## Executive result

**No physical smartphone test has been performed.** This execution environment has no connected Android device and no `adb`, Android SDK or Gradle installation. Therefore this report does not claim a physical install, successful on-device launch, sensor readout, real radio operation, thermal behavior or device compatibility.

The evidence below is limited to source inspection and completed GitHub Actions jobs on Linux runners. A device-install/launch script is included at [`../android/device-smoke.sh`](../android/device-smoke.sh); it must be run from a workstation with an authorized physical Android phone and a built debug APK. Its install/launch/screenshot checks do not replace the manual native-feature checks.

## CI evidence

| Area | Observed result | Evidence and scope |
|---|---|---|
| PWA host bridge | **PASS — 9/9 Node tests** | [GitHub Actions run 47967301698](https://github.com/Ivan-VHS/DAK/actions/runs/47967301698). Tests cover browser-preview state, capability allowlist/grants, bounded arguments/responses, request correlation and stale session epochs. This is not a full browser UI or handset test. |
| Shared native Continuum core | **PASS — 2/2 CTest tests; 2/2 under ASan/UBSan** | [GitHub Actions run 47968166251](https://github.com/Ivan-VHS/DAK/actions/runs/47968166251), `native-core` job, commit `a5bb141271a71cb9c66dd550ce7194988d3bff41`. Tests: `dak-continuum-state` and `dak-ventusample-offline-preview`. This validates host native code, not Android JNI execution on a phone. |
| Linux AnthemBus core | **PASS — CMake build; 1/1 CTest** | [GitHub Actions run 47967301698](https://github.com/Ivan-VHS/DAK/actions/runs/47967301698), `linux-os-core` job. The C11 frame/transport library built and its protocol test passed. The same job then failed in the separate Reaper policy step because the test imported its module using a repository-root path that Reaper resolved relative to the test file. |
| Reaper service-manifest policy | **FIX COMMITTED; rerun not yet observed** | The import was corrected to a test-relative `../policy/service_manifest.rpr` path in commit `d751991079cb935876c23fa474a03a1eb88b1efe`. The updated workflow is queued; no pass is claimed yet. |
| Android Gradle tests and debug APK | **NOT YET VERIFIED** | The earlier Android job failed before Gradle started: `android-actions/setup-android@v3` attempted to install the obsolete SDK `tools` package. The workflow now uses setup-android v4. A successful Android test/build run and a downloadable APK have not yet been observed for this branch. |
| Physical smartphone | **NOT RUN** | No device was attached to this execution environment; no model/codename, Android build, install result, screenshot or device log was available. |

The native-core result above is a completed job on an ancestor commit in this same PR branch. It includes the CMake C++ language fix required by the VentuSample adapter. The subsequent workflow-only changes do not change that native source. Jobs for the current branch head were queued when this report was prepared; queued is not a pass.

## Functions present in the Android companion source

The following items are present in the repository implementation. Unless a CI result is explicitly listed above, these are **source-level capabilities, not physically verified functions**.

| Function | What the source implements | Limit |
|---|---|---|
| Native shell and module navigation | Jetpack Compose screen, adaptive grid and module cards | Android debug build/launch on a physical phone is still pending |
| Device context | Reads display dimensions/density, keyboard and pointer presence, external display presence, battery percentage/charging, Android thermal status (API 29+) and reduced-motion setting; publishes these fields to native GlobalState | Real values, refresh behavior and device-specific OEM behavior have not been measured on hardware |
| Processor snapshot | Pytyliki adapter reports logical CPU count and memory total/available where the host provider supplies them | No sampled CPU utilization or sensor temperature is claimed |
| K3 Workbench | Canonical K3 integer evaluation within signed `int64`, with depth/structure metadata | Not arbitrary precision and not the full Kaskad mathematics corpus |
| Reaper Evaluator | Pure signed-`int64` arithmetic expression path through the C17 lexer/parser, typed IR verification and checked execution; Android input is capped at 4096 UTF-8 bytes | Not general `.rpr` program execution; no shell, file, network or process effects |
| VentuSample Preview | Bounded deterministic offline stereo PCM generation, native ownership via opaque token/generation and downsampled waveform display | Not real-time audio, live device audio routing, DAW/VST/AU hosting or a production audio service |
| Field Notes | Temporary note input in the current Activity | In-memory only; cleared when the process is recreated |
| Command / Terminal / Archive / Signal / Evidence / Arsenal | Informational module surfaces and explicit disconnected/disabled states | No host command bridge, arbitrary terminal, file picker importer, radio/network service, package installer or update service is connected |
| Settings | Displays the future capability-control boundary | Native trusted host is not connected; no privileged setting changes are performed |

The Android manifest requests no network, location, microphone or device-admin permission. The app's current host contract is an allowlist; it does not grant capabilities merely because a module appears in the UI.

## PWA-only local functions

The PWA source contains searchable app-library navigation, local theme selection, reduced motion/high contrast/one-hand/power-saver preferences, timed focus, notification history, long-press app actions, a command palette, settings export/import and a local-only operation queue. Those preferences are stored in browser local storage. The queue is explicitly not transmitted when connectivity returns.

The 9 passing Node tests listed above validate the JavaScript host bridge's protocol and fail-closed behavior. They do not establish that every PWA gesture, layout or storage behavior has been exercised in Chrome on a physical handset.

## Linux mobile OS status

The separate `mobile-dak/os/` track is not yet a bootable mobile OS. The implemented C11 AnthemBus core is a host-tested protocol/transport library, and the service manifest is a Reaper policy contract. There is no production bus daemon, PID 1, arm64 phone kernel/device tree, device-specific hardware bridge, compositor, package runtime, verified boot image, A/B updater or physical installation.

The current DAK bare-metal Stage 1 kernel is not an arm64 Linux phone kernel. No phone target or recovery procedure has been selected.

## Physical test procedure

After a successful Android debug APK build, connect one unlocked/authorized physical phone with USB debugging enabled and run:

```sh
sh mobile-dak/android/device-smoke.sh path/to/app-debug.apk
```

For multiple connected phones, pass the serial:

```sh
sh mobile-dak/android/device-smoke.sh path/to/app-debug.apk DEVICE_SERIAL
```

The script refuses Android emulators, checks API level and supported ABI, records model/codename/build details and APK SHA-256, installs the debug APK, checks package registration and ActivityManager launch status, confirms the process remains alive, and captures the home screen. It does not uninstall an existing package, grant runtime permissions, alter firmware or flash partitions.

After the smoke script, manually verify these visible flows and record the exact device model and results:

1. Open **K3 WORKBENCH**, evaluate the default canonical input and record the exact integer/depth or error.
2. Open **REAPER EVALUATOR**; the default `(6 * 7) - 1` should return `41`. Also check malformed input, division by zero and overflow are rejected without publishing a false result.
3. Open **VENTU PREVIEW**, generate the offline preview and record whether the waveform, frame count, peak and RMS appear. Confirm the UI labels it offline; do not treat it as live audio.
4. Rotate the device, background/resume the Activity and repeat the first screen check. Record any crash, layout clipping or stale state.
5. Compare displayed layout and processor summaries with the device's actual settings/system information; unavailable values must remain unavailable, not become zero.

The generated evidence directory contains `device-info.txt`, install/launch output, screenshot and a summary. Review it before sharing because screenshots can contain personal information.

## Final classification

- **Verified on CI runners:** PWA bridge contract tests; shared native Continuum state and VentuSample offline-preview tests; Linux AnthemBus C11 protocol build/test.
- **Implemented in source but not yet phone-verified:** Android Compose shell, Android device-context collector, K3/Reaper/Ventu workbench UI and native JNI path.
- **Pending CI rerun:** Reaper service-manifest policy; Android Gradle unit tests and APK assembly after the SDK action fix.
- **Not verified / not present:** physical smartphone installation and interaction, radio/network/file services, privileged host integration, Linux arm64 boot and firmware installation.

Do not publish this report as a physical-device certification. Update it only after a named physical device, APK hash, test date, screenshots and logs have been reviewed.
