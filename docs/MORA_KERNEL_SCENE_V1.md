# MORA Kernel Scene v1

**Owner:** Ivan-VHS / DAK  
**Implementation:** freestanding C11 renderer + DAK software framebuffer compositor  
**Target:** x86-64 Stage 1 boot presentation  
**Maturity:** first native kernel-rendered shell scene; not an interactive desktop session

## Purpose

This milestone moves the MORA desktop composition from the host/browser presentation layer into DAK-owned freestanding kernel code. The renderer is compiled into the Limine boot image and paints an ARGB8888 scene into the kernel-owned framebuffer surface. The existing DAK compositor remains the only writer to the validated firmware scanout mapping.

The first scene provides the shell's spatial structure:

- persistent top system bar and MORA identity;
- left navigation rail;
- central workspace with workspace and kernel-state cards;
- right Orbit context panel on wide displays;
- bottom dock.

The visual language uses linen, paper, espresso, cocoa, sand, champagne and restrained clay/burgundy accents. Layout is reduced at compact resolutions rather than stretching the Orbit panel over the workspace.

## Kernel constraints

- Freestanding C11; no Qt, browser engine, WebView, dynamic allocation, host APIs or runtime font fetch.
- Bounded ARGB8888 caller-owned buffer, maximum 1280×720, stride bounded to 2048 pixels, explicit capacity validation, and centered presentation on larger scanout modes.
- No writes to row padding; invalid requests fail before the first destination write.
- Integer-only drawing primitives and a built-in 5×7 glyph set.
- The kernel scene uses status copy that matches the current maturity boundary. It reports input and user-session services as pending and does not fabricate hardware telemetry.
- Unsupported framebuffer formats continue to use the boot text console's serial fallback.

## What this milestone does not implement

This is a native kernel-rendered presentation, not yet the complete MORA shell runtime. The kernel still halts after Stage 1. There is no user process session, input delivery, pointer, keyboard focus, independent application surfaces, window manager, damage tracking, frame scheduler, hotplug, GPU acceleration, app launch or persistent user workspace.

The next dependency chain is: physical page-backed surface ownership → user address spaces and process generations → DABI64 surface/window capabilities → interrupt/timer-driven input service → window manager and session supervisor → user-mode MORA shell and trusted app launcher.

## Verification

The dak-mora-kernel-shell target builds the renderer as a host-testable C11 library. The dak-mora-kernel-shell-contracts CTest checks full and compact layouts, palette output, stride-padding preservation, bounded input validation and failure atomicity. The same source is compiled with freestanding flags into the BIOS/UEFI Stage 1 kernel image.
