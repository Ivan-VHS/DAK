# DAK Native Hardware Services v1 — historical contract

**Status:** superseded by [DAK host hardware management v2](DAK_HOST_HARDWARE_V2.md).

This v1 document described an earlier host-desktop milestone. Its product-wide inventory-only and package-management exclusions are no longer the current contract. The present Windows capabilities, operator permissions, transaction journal, recovery semantics and remaining limitations are documented in v2.

| Service | Native provider | Implemented behavior | Boundary |
|---|---|---|---|
| Compute telemetry | DXGI + PDH + optional NVIDIA NVML on Windows | DXGI per-process local/shared video-memory usage and OS budget; PDH GPU/NPU engine utilization; optional system-wide NVIDIA GPU utilization, VRAM, temperature, power and graphics clock | NVML is loaded only from Windows System32 or NVIDIA NVSMI installation paths; GeForce/RTX sensor exposure depends on driver support. NPU counters remain unknown when not published; unavailable is never treated as 0% |
| Driver/device control | SetupAPI + Configuration Manager + Newdev | Present device inventory for audio, Bluetooth, imaging and recognized controller classes; enable/disable selected devices; stage a local INF, match its compatible driver entry and install it for the selected device; roll back to Windows' previous driver backup | Requires an elevated token and explicit confirmation. Windows applies its package-signature policy; DAK does not force a downgrade, disable signing enforcement, or remove packages on demand. Keyboard, display, storage, system and network classes are excluded |
| Gamepads | XInput + DirectInput 8 | Up to four XInput slots plus DirectInput game controllers with a two-second hotplug refresh; live buttons, axes and triggers | Vibration is supported for XInput only. DirectInput devices are read-only in v1 |
| Audio route | RIFF/WAVE parser + MMDevice + WASAPI | Enumerates active render endpoints; parses bounded PCM/IEEE-float WAV files (8/16/24/32-bit PCM or 32-bit float, 1–8 channels, 8–192 kHz, <=10 seconds) and routes to a selected endpoint; includes a 440 Hz route test | Applies only to DAK-owned streams. Does not change the Windows default device or reroute unrelated applications |
| AI inference | ONNX Runtime C++ | Local ONNX model inspection (input/output names, element types and static/dynamic shapes), bounded typed input tensors, tensor outputs and CPU inference; the panel can inspect a signature and generate editable zero-valued sample tensors | Optional dependency; build with `DAK_ENABLE_ONNXRUNTIME=ON` and provide the ONNX Runtime SDK/library |
| GPU inference | ONNX Runtime DirectML EP | Optional DirectML session provider on Windows | Requires a DML-enabled ONNX Runtime package and `DAK_ENABLE_ONNXRUNTIME_DML=ON`; DirectML supports only the operators/opsets exposed by that provider build |
| GPU/NPU plugin inference | ONNX Runtime plugin EP libraries | User-selected provider DLL/shared library, registered per inference session; `PREFER_GPU`, `PREFER_NPU`, or `MAX_EFFICIENCY` policy | Requires ONNX Runtime 1.22+ and `DAK_ENABLE_ORT_PLUGIN_EP=ON`. Provider packages are vendor/runtime-specific and are not downloaded automatically. ONNX Runtime can fall back to CPU for unsupported graph nodes |

## Runtime configuration

The base desktop does not require ONNX Runtime. To enable local inference, configure the native desktop with an ONNX Runtime C/C++ distribution:

```sh
cmake -S desktop-native -B build/native-desktop \
  -DONNXRUNTIME_ROOT=/path/to/onnxruntime \
  -DDAK_ENABLE_ONNXRUNTIME=ON
```

For a DirectML-enabled Windows ONNX Runtime distribution:

```powershell
cmake -S desktop-native -B build/native-desktop `
  -DONNXRUNTIME_ROOT=C:/sdk/onnxruntime-directml `
  -DDAK_ENABLE_ONNXRUNTIME=ON `
  -DDAK_ENABLE_ONNXRUNTIME_DML=ON
```

For dynamically registered ONNX Runtime plugin EP packages (ORT 1.24+), enable `DAK_ENABLE_ORT_PLUGIN_EP=ON`. The panel then permits a user to select the vendor execution-provider library; loading it is native code loading, so DAK asks for explicit confirmation and expects a trusted vendor-signed package. Selecting `plugin-npu` prefers an available NPU but may fall back to CPU according to ONNX Runtime's execution-provider policy.

If ONNX Runtime is not linked, the inference panel remains available and reports the missing runtime rather than simulating inference.

## Safety invariants

1. Enumeration and telemetry are read-only.
2. Device-state changes validate the device instance ID against a fresh SetupAPI enumeration, restrict the device class, require an elevated process token and require operator confirmation.
3. Driver installation accepts only a local regular non-symlink INF file (1–16 MiB), stages it through SetupCopyOEMInf, then asks Windows to install only the selected device's compatible driver via DiInstallDevice. The operation never sets a force-install flag; Windows remains responsible for signature validation and trust prompts.
4. Driver rollback is only offered for the selected safe-class device and delegates to Windows' one-level backup mechanism; the OS reports if a reboot is required. DAK does not delete Driver Store packages directly.
5. Gamepad rumble is opt-in and limited to a short pulse; DirectInput device polling does not issue output reports.
6. Audio endpoint selection is DAK-local; stream creation is session-scoped and does not change the system default endpoint.
7. PCM blocks are bounded to ten seconds, eight channels and 8–192 kHz; non-finite samples are rejected.
8. ONNX models are bounded to 512 MiB; input tensors are bounded to one million elements, dimensions must be static positive integers, tensor types must match model signatures, and integer conversions reject truncation/overflow.
9. Vendor EP libraries are executable native modules. They are user-selected, explicitly confirmed and never fetched or executed by shell command.
10. Missing GPU/NPU performance counters are shown as unknown, not as zero.

## Verification

- `native-hardware-adapters`: portable contract and unsupported-platform behavior.
- `native-desktop-catalog`: hardware applications are registered in the native catalogue.
- `native-desktop-smoke`: desktop shell starts without opening a browser or WebView.
- Windows CI builds the SetupAPI, DXGI/PDH, XInput/DirectInput and WASAPI implementations against the Windows SDK.

## DABI64 and kernel-owned desktop boundary

The DABI64 desktop frame codec, bounded IPC queue and capability-broker core are separate C modules. This implementation extends the Reaper System Runtime operation catalogue with GPU telemetry, gamepad, driver, audio and AI request IDs and distinct capability bits. The native desktop currently calls the host hardware adapters directly; the DABI64 registry is the shared future request vocabulary, not an active kernel transport. The current kernel still does not provide a ring-3 process address-space boundary, user-mode syscall dispatch, kernel-attested peer identity, kernel-held capability handles or a kernel-owned display/input service. This work therefore does not claim a kernel-owned desktop.

The next kernel gates are:

1. user-mode process loader, address spaces, ring-3 entry/return and validated user-memory copying;
2. authenticated task/process generation and capability handles sourced by the kernel, not request payloads;
3. kernel-owned DABI64 desktop endpoint, per-process queues, quotas, cancellation and exit cleanup;
4. display/input/compositor ownership and transactional surface lifecycle;
5. hardware-specific display, audio, input and GPU driver contracts plus QEMU/hardware evidence.
6. bind the registered hardware operations to a kernel-owned DABI64 dispatch table and verify that capability grants originate from kernel process state, not from the desktop process.

Until those gates pass, the Qt desktop remains a host application, and its hardware actions remain host-OS operations.
## Inference runtime requirements

The native inference adapter uses ONNX Runtime C++ and supports CPU inference whenever the SDK is linked. It inspects ONNX input/output signatures before execution, exposes dynamic dimensions, and allows the panel to create editable sample inputs. DirectML is an optional Windows provider; ONNX Runtime documents it as sustained engineering and recommends WinML for new Windows applications. Microsoft currently marks the newer Windows ML Runtime API experimental and not production-supported, so DAK retains the ONNX Runtime C++ execution path rather than depending on that experimental API. Plugin execution providers require ONNX Runtime 1.24 or newer and a separately installed, trusted vendor provider library. NPU availability is therefore device/provider-dependent and is never inferred from the presence of an NPU device alone.

CMake accepts an ONNX Runtime SDK/package through `ONNXRUNTIME_ROOT`, copies the runtime library through `ONNXRUNTIME_DLL`, and can copy provider DLL dependencies from `ONNXRUNTIME_PROVIDER_DIR`. The runtime is disabled by default for minimal builds; CI's Windows matrix enables CPU + DirectML + plugin-EP compilation using Microsoft's DirectML NuGet package.
## Capability mapping

The native shell's Windows operator-confirmation dialogs are separate from the authorization contract. The future DABI64 transport must authenticate the peer, resolve its capability handles in the desktop broker, then translate the granted operation rights into Reaper System Runtime capability bits. Read-only discovery never implies device mutation.

| Operation | Desktop broker grant | Reaper System Runtime capability |
|---|---|---|
| GPU/NPU telemetry | `DUCKOS_DESKTOP_CAP_GPU_TELEMETRY_READ` | `REAPER_SYSTEM_CAP_DESKTOP_GPU` |
| Driver/device inventory | `DUCKOS_DESKTOP_CAP_DRIVER_INSPECT` | `REAPER_SYSTEM_CAP_DESKTOP_DRIVER_INSPECT` |
| Driver/device enable or disable | `DUCKOS_DESKTOP_CAP_DRIVER_CONTROL` | `REAPER_SYSTEM_CAP_DESKTOP_DRIVER_ADMIN` |
| Gamepad enumeration | `DUCKOS_DESKTOP_CAP_INPUT_READ` | `REAPER_SYSTEM_CAP_DESKTOP_INPUT` |
| Controller vibration | `DUCKOS_DESKTOP_CAP_GAMEPAD_RUMBLE` | `REAPER_SYSTEM_CAP_DESKTOP_GAMEPAD_RUMBLE` |
| Audio endpoints and DAK-owned PCM routing | `DUCKOS_DESKTOP_CAP_AUDIO_ROUTE` | `REAPER_SYSTEM_CAP_DESKTOP_AUDIO_OUTPUT` |
| Local AI model inspection and inference | `DUCKOS_DESKTOP_CAP_AI_INFERENCE` | `REAPER_SYSTEM_CAP_DESKTOP_AI_INFERENCE` |

Broker grants are scoped to process ID, process generation, session, expiry, and optional resource generation. A broker grant is not supplied by an untrusted DABI64 payload; peer identity and grant resolution must come from the kernel-owned IPC endpoint.