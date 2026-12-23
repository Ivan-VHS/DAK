# Mobile architecture ownership

This former standalone Linux/Wayland mobile architecture is superseded by the unified DAK platform decision.

The canonical mobile platform architecture is [`mobile-os/docs/ARCHITECTURE.md`](../../mobile-os/docs/ARCHITECTURE.md). It selects an ARM64 AOSP-compatible platform with Linux GKI and the target vendor's BSP/Treble HAL as the first hardware strategy. The canonical portable OS core and AnthemBus v1 source now live in [`mobile-os/native/`](../../mobile-os/native/).

The existing `mobile-dak/android/` tree remains the native Android shell/JNI frontend; `mobile-dak/` remains the PWA frontend. Neither is itself a ROM or a privileged OS session.

Do not create a second Linux kernel, service manager, compositor, package system or mobile ABI in this directory. New mobile system contracts belong in `mobile-os/native/`; platform-specific service adapters and device-port work belong in `mobile-os/`.

The previous architecture's implementation inventory and limitations are retained in [the compatibility README](README.md). The system-wide decision is [Unified Desktop and Mobile Platform v1](../../docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md).
