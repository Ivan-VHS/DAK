# Ported signal-analysis contracts v1

**Owner:** VentuSample  
**Source lineage:** `Ivan-VHS/Pytyliki` C11 audio-analysis module  
**Migration mode:** source-preserving semantic port with API namespace adaptation

## Scope

This port moves the bounded, offline C11 signal-analysis and numeric genre-profile comparison modules into the only portfolio repository that owns audio/DSP work.

- `signal_analysis_v1`: allocation-free mono/stereo float-buffer analysis, peak/RMS/crest, DC offset, mid/side energy, stereo correlation, descriptive low/mid/high band RMS and bounded loudness reporting.
- `genre_profile_v1`: explicit numeric-profile comparison over measured signal properties. The score is a profile-fit metric, not genre recognition, cultural provenance or source identification.
- The caller owns the PCM memory. The API reads but never modifies the input buffer.
- Invalid or non-finite input is rejected. Output structures are only replaced on successful completion.

## Adaptation

The public namespace is now `ventusample_audio_*`; the implementation is compiled as a separate C11 static target and tested independently. The C ABI is not coupled to Qt, file I/O, device access, or the real-time callback path.

The port retains the source repository's Apache-2.0 licensing terms and origin attribution. It does not bring Pytyliki processor-inspection ownership or CLI behavior into VentuSample.

## Verification

CMake adds four focused CTest targets for signal analysis, genre-profile validation, read-only buffer behavior, and the standalone example. The exact branch CI remains the authoritative cross-platform build result.

## Deliberate boundaries

- No audio hardware is opened.
- No sample data is written or uploaded.
- No genre is inferred automatically.
- No signal processing or mastering operation is performed by these analysis functions.
