# Ventu DAK Audio Graph Language Profile v1

**Language identity:** Ventu is the syntax-oriented language track of the Ivan-VHS ecosystem.  
**Language contract:** `ventu.audio-graph/v1`  
**Source extension proposal:** `.vnt`  
**Current domain profile:** typed audio graphs and deterministic offline audio work.  
**Status:** specified profile; no .vnt parser or language runtime is currently claimed  
**Owner:** VentuSample / Ventu audio domain  
**DAK placement:** bounded user-space audio and media workloads  
**Native integration:** Pytyliki supplies eventual device/backend mechanisms; Reaper owns admission and service orchestration

## 0. Keyboard-first source spelling

The proposed .vnt source profile uses one canonical ASCII spelling suitable for desktop and phone keyboards.

- Keywords are lower-case English ASCII words.
- Identifiers match [A-Za-z_][A-Za-z0-9_]*.
- Use ordinary assignment and arithmetic characters such as `=`, `+`, `-`, `*`, `/` and `%`. Prefer the words `maps_to`, `at_most`, `less_than`, `greater_than` and named graph calls over arrow/comparison operators when they make source easier to enter on a phone.
- Named calls express specialized operations; source does not require Greek letters, mathematical glyphs, typographic arrows, subscripts, combining marks, emoji or decorative sigils.
- UTF-8 remains allowed inside strings, comments, localized UI labels and documentation. Rendered mathematical notation is a presentation layer, not a required source spelling.

The sample syntax already uses ordinary words and ASCII punctuation. The final lexer must enforce the same rule and reject non-ASCII syntax tokens rather than silently normalize them. Canonical source uses words such as `maps_to`, `at_most` and `less_than` instead of arrows or comparison glyphs. No .vnt parser is currently claimed. Follow the shared [Mobile-Keyboard Source Standard v1](https://github.com/Ivan-VHS/Reaper/blob/feat/mobile-first-source-syntax-2026-12-02/docs/MOBILE_KEYBOARD_SOURCE_STANDARD_V1.md).

## 1. Purpose

Ventu is the domain language for describing deterministic audio work: source assets, timing, typed DSP graphs, processing parameters, output formats, resource budgets and render provenance.

Ventu is not a kernel language, driver language or replacement for Reaper. It does not manipulate physical memory, interrupt controllers, DMA registers, audio devices or scheduler state. It describes an audio computation. Reaper decides whether DAK admits that computation; the DAK audio service and Pytyliki backend execute it within native resource and device boundaries.

The current VentuSample product remains an offline C++20 renderer with C11 DSP primitives. The .vnt source surface is a proposed language profile until a parser, graph type checker, deterministic executor, diagnostics, conformance corpus and native integration are implemented.

## 2. Domain laws

1. **Frame time is canonical.** Render scheduling uses integer sample-frame indices. Wall-clock time and floating-point seconds cannot silently determine sample positions.
2. **Explicit formats.** Channel layout, sample format, sample rate and quantization are part of the graph type.
3. **Deterministic input.** Every stochastic operation declares an algorithm ID, seed, version and draw order.
4. **Bounded graph.** Node count, edge count, delay memory, maximum frames, output bytes and processing budget are explicit.
5. **No implicit device access.** A Ventu graph cannot open a sound card, access MMIO or submit DMA directly.
6. **No hidden feedback.** Cycles are rejected unless represented by an explicit bounded delay/state node with defined startup and reset semantics.
7. **No silent clipping.** Saturation, limiting, quantization and peak protection are explicit graph operations with measurable outputs.
8. **Evidence travels with audio.** Render metadata records exact inputs, parameters, graph version, engine version and measured output evidence.

## 3. Source model and modules

A Ventu module contains:

- project identity and language contract version;
- target profile: offline-render or, in a later separately qualified profile, realtime-service;
- source asset declarations and import limits;
- clock and format declarations;
- typed DSP nodes and graph edges;
- parameter values and parameter bounds;
- deterministic seed and PRNG identity;
- resource budgets;
- output assets and manifest version;
- validation and evidence requirements.

Imports are explicit and local by default. No arbitrary dynamic module loading or network source fetching is implied.

## 4. Type system

### 4.1 Audio values

The minimum nominal types are:

- SampleRate;
- FrameIndex and FrameCount;
- ChannelCount and ChannelLayout;
- SampleFormat;
- MonoBuffer<T>, StereoBuffer<T> and MultichannelBuffer<T>;
- AudioBuffer<Format, Rate, Layout, Frames>;
- Parameter<T, Unit, Min, Max>;
- Seed<Algorithm, Version>;
- NodeId, PortId and GraphId.

The following formats are distinct types: PCM16, PCM24, F32 and F64. A type conversion must name the conversion and its quantization or saturation policy.

A mono buffer cannot be connected to a stereo-only input without an explicit channel mapping. A 44.1 kHz node cannot be silently connected to a 48 kHz node; an explicit resampler is required.

### 4.2 Physical units

Time and frequency values carry units. A millisecond parameter is not a frame index. Converting duration to frames requires a sample rate and an explicit rounding mode. Frequency cutoffs must be validated against the Nyquist limit and the selected filter's domain.

Gain, decibels, normalized mix amounts, ratios and sample amplitudes are separate dimensions. An amount in the interval 0–1 is not interchangeable with a value in dBFS.

### 4.3 Graph types

Each node declares typed input and output ports. A connection is accepted only when sample rate, sample format, channel layout, frame convention and parameter domains agree or an explicit adapter node is present.

A graph has one or more source nodes and a declared output set. The graph checker rejects dangling ports, duplicate node identities, invalid edges, illegal cycles, unsupported node versions and ambiguous processing order.

## 5. Graph execution semantics

The canonical representation is a directed typed graph. Evaluation follows a stable topological order. Nodes with no dependency relation may execute in parallel only if their effects, memory ownership and deterministic ordering constraints permit it.

For an ordinary node:

~~~text
input buffers + typed parameters
  -> validate
  -> compute bounded output
  -> validate output evidence
  -> publish node result
~~~

A node failure does not publish a partial buffer as a successful result. The graph uses an explicit failure policy: fail-render, substitute-declared-silence, or skip-optional-branch. The selected policy is part of the graph identity and manifest.

Stateful nodes declare their state size, initialization, reset behavior, checkpoint policy and maximum lifetime. Delay and feedback nodes have bounded ring storage and explicit maximum delay. Unbounded recursive graph evaluation is forbidden.

## 6. Determinism and stochastic processing

A deterministic render is identified by:

- exact source asset digests;
- language and graph schema versions;
- engine and DSP-kernel versions;
- algorithm ID and version for every random source;
- seed, variation and event identity;
- canonical parameter serialization;
- deterministic node and draw order;
- sample rate, channel layout and output format;
- quantization and dither configuration;
- render profile and resource budget.

A single global seed is insufficient when node iteration order, thread scheduling or random draw count can vary. Each stochastic node derives a stable substream from the root seed, node identity, algorithm version and event index. The derivation algorithm is versioned.

Parallel execution must not change the output of a deterministic graph. If a kernel cannot guarantee that property, the graph must declare a nondeterministic profile and the manifest must say so.

Cross-platform bit-identical output is a stronger contract than repeatability on one target. It requires fixed-point or fully specified floating-point behavior, math-library constraints, denormal policy, contraction/FMA rules and quantization. It must not be claimed merely because a seed is present.

## 7. Resource and memory safety

Every render declares:

- maximum input bytes and frame count;
- maximum output bytes and frame count;
- maximum graph nodes and edges;
- maximum parallel branches;
- maximum per-node scratch bytes;
- total working-set limit;
- maximum processing steps or deadline;
- cancellation behavior;
- output publication policy.

The current VentuSample limits—bounded PCM16 mono/stereo WAV import, explicit sample-rate bounds and capped source size/frame count—remain product constraints until a versioned profile deliberately changes them.

Buffers use caller-owned or graph-owned storage with explicit lifetimes. A node cannot retain a buffer past graph teardown unless ownership is transferred through a registered output handle. In-place processing requires a declared aliasing contract.

The graph validates every length calculation before allocation or indexing. A resource-exhaustion error cancels the render and discards uncommitted outputs.

## 8. Core node families

### 8.1 Sources and asset operations

- local PCM source;
- bounded slice/chop;
- channel map;
- explicit resampler;
- sample-rate converter;
- frame-domain trim and pad.

Imported files are treated as untrusted binary input. The RIFF/WAVE parser validates chunk sizes, format, channels, block alignment, sample rate, declared frames and total file bounds before reading sample data.

### 8.2 Generators

- seeded oscillator and procedural source;
- deterministic drum/one-shot source;
- event-sequence and pattern source;
- bounded noise generator;
- envelope and modulation source.

Every generator declares phase reset, seed stream, interpolation and numerical policy.

### 8.3 DSP processors

- filters with explicit topology and cutoff bounds;
- gain and pan;
- saturation and clipping;
- compressor and limiter;
- delay and reverb with bounded state;
- ring modulation;
- bit-depth reduction;
- stereo width and channel matrix;
- analysis nodes for peak, RMS, crest and spectral evidence.

The catalogue of named modules is a set of identities, not proof that every identity has a distinct implementation. Each public node maps to a versioned kernel implementation and has an independent validation record.

### 8.4 Output and evidence

The output path declares codec/container, bit depth, channel order, sample rate, overwrite behavior and metadata policy. PCM16 output includes an explicit conversion and clipping policy. A render produces a manifest with source digests, parameter values, seed provenance, engine versions, output digest and measured evidence.

## 9. DAK execution profile

The first DAK profile is offline-render. It is suitable for sample generation, system sounds, accessibility audio assets, notification packs and bounded media processing.

A DAK service request carries:

- graph schema and version;
- validated graph digest or serialized graph;
- source asset handles;
- output handle or publication scope;
- request identity and cancellation token;
- resource budget;
- capability references;
- deterministic/reproducibility requirements.

Reaper owns the policy decision and service lifecycle. DAK native services validate the request again, enforce memory and process isolation, and mediate file publication. Pytyliki provides native audio-device or memory primitives only through an authorized service backend.

Ventu does not call device drivers, own interrupt handlers, change scheduling policy, or access kernel memory.

### 9.1 Future real-time profile

A realtime profile is not implied by the current offline engine. It may be introduced only after DAK has:

- a preemptive scheduler with qualified priority and deadline behavior;
- a pinned, non-pageable audio working set;
- preallocated ring buffers and lock-free or bounded handoff;
- a native device backend and DMA ownership protocol;
- a measured worst-case execution budget;
- underrun, overrun, device-removal and recovery behavior;
- QEMU or hardware evidence for the actual target.

Realtime nodes must be allocation-free and bounded. No filesystem access, blocking IPC, dynamic plugin loading or unbounded logging is permitted on the audio callback path.

## 10. Illustrative Ventu source

The following is proposed .vnt syntax, not executable VentuSample input:

~~~text
project dak.notification_pack
language ventu.audio-graph/v1

target offline_render
clock sample_rate 48000 Hz
format pcm16 stereo

budget {
  input_bytes at_most 16 MiB
  output_bytes at_most 32 MiB
  max_frames at_most 960000
  working_set at_most 64 MiB
  max_nodes at_most 64
  max_parallel_branches at_most 4
}

seed algorithm splitmix64 version 1 value 42

graph notification {
  source tone = oscillator(frequency: 880 Hz, frames: 9600)
  node env = envelope(attack: 8 ms, release: 120 ms)
  node shape = multiply(tone, env)
  node gain = gain(shape, db: -12 dB)

  output pcm = quantize(gain, format: pcm16)
  export pcm as local_asset("notification.wav")
}
~~~

The example expresses a desired graph. It must not be treated as a parser or runtime test until the source language is implemented.

## 11. Reaper and Pytyliki integration

The boundary is:

~~~text
Ventu source
 -> Ventu parser and graph checker
 -> ventu.audio-graph/v1
 -> Reaper service admission and capability policy
 -> DAK audio service
 -> Pytyliki native memory/device backend
 -> output asset + versioned evidence
~~~

Reaper must not reinterpret Ventu DSP node semantics. Ventu must not add new system effects. Pytyliki must not parse .vnt. The DAK audio service is the trusted translation and resource-enforcement boundary.

The Ventu graph schema is distinct from Reaper's typed IR, DABI64 Desktop Host messages and pytyliki.c-abi.v1. Conversion between them is explicit and versioned.

## 12. Conformance corpus

Required positive fixtures:

- mono and stereo graph type compatibility;
- explicit sample-rate conversion;
- deterministic rerender with equal input provenance;
- stable stochastic substreams under independent-node scheduling;
- valid bounded feedback with delay state;
- valid PCM16 quantization and manifest round-trip;
- cancellation before output publication.

Required negative fixtures:

- channel/layout mismatch;
- sample-rate mismatch without resampler;
- Nyquist violation;
- frame/byte overflow;
- oversized RIFF chunk and truncated WAV;
- dangling edge, duplicate identity and illegal cycle;
- stale asset handle;
- missing seed algorithm version;
- working-set and deadline exhaustion;
- implicit device access and unbounded callback operation;
- partial output publication after failure.

## 13. Current implementation boundary

The existing VentuSample C++20/C11 engine supports bounded offline generation and DSP. It does not currently provide a .vnt parser, language compiler, general graph source language, live DAW host, audio-device backend or DAK kernel service. These remain separate implementation milestones.

A feature is implemented only when its parser/validator, typed graph semantics, executor, diagnostics, tests and actual DAK/native integration all exist. A module name, preset catalogue or schema alone is not executable support.


## 14. Proposed .vnt grammar

The following EBNF freezes the intended source shape for review. It is not an implemented parser grammar and does not change the current VentuSample preset or manifest formats.

~~~ebnf
VentuModule       = ProjectDecl, LanguageDecl, TargetDecl,
                    ClockDecl, FormatDecl, BudgetBlock,
                    [ SeedDecl ], GraphDecl, { ExportDecl } ;

ProjectDecl       = "project", QualifiedName ;
LanguageDecl      = "language", "ventu.audio-graph/v1" ;
TargetDecl        = "target", ("offline_render" | "realtime_service") ;
ClockDecl         = "clock", "sample_rate", Integer, "Hz" ;
FormatDecl        = "format", SampleFormat, ChannelLayout ;

BudgetBlock       = "budget", "{", BudgetField, { BudgetField }, "}" ;
BudgetField       = Identifier, Comparison, Quantity ;
Comparison       = "at_most" | "less_than" | "equals" ;

SeedDecl          = "seed", "algorithm", Identifier, "version", Integer,
                    "value", Integer ;

GraphDecl         = "graph", Identifier, "{", { GraphItem }, "}" ;
GraphItem         = SourceDecl | NodeDecl | OutputDecl ;
SourceDecl        = "source", Identifier, "=", CallExpr ;
NodeDecl          = "node", Identifier, "=", CallExpr ;
OutputDecl        = "output", Identifier, "=", CallExpr ;

ExportDecl        = "export", Identifier, "as", CallExpr ;
CallExpr          = Identifier, "(", [ Argument, { ",", Argument } ], ")" ;
Argument          = Identifier, ":", Value ;
Value             = Quantity | Integer | Boolean | String | Identifier | CallExpr ;

Quantity          = Number, Unit ;
Unit              = "Hz" | "kHz" | "ms" | "s" | "dB" | "dBFS"
                  | "frames" | "bytes" | "MiB" | "%" ;
SampleFormat      = "pcm16" | "pcm24" | "f32" | "f64" ;
ChannelLayout     = "mono" | "stereo" | "surround" | Identifier ;
QualifiedName     = Identifier, { ".", Identifier } ;
~~~

A production grammar must additionally freeze comments, numeric bases, string escaping, identifiers, source spans, duplicate keys, literal overflow and error recovery. The parser must reject unrecognized top-level declarations and never evaluate arbitrary source text.

### 14.1 Static graph checks

Before execution, the graph checker must prove:

- every referenced node and port exists;
- each node identity is unique within its graph;
- each input is connected exactly once unless optionality is explicit;
- each output is consumed or intentionally exported;
- channel layout, rate, format and frame-domain types agree;
- conversion nodes are explicit;
- the graph is acyclic except for registered bounded state nodes;
- all stateful nodes have a finite state allocation and reset contract;
- every node and output fits the declared render budget.

The graph checker produces a canonical, stable graph order and normalized parameter record. If two independent nodes are reordered during execution, the resulting output must still satisfy the declared determinism class.

## 15. Canonical render identity and numerical profiles

A render identity is a digest over canonical source graph, source asset digests, schema version, engine/kernel versions, algorithm versions, seeds, normalized parameters, sample rate, layout, output format, quantization policy and render profile.

Numerical profiles:

| Profile | Contract |
|---|---|
| repeatable-local | Same engine build and target reproduce the declared output |
| deterministic-target | Same target profile and approved kernel versions reproduce the declared output |
| cross-target-tolerant | Different targets may vary only within declared signal tolerances |
| bit-identical | Byte-identical output; requires an explicit fixed numerical contract |

Bit-identical output cannot be inferred from a seed. It requires specified floating-point contraction, FMA behavior, denormal handling, rounding, dither, math kernels and operation order. Otherwise the graph must declare a weaker reproducibility class and record measured deltas.

## 16. DAK control-plane and data-plane separation

Control-plane operations include graph parsing, type checking, resource planning, memory reservation, device negotiation, activation and shutdown. These may allocate and use bounded service IPC.

The data plane processes prevalidated blocks using preallocated memory. It must not parse source, allocate, open files, perform network requests, wait on a general lock or call a service manager.

Ventu publishes an immutable prepared graph. DAK AudioSubsys owns activation, period buffers, device lifetime and revocation. Pytyliki owns the device/DMA/interrupt mechanism. Reaper owns policy and service orchestration. The callback uses only the sealed graph, preallocated state and validated period buffers.

The first supported DAK integration remains offline rendering. The realtime profile stays unavailable until the scheduler, device backend, DMA lifecycle, memory pinning and worst-case execution evidence all pass the separately specified gates.
