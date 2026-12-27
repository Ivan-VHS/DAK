# Feature matrix

| Feature | Contract | Status / boundary |
|---|---|---|
| Generator | loops, melody, drums, bass, one-shot kits; deterministic profile/seed | Implemented; offline render |
| Profiles | 14 procedural styles incl. Billionaire Golden Era | Implemented |
| Source/chop | bounded PCM16 WAV import, four slices, semitone resampling ±12 | Implemented in generator |
| Variation/timing | fixed/derived seeds, phrase turns every four bars, swing and humanization | Implemented |
| Offline DSP | filters, saturation, linked stereo compression, stochastic effect graphs | Implemented |
| Pack export | PCM16 WAV + manifest v2; v1 compatibility | Implemented |
| Analysis | peak, RMS, crest, integrated LUFS, mastering true-peak/gain-reduction report | Implemented offline |
| DAW project graph | up to 64 tracks, audio clips, takes, transport, buses, sends, automation and insert chains | Native C++20 engine |
| DAW arrangement UI | track/bus list, clip/take hierarchy, active-take selection and WAV import | Qt DAW tab; no waveform editing or project persistence yet |
| DAW playback | Qt Multimedia device selection and block rendering through QAudioSink | Implemented in desktop adapter; mono/stereo Float32 or Int16 at session rate; not hard-real-time certified |
| DAW recording | QAudioSource input to an armed audio track; preallocated stereo capture finalized as a take | Implemented in desktop adapter; bounded to 20 million frames per capture |
| DAW mixer | track gain/pan/mute/solo, record arm, bus output routing, master gain, peak/RMS meter | Basic UI implemented; engine API also supports pre/post sends and gain/pan automation |
| VST3 effect hosting | official Steinberg SDK scan/load, mono/stereo Float32 audio processing and normalized parameter updates | Optional build; one main audio bus; no instruments, embedded editor, persistent state, sidechain or automatic PDC |
| Mastering / print | shared offline mix graph, linked true-peak mastering and PCM16 WAV bounce | Implemented; DAW print currently uses a fixed starting preset |
| MIDI | deterministic generator-side MIDI sidecar export | Implemented for generator; DAW MIDI playback/instrument hosting/piano roll not implemented |
| Project persistence | portable session file, asset relinking, autosave and recovery | Planned |
| QMR-20 | 20 quality × cohesion × rhythm controls and regression gates | Implemented |

Integrated LUFS is reported for outputs at least 400 ms long. The opt-in offline mastering pass does not apply a programme-loudness target or claim EBU R128 programme compliance. See [Offline mastering](MASTERING.md).

The CRATE workflow remains the deterministic sample-generation room inside Ventu. The DAW tab adds multitrack arrangement, device playback/recording, mixing and master print.

## Stochastic Router

- 8 weighted DSP effects, each independently selectable in the pool.
- Serial, parallel and hybrid graphs; file, bar and generator-onset triggers.
- Deterministic routing by seed and variation; manifest v2 route summaries.
- Wet ≤65%, feedback ≤72%, 5–20 ms fades, bounded RMS compensation and −0.3 dBFS sample-peak protection.
- Integrated into offline WAV export and exposed as the 19th built-in plugin.

## Automatic Sound Completion

- Deterministic signal-gap analysis with tonal balance, low-end stereo, crest, DC, clipping and true-peak evidence.
- Curated auto-selection from existing Quantum Audio modules; separate mastering finalizer.
- Source-bound plans, proposal revalidation and all-or-nothing offline application.
- Qt WAV workflow for profile selection, chain preview and separate-file export.
- No arbitrary extension loading or objective “perfect-sound” claim.

## Quantum Audio Engine

- 133 named audio DSP modules across five scientific/conceptual families.
- 21 reusable C++ DSP kernels with individual module IDs and parameter defaults.
- Ordered offline WAV processing chain with per-module Amount, Tone, Rate and Wet/Dry controls.
- Local chain and module-control persistence, signal scope and PCM16 WAV export.
- Independent native test target exercises every catalogue entry and invalid-input guards.
