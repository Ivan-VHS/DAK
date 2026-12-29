# ADR-0001: Offline core and Qt presentation separation

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** VentuSample engine, DSP and desktop application

## Context

The product is an offline sample-generation workstation. Qt presentation, parameter dialogs, DSP state and file output must not become one inseparable dependency graph.

## Decision

- The C++20 generation and orchestration core does not depend on Qt Widgets.
- Reusable C11 DSP kernels expose bounded, explicit buffer contracts.
- Offline pipeline orchestration owns transform ordering and buffer lifetimes.
- WAV/manifest/Reaper adapters sit at the I/O boundary.
- The Qt desktop is a client of the core and must not own DSP semantics or hidden hardware/network effects.

## Consequences

The portable core and its tests can build without Qt. Any new Qt type in the core public surface is an architectural regression unless separately approved.

## Verification

Build with `VENTU_BUILD_DESKTOP=OFF`, run CTest and separately run the Qt-enabled desktop tests on a Qt-equipped host.
