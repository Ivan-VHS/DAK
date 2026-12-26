# DuckOS kernel audio subsystem

DuckOS owns the system audio boundary. This repository provides the initial PCM device ABI in `kernel/include/duckos/audio.h` and a kernel registry in `kernel/src/audio.c`.

The v1 contract supports U8, signed 16/24/32-bit little-endian PCM and F32 little-endian PCM, 1–8 channels and sample rates from 8 kHz through 192 kHz. Drivers provide open/submit/pause/close callbacks. The kernel bounds buffers to 256 KiB per submission and does not interpret hardware-specific DMA structures in the generic audio API.

No concrete HDA, AC'97 or USB Audio driver is included yet. A hardware driver must register itself and own its DMA/ring-buffer implementation, interrupt completion and device-specific recovery. Audio is not part of Reaper, Pytyliki or OPlague. Creative sample playback remains in VentuSample; the DuckOS API is for operating-system devices and applications.


## Advanced headphone settings and runtime completion

The Mora **Advanced headphone settings** action is an example consumer of [Runtime Capability Completion v1](RUNTIME_CAPABILITY_COMPLETION_V1.md). It must bind the request to one audio endpoint ID and generation, then expose only controls reported by that endpoint's driver/service descriptor. A missing user-space settings panel may be completed through a verified user-space adapter; unsupported physical controls remain unavailable.

The current PCM registry is not a full headphone control API. No concrete HDA, AC'97 or USB Audio driver is included in this repository's documented audio baseline, and the PCM callbacks do not report equalizer, spatial-audio, sidetone, microphone-monitoring or noise-cancellation controls. RCC does not invent those features or create a hardware driver. Device discovery, per-device control reporting, the audio service and real driver support are prerequisites.

The current RCC change adds only a Reaper policy contract, schema, reference tests and architecture documentation. It does not add a live generator, module loader or working hardware controls.

## RCC headphone request status

Mora routes Advanced Headphone Settings through the native RCC task manager. The current host audio inventory advertises endpoint inspection and PCM output only; it does not report `audio.endpoint.configure` or an equalizer, spatial-audio, sidetone, microphone-monitoring or noise-cancellation API. RCC records and blocks that request rather than fabricating controls. A future adapter needs a real driver capability descriptor, live broker grant and trusted module receipt before a settings module may be generated and activated. See [Runtime Capability Completion v1](RUNTIME_CAPABILITY_COMPLETION_V1.md).
