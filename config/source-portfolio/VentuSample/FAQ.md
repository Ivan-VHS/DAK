# VentuSample — FAQ

## Is VentuSample a real-time DAW?
The documented production engine is for offline rendering. The repository does not claim a real-time DAW engine, live recording path, VST/AU host, cloud service, or hardware audio driver.

## Do I need Qt 6 to build it?
No. The portable C11/C++20 core can be built with `VENTU_BUILD_DESKTOP=OFF`. Qt 6 Widgets is required for the optional native workstation.

## How do I reproduce a generated sample?
Keep the generation seed, style profile, bounded parameters, and preset/version metadata with the exported files. These are the inputs to a repeatable session.

## Are the included presets audio samples?
No. They are parameter recipes. They do not bundle recordings or third-party samples.

## What WAV files are supported?
The documented input contract is PCM16, mono or stereo, 8–192 kHz, up to 128 MiB and 20 million frames. Keep inputs within these limits.

## Does the timebase mean a full arrangement editor or tempo detector is available?
No. The musical-coordinate module is a reusable timing contract. It does not by itself establish a full arrangement editor, automatic transcription, or tempo detection.

## What does LUFS output mean?
The analyzer reports gated integrated loudness for files at least 400 ms long. It does not impose a mastering target or claim EBU R128 programme compliance.
