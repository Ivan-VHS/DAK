# DAK / HopeYouRise audio host bridge v1

This C17 library connects the HYR audio renderer to a DAK-owned platform audio callback. It does not enumerate or open physical devices; the DAK platform provider negotiates the endpoint and schedules the callback.

Supported output formats are interleaved float32 and signed 16-bit PCM, mono or stereo. The adapter validates stream generations and callback bounds, tracks open/running/paused/faulted/closed state, writes silence for stale or paused callbacks, and records atomic callback/render/failure statistics. The S16 path uses caller-owned float scratch, so callback processing does not allocate memory.

The public bridge headers can be included from C17 and C++17 when compiled with the same toolchain. The callback performs no filesystem, network, device API, logging, heap allocation or blocking synchronization. A single callback consumer is required. The platform provider must stop and join the callback before releasing the bridge, scratch memory, engine or clip PCM.

Target: dak_hyr_audio_host. Automated tests: dak-hyr-audio-host.
