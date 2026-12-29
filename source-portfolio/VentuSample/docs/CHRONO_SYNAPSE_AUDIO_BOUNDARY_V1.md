# CHRONO-SYNAPSE audio boundary v1

**Contract:** vhs.chrono-synapse.audio.v1  
**Owner:** VentuSample audio transport and DSP  
**Status:** integration boundary; no live pulse engine is claimed.

## Responsibility

VentuSample may sonify the bounded resonance graph produced by CHRONO-SYNAPSE. It receives a prepared, bounded control representation; it does not collect keyboard, pointer, touch, accelerometer or gyroscope data. Sensor collection and user consent belong to DAK. Session and output admission belong to Reaper. Fixed-point feature derivation belongs to Pytyliki.

## Audio-thread rules

- Graph construction, validation, synthesis-plan creation, buffer allocation, logging, file I/O and graph reclamation execute on control/worker threads.
- A future audio callback may consume only a prepared immutable graph, preallocated sample buffers, reviewed DSP kernels, target-verified lock-free atomics and bounded fixed-capacity queues.
- No user metadata parsing, network, storage, sensor calls, memory allocation/free, mutexes, blocking waits, syscalls or logging are allowed in the callback.
- The existing SPSC queue is a transport primitive only. It does not establish a complete audio engine, device backend or hard real-time guarantee.
- Callback admission fails closed when the required atomics are not lock-free or when queue capacity/ownership constraints are violated.

## Signal policy

CHRONO-SYNAPSE audio output is an optional derived sonification, not an alarm, diagnosis or assessment of a user's mental state. It must be separately enabled and have a bounded gain/output profile. The graph's numeric state must not be treated as a direct audio amplitude or as an audio-device command.

The current VentuSample product remains an offline sample workstation. Deterministic offline sonification may be integrated as a later worker feature; live acoustic pulse output requires a separate host, callback and device acceptance gate.

## Haptics

Haptic output is not owned by VentuSample. DAK owns platform haptic APIs and per-session user controls. A future haptic adapter must have intensity/duration bounds, foreground lifecycle, accessibility/reduced-motion handling and a user-visible off switch.

## Current integration state

| Capability | Status |
|---|---|
| Fixed-capacity SPSC queue and callback telemetry | Existing primitive |
| CHRONO-SYNAPSE input/graph transforms | External contract; no sensor access here |
| Offline sonification worker | Not implemented for CHRONO-SYNAPSE |
| Live audio callback/host | Not implemented |
| Haptic output | DAK-owned; not implemented |
| Network/audio upload | Forbidden by this contract |
