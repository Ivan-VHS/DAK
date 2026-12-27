# Impact Signal Bus v1

**Owner:** VentuSample audio/DSP domain  
**Scope:** deterministic, offline combat-impact asset synthesis  
**Runtime boundary:** Potreby emits logical hit-feedback metadata; VentuSample owns PCM synthesis and mastering.

## Signal path

`MaxPuritySignalBus` renders bounded stereo float PCM for `Light`, `Heavy`, `Special`, `Guard` and `WallSplat` profiles. The heavy and wall-splat profiles include a dedicated 32 Hz sub component, a short high-passed deterministic transient and a decaying body tone. The guard profile is intentionally lighter and shorter.

The bus is centered and phase-coherent: left and right samples are identical. It uses a fixed seed, double-precision accumulation, DC removal and a single constant gain stage to reserve output headroom. It does not clip, saturate, randomize channel phase, open a device or run inside the simulation callback.

## Bounds and evidence

- Sample rate: 8 kHz–192 kHz.
- Duration: 80–1600 ms.
- Strength: 100–1000 permille.
- Frame allocation is bounded by the existing 9.5-million-frame pack ceiling.
- Invalid parameters and non-finite samples fail closed.
- The output report includes sample peak, a 4× windowed-sinc inter-sample peak estimate, RMS, DC offset and a 32 Hz projection RMS.
- The peak estimate is an engineering guard, not an ITU-R BS.1770 true-peak compliance certificate.

The existing offline `masterAudio` path remains authoritative for optional final mastering. This bus deliberately preserves low-frequency impact mass; the default 25 Hz high-pass policy leaves the 32 Hz component intact, but any downstream high-pass or loudness treatment must be calibrated against the target device and mix.

## Reproducibility

The waveform is a pure function of impact class, sample rate, duration, strength and seed. Identical requests produce bit-identical float buffers on the same supported floating-point execution model. The seed is recorded by the game-audio pack generator; generated output remains a derived asset and must be re-rendered when the algorithm version changes.
