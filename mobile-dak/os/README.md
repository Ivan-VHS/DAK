# DAK ANTHEM — Linux mobile OS track

This directory is the separately gated Linux-based mobile operating-system track for DAK ANTHEM. It is **not** the existing PWA preview, the Android companion app in `mobile-dak/android/`, or the DAK x86_64 Stage-1 kernel. Those products remain intact and retain their own release claims.

The intended system is an arm64 Linux user-space and device integration stack without Android Runtime or AOSP Java frameworks. Its six layers, service responsibilities, `.anthem` package model, A/B update model and thirteen user-facing capabilities are captured in [ARCHITECTURE.md](ARCHITECTURE.md).

## Implemented in this slice

- C11 AnthemBus v1 frame encoding/decoding with an explicit 40-byte network-order header.
- Bounded 16 KiB opaque payloads; strict ABI, frame type, request ID, session epoch, capability ID, reserved-field and exact-length validation.
- Exact UID/capability/session/expiry grant checks; no wildcard grants.
- Linux `SO_PEERCRED` peer identity retrieval and one-frame-per-packet `AF_UNIX`/`SOCK_SEQPACKET` send/receive helpers.
- Host regression tests, including malformed packets, authorization boundaries, socket transport and peer credentials.
- A versioned JSON service-manifest schema and Reaper policy for bounded descriptors, dependency validation/topological startup planning, readiness, start, restart and shutdown decisions. This is policy-only and does not spawn processes.

## Not implemented yet

There is no `anthem-bus` server/daemon, PID 1 service manager (`anthem-init`), Linux kernel tree/configuration, arm64 boot image, device tree, hardware bridge, native compositor, production `anthem-guard`, `anthem-power`, `anthem-context`, `anthem-update` daemons, `.anthem` installer, signed system image or physical-phone installer. The service manifest is only a Reaper planning/validation contract. The C library is a tested protocol/transport primitive; it does not create a production IPC service by itself.

## Build and test the current host-testable core

Requirements: Linux, CMake 3.22+ and a C11 compiler (GCC or Clang).

```sh
cmake -S mobile-dak/os -B build/anthem-os \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDAK_ANTHEM_OS_BUILD_TESTS=ON
cmake --build build/anthem-os --parallel
ctest --test-dir build/anthem-os --output-on-failure
```

The same suite is sanitizer-tested in CI. The mobile workflow also checks the service-manifest Reaper source and runs its policy tests with both the tree-walk and VM engines. These checks validate host-side contracts only; they are not a daemon integration or QEMU arm64 boot test.

## Device and installation gate

A physical installation target has not been selected. Before creating a kernel configuration, DTB/DTBO, vendor bridge, partition map or flash tool, the project needs an exact phone model/codename, SoC and board revision, bootloader protocol and unlock state, available kernel/vendor sources and licences, and a recoverable device-specific partition/recovery procedure.

The example scripts and commands in the incoming architecture note (`build-kernel.sh`, `build-userspace.sh`, `pack-images.sh`, `run-qemu.sh`, `dak-flash`, generic `fastboot` partition names and `dd`) are **not** current repository tools. The five named scripts were checked against the repository tree and are absent. Do not run generic block-device writes or flash commands against a phone or removable disk. Image production and installation remain blocked until the target and its complete recovery path are qualified.

## Build boundary

The existing DAK ANTHEM Android app remains a companion shell. Its JNI C11 GlobalState library is process-local and does not provide kernel-backed cross-process IPC. The Linux OS track must not reuse Android APIs as proof of Linux service, driver, compositor or boot support. A future service daemon must authenticate peers with `SO_PEERCRED`, apply the grant policy before dispatch, validate the CBOR body against a versioned schema, enforce per-client quotas/timeouts, and fail closed on disconnect, stale epoch or unknown capability.
