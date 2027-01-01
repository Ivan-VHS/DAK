# Ventu Audio Script v1

**Extension:** `.vas`  
**Language owner:** VentuSample  
**Domain:** deterministic offline audio and DSP chain composition  
**Status:** bounded source compiler targeting the unified Ventu Audio Workstation API.

## Purpose

Ventu Audio Script is a declarative way to assemble one offline chain from the three built-in processor engines. It is not a general-purpose programming language or a live audio callback language.

The compiler resolves module IDs to the shared workstation catalogue and retains the native engine and parameter scale for each step. Unprefixed IDs remain a compatibility shorthand for Quantum Audio. New multi-engine scripts use explicit namespaces:

- `quantum:<id>` — Quantum Audio Engine, 133 modules.
- `suite:<id>` — Ventu Audio Suite, 66 modules.
- `humanizer:<id>` — Live Humanizer, 133 modules.

The complete catalogue contains 332 module identities. The namespaced key prevents collisions and preserves the original engine APIs.

## Mixed-engine example

~~~vas
audio "G-Unit 93 / unified rack" {
    chain {
        plugin "quantum:strange-quark" {
            amount = 0.62;
            tone = 0.78;
            rate = 0.24;
            mix = 0.71;
        }
        plugin "suite:tape-saturator-pro" {
            amount = 0.68;
            wet = 0.55;
            rate = 0.31;
            tone = 0.62;
            width = 0.50;
        }
        plugin "humanizer:microswing" {
            p1 = 15;
            p2 = 20;
            p3 = 10;
            p4 = 5;
            p5 = -0.5;
        }
    }
}
~~~

Controls omitted from a block inherit the exact native defaults of that module. Quantum accepts `amount/tone/rate/mix` in `[0,1]`. Audio Suite accepts `amount/wet/rate/tone/width` in `[0,1]`. Humanizer accepts `p1..p4` in `[0,100]` and adapter-bounded `p5` in `[-1,1]`. The source document for Humanizer supplies the five default values but does not name these controls; P1–P5 remain neutral compatibility labels.

## Grammar v1

~~~ebnf
document       = "audio", string, "{", "chain", "{", plugin+, "}", "}", EOF ;
plugin         = "plugin", string, "{", { assignment }, "}" ;
assignment     = parameter, "=", number, ";" ;
parameter      = "amount" | "tone" | "rate" | "mix"
               | "wet" | "width" | "p1" | "p2" | "p3" | "p4" | "p5" ;
number         = [ "-" ], digit+, [ ".", digit+ ] ;
string         = '"', { valid_utf8_char | escape }, '"' ;
escape         = '\"' | "\\" | "\n" | "\r" | "\t" ;
~~~

Whitespace and `#` line comments are allowed between tokens. Strings cannot contain raw line breaks. The grammar intentionally has no variables, functions, loops, conditionals, imports, arbitrary expressions or external calls.

## Compiler and limits

The public API is declared in `src/audio_script.hpp`:

- `compileAudioScript(source, output, diagnostic)` is a pure source-to-plan operation.
- `executeUnifiedAudioScript(program, audio, options)` runs mixed-engine chains and optional final stages.
- `executeAudioScript(program, audio)` remains the Quantum-only compatibility entry point for existing clients.

Compiler checks include UTF-8 and embedded-NUL validation, syntax, engine/module identity, native parameter names, duplicate assignments, finite values and each module's native parameter bounds.

| Limit | v1 value |
|---|---:|
| Source bytes | 65,536 |
| Tokens | 4,096 |
| Plugin steps | 512 |
| Script name | 96 UTF-8 bytes |
| Parameter values | finite, within the selected module's range |

A failed compile clears the output program and returns a stable `VAS-*` diagnostic with byte offset, line and column. Compilation itself does not process audio or access files, devices, shell, network or hardware.

## Unified render route

The shared render API runs rack modules in order, followed by optional Stochastic Router, Living Audio Enhancer and mastering. The final report includes audio statistics, read-only diagnostics, integrated loudness analysis and stereo-phase analysis. The entire operation renders to a private candidate buffer and commits only when every requested stage succeeds.

The API preserves mono/stereo shape and carries event/MIDI metadata through the audio-buffer adapter. Stereo-only processors use a bounded dual-mono bridge for mono input. WAV export writes a new file; it does not overwrite the source.

## Reaper and Pytyliki relationship

Reaper remains the general language and source-level orchestration owner. Reaper validates the versioned registry and orchestration contracts; Ventu owns VAS syntax, buffer adapters and audio-domain processing. Pytyliki remains a source of explicitly owned native mechanisms. No project silently adopts another project's language semantics.

## Acceptance

The tests cover legacy Quantum scripts, mixed-engine compilation, native parameter bounds, unified offline execution, transactional failure, UTF-8/NUL handling and source/token/step limits.
