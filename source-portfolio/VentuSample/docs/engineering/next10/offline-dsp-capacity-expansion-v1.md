# NEXT-10 — Offline DSP capacity expansion

## Forecast horizon

| Stage | Outcome and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Remove fixed frame, duration, channel and sample-rate ceilings from the native offline buffer/generator. | Native boundary test accepts 384 kHz/3 channels and 4,808,000 frames. | Memory pressure; allocation arithmetic must fail cleanly. | High | In progress |
| 2 | Remove the 32 MiB RIFF parser ceiling while retaining the RIFF container's 32-bit size field. | RIFF/chunk extents are checked against the actual 64-bit file length. | Classic RIFF still cannot represent files beyond its 32-bit size field. | High | In progress |
| 3 | Make file positioning 64-bit on Windows and POSIX. | 64-bit seek/tell functions are used and checked. | Platform feature-macro differences; keep the helpers isolated. | Medium | Implemented; CI pending |
| 4 | Validate PCM dimensions and byte-rate/block-align products before allocations. | Overflow and malformed-format fixtures reject without allocating invalid buffers. | Preserve the existing PCM16 format contract. | High | Implemented; CI pending |
| 5 | Preserve write-side RIFF bounds and reject unsupported channel/block-align combinations. | Writer never truncates a 32-bit header value. | RF64 is a separate format extension. | High | Implemented; CI pending |
| 6 | Run the narrow native WAV boundary suite and full CTest suite. | Native WAV boundary target and repository CI results. | Existing unrelated CI failures; isolate the target result. | Medium | Ready |
| 7 | Add large-file fixture coverage above the former 32 MiB threshold. | A sparse or generated file above 32 MiB is parsed without arbitrary rejection. | Peak memory for PCM expansion; use sparse fixtures and bounded CI sizes. | Medium | Predicted |
| 8 | Audit adjacent DSP engines for hidden frame/channel/block limits. | Source scan plus boundary tests for each owning API. | Real-time and offline APIs have different contracts. | Medium | Predicted |
| 9 | Evaluate RF64 and wider sample formats as explicit format work. | Versioned format support and conformance fixtures, if selected. | Do not silently change existing PCM16 RIFF behavior. | Medium | Predicted |
| 10 | Review diff, publish verified capacity matrix and reforecast. | PR review and reproducible CI evidence. | Keep unverified work explicitly open. | High | Predicted |

## Known / Inferred / Unknown

- **Known:** the native audio buffer uses size_t frames and unsigned channels/sample rate; classic RIFF chunk and size fields are 32-bit; WAV PCM16 block-align and channel fields are 16-bit.
- **Known:** this is offline DSP; the change does not add live-device or real-time hosting.
- **Inferred:** the old frame, duration, and 32 MiB limits were implementation ceilings rather than audio-format requirements.
- **Unknown:** practical peak memory for large-file parsing on every supported CI runner; CI will establish the supported envelope.

## Safety and compatibility boundary

The buffer is limited by checked size_t products and successful allocation, not a fixed frame count. Classic RIFF remains bounded by its specified 32-bit size fields; writing fails rather than truncating when that format cannot represent the buffer. PCM16 representation, finite-sample validation, offline processing and explicit error handling remain intact.
