# RCC headphones integration — conversation record

**Date:** 2026-12-26  
**Repository:** Ivan-VHS/DAK  
**Branch:** feat/rcc-runtime-headphones

This file preserves the technical request and the implementation decisions from the ChatGPT development thread. It is a project record, not a transcript of private reasoning.

## User request 1

> создать в ДАК функцию заполнять автоматически (уже после запуска ОС) функцию, если например она подробно не описана а кнопка уже нажата, например докодить "на ходу" расширенную настройку наушников и подробно изложить этот принцип при архитектуре, ридми и в документах. И это реализовать на всех уровнях и для всех слоёв: система, ядро, драйверы, программы, игры

## User request 2

> подключение RCC к реальным репозиториям Duck и реализация первого полного сценария: нажатие кнопки → автоматическое достраивание расширенных настроек и дописывание нужного количества кода → проверка → подключение без перезагрузки. и загрузить всё это и тред в ДАК

## Design decision

A common Runtime Capability Completion (RCC) lifecycle is used across the system: capture request → inspect installed capability → plan missing behavior → generate source/configuration → stage build → verify artifact and ABI → recheck authority → activate → resume original action → persist result.

The activation mechanism is layer-specific. Mora/app/game/SDK extensions can be attached to a running user-space process if low-risk, permission-free and ABI-compatible. Kernel and driver changes must never use the Mora plugin path; they require their own signed/versioned package, owner admission, recovery path and reboot when needed.

## First vertical slice

The existing Mora audio panel was a disabled demonstration. It is replaced with a real RCC button. The user action produces a reviewed C11 shared module containing six headphone preference controls, invokes the configured compiler as a child process (no shell), validates the module ABI and descriptors, then adds the settings to the running window. Preferences are saved in the user profile.

The six controls are equalizer preset, spatial audio preference, ANC preference, microphone sidetone preference, safe-volume ceiling and sample-rate preference.

**Important hardware boundary:** this slice connects settings to Mora without restarting the process. It does not yet connect an audio server or device driver that can apply those settings to physical hardware. Every control displays its required provider capability. No physical ANC/EQ/spatial/sidetone effect is claimed.

## Files added or integrated

- include/dak/runtime_capability.h — extension ABI and RCC policy API.
- native/runtime_capability/src/runtime_capability.c — C11 source generator, metadata validator and hot-activation gate.
- native/runtime_capability/tests/test_runtime_capability.c — unit tests.
- mora/native/rcc_headphones.{h,cpp} — compiler staging, module loading, ABI admission and dynamic controls.
- mora/native/main.cpp — existing audio panel now calls the RCC host.
- Root CMakeLists.txt — library, tests, native host wiring and Reaper policy installation.
- kernel/runtime_capability.rpr and kernel/duck_core.rpr — Reaper-owned policy surface.
- docs/RUNTIME_CAPABILITY_COMPLETION_V1.md — canonical RCC architecture and maturity ledger.
- docs/runtime/DUCK_RUNTIME_CAPABILITY_COMPLETION_V1.md — focused headphone-slice implementation addendum.
- native/runtime_capability/README.md — component guide.
- docs/threads/2026-12-26-rcc-headphones.md — this record.

## Verification state

The C11 tests cover generation, bounded output, activation policy and malformed extension metadata. The Qt host integration and physical audio provider still require a Qt-enabled host build/runtime test and a real device provider. Those evidence gates are not represented as passed merely because source files were committed.
