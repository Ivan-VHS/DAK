# ONE — Offline Post-Production, Mix & Master

ONE is VentuSample's offline WAV post-production and stereo mastering workspace. The large dial is a macro controller: its value scales a profile's tone, transient, dynamics, saturation, stereo and mastering behaviour. The chosen profile sets the musical intent; the dial sets how far to apply it.

## Signal path

1. Validate sample rate, channel layout, frame count and finite PCM samples.
2. Shape tone with profile-specific low, presence and high-frequency curves.
3. Shape transients while preserving the sustained body.
4. Apply stereo-linked RMS compression so left and right receive the same gain envelope.
5. Blend compensated soft saturation.
6. Control stereo width while keeping low-frequency side energy tighter.
7. Measure integrated loudness using VentuSample's existing BS.1770 implementation; apply a bounded gain correction when the clip is long enough for a valid integrated reading.
8. Run the existing mastering engine: DC removal, high-pass filtering and oversampled true-peak limiting.
9. Re-measure loudness, peak and stereo correlation.

The processing path is deterministic and transactional. ONE works on a private copy and swaps processed samples into the destination only after the mastering stage succeeds. Amount 0 is a transparent analysis/bypass. Failed validation or processing leaves the source unchanged.

## Profiles

- **Mix Glue** — gentle tonal balance and linked bus compression.
- **Drum Punch** — firmer transient emphasis and a quicker dynamic envelope.
- **Bass Control** — restrained low end, tighter low-frequency stereo and stronger control.
- **Vocal Presence** — low-frequency cleanup and a forward presence contour.
- **Sample Polish** — balanced tone, transient detail and restrained harmonic density.
- **Master Finish** — conservative full-chain finishing.

Profiles are starting points, not genre presets or a substitute for listening.

## Stem mixer

The dialog accepts up to 64 local mono/stereo WAV stems at a common sample rate. Each stem has independent gain (-60 to +12 dB), pan (-1 to +1), start offset, mute and solo. Mono panning is constant-power; stereo tracks use balance panning. Stems are summed to a stereo float bus, then processed through the same ONE chain.

The original stems remain in memory untouched. The mix and rendered master are separate buffers. Export creates a new WAV file only after a successful render. The A/B view is a waveform/measurement comparison, not an audio audition player.

## Reporting and limits

The report exposes input/output integrated LUFS when the analyzer has enough programme duration, sample peak, true peak, compressor and limiter gain reduction, loudness gain and stereo correlation. Short clips remain processable even when integrated LUFS is unavailable; no synthetic LUFS value is presented.

This first integration is offline WAV processing. It does not claim live playback, real-time insertion, VST/AU hosting, external hardware routing, loudness certification or automatic artistic judgement. Always audition the export in a listening environment and check it against the delivery specification.
