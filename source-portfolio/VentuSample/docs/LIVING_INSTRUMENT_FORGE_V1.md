# Living Instrument Forge v1

VentuSample's Living Instrument Forge is an offline, deterministic synthesis subsystem in the C++20 core. It replaces the fixed partial stack for pitched notes while retaining the former oscillator as a failure fallback.

## Sound models

- Plucked string: Karplus–Strong feedback delay with damping, body resonance and pick brightness.
- Bowed string: sustained harmonic excitation, bow texture, vibrato and slow pitch drift.
- Reed: formant-shaped harmonics and nonlinear response.
- Breath: softer upper partials, breath noise and a slower attack.
- Brass: strong upper harmonics, formant emphasis and nonlinear saturation.
- Modal metal: inharmonic modal resonators for bell-like and struck keyboard timbres.

A patch is generated from a model and a deterministic seed. Notes share the patch-level character but carry independent event seeds, velocity, pan and note duration. Vibrato, breath, bow noise and small pitch motion create time-varying articulation rather than a static one-shot tone.

## API and limits

forgeLivingInstrument(model, seed) creates a repeatable patch.

renderLivingInstrument(patch, notes, sampleRate, channels, frames, output) renders a complete offline phrase into float PCM. It validates controls and notes before allocation, bounds sample rate, frame count, note count and cumulative voice work, catches allocation failure, and replaces output only after a successful render.

The main generator creates one patch per variation in the Instrument seed domain and routes melodic note events through the forge. The MIDI schedule, drum and bass patterns, source chops, mastering and WAV/pack layout remain separate.

## Scope

The engine is local and does not require cloud processing or a paid runtime. It is an offline synthesis engine: it does not claim VST/AU export, DAW plugin hosting, live device playback or realtime callback support.
