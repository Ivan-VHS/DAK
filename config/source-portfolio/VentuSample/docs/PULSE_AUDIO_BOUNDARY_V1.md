# Pulse audio boundary v1 — VentuSample

**Contract:** `vhs.pulse-contract.v1`  
**Status:** RT transport primitive and typed xrun telemetry implemented; no real-time audio engine or Pulse executor.

VentuSample remains an offline sample workstation. The normal renderer, DSP chain, plugin metadata and WAV import/export continue to execute outside an audio-device callback. Pulse support does not silently convert the offline renderer into a DAW.

## Implemented native primitives

- `src/realtime_spsc_queue.hpp` provides a fixed-capacity power-of-two SPSC queue for trivially-copyable event packets.
- Queue operations do not allocate, lock, wait, log or perform I/O. The queue is disabled on targets where `std::atomic<uint32_t>::is_always_lock_free` is false.
- `AudioTelemetry` records distinct output-underrun, input-overrun, callback-deadline-miss and host-stream-error counts while retaining the existing boolean compatibility overload.
- CTest covers queue full/empty behavior, wrap-around, order and fail-closed behavior on unsupported atomic targets.

## Runtime ownership rules

The intended future split is:

| Control / worker | Audio RT |
|---|---|
| Parse Pulse source and validate plan | No source parsing or VM execution |
| Allocate and prepare replacement graph | Only switch a prepared graph at a defined boundary |
| Reconfigure host stream and buffer size | Never stop/reopen the stream |
| Log and serialize reports | Publish fixed-size bounded event data only |
| Reclaim retired graph memory | Never allocate or free |

A future callback may use only preallocated buffers, reviewed DSP kernels and bounded queue/atomic operations. It must not perform filesystem/network I/O, dynamic allocation, mutex locking, blocking waits, system calls, logging, JSON parsing or unbounded loops.

The queue is a transport primitive, not an audio scheduler or a complete real-time engine. No callback path currently consumes Pulse plans. Observed timing percentiles are diagnostics, not WCET proof; ordinary desktop OS scheduling does not establish hard real-time guarantees.

## Xrun response boundary

The telemetry taxonomy distinguishes output underrun, input overrun, callback deadline miss and host-stream error. Any future recovery policy—bypass, prepared-graph switch, buffer reconfiguration or stream restart—belongs to the control/host side. The telemetry layer itself does not perform those actions.
