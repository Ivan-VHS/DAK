# UTKA Master Suite 5 — native Ventu integration

Ventu now contains a native C++ implementation of the five UTKA processors. They implement Ventu's \`daw::AudioProcessor\` contract and can be inserted on an audio track or on the project master bus in the live DAW processor graph. The implementation does not require the separately distributed Windows VST3 binary or the optional Steinberg VST3 host SDK.

## Effects

- **MixCore** — high-pass, low/mid/high tone shaping, linked stereo compression, gate and high-frequency de-essing.
- **GlueMax** — low/mid/high crossover bands, linked compression per band and parallel blend.
- **ToneFlex** — three-band tone shaping, drive, tape saturation, high-frequency excitation, wet/dry and output gain.
- **SpaceX** — low-frequency mono anchor, stereo width, pre-delay, four cross-coupled room-comb delays and ping-pong echo. Delay buffers are allocated by \`prepare\`, not by the audio callback; the reported tail is calculated from active decay, delay time and feedback, with a 60-second safety bound.
- **MasterPro** — input gain, low/high tone, low-frequency mono control, stereo width and a linked **sample-peak** safety stage.

MasterPro does not claim a standards-grade true-peak ceiling. Its LUFS target control is a genre reference, not an automatic loudness normalizer. Offline render and final delivery still require loudness and true-peak analysis.

## Genre starting points

All 24 genre starting points from the UTKA catalogue are compiled into the native library: 808 Trap, Melodic Trap, Trap Soul, Memphis / Phonk, East Coast / Dipset, Neo-Dipset / Cinematic Rap, Philly Boom Trap, Classic Boom Bap, Jazz Rap / Sample Chop, Lo-Fi / Chillhop, UK Drill, NY Drill, UK Grime, Jersey Club / Club Rap, Pop Rap, Contemporary R&B, Neo-Soul, Tech House, Progressive House, Drum & Bass, Alternative Rock, Modern Metal, Jazz / Acoustic and Cinematic / Orchestral.

The preset values are starting points. They do not analyze the incoming audio or normalize it automatically. User changes are range-checked and parameter updates cross into the render path through atomic values; the processor preallocates its reverb/delay memory before playback.

## In Ventu

Open **DAW / Аранжировка → Открыть Ventu Live DAW · UTKA Master Suite 5…**. Choose the desired genre and target (selected track or master bus), add one of the five effects, then open its parameter editor or apply another genre starting point. The existing optional VST3 insert browser remains a separate path for third-party plug-ins.

## Build and test

The \`ventusample_utka_master_suite\` static library is independent of Qt and links against the existing DAW processor interface. \`ventusample_utka_master_suite_tests\` checks processor catalog/ranges, all five effects in the Ventu render graph, MasterPro's sample-peak safety behavior on a test signal and SpaceX tail reporting.

The DSP code was compiled and exercised locally with a C++20 compiler against the Ventu processor interface. A complete Ventu application build still requires the repository's Qt 6 desktop dependencies; the full Windows/Qt release build and interactive playback should be validated in CI or on the target Windows workstation.
