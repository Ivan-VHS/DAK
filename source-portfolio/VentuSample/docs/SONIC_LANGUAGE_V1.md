# Sonic Language v1

**Version:** 1.0.0  
**Status:** specified descriptive vocabulary; preset parsing and renderer integration are not yet claimed.

## Purpose

VentuSample already has a typed music-genre profile, deterministic style envelopes and an offline render workflow. This contract adds a complementary descriptive layer: a musical "language" for naming a sound's identity, palette, articulation, structure, expressive intent and delivery medium.

The supplied twenty language-oriented phrases are retained as exact labels. They are organized into audio-facing roles so that a producer can describe a sound without turning natural-language terms into undocumented renderer controls.

- Vocabulary: [`vocabulary/sonic_language.v1.json`](../vocabulary/sonic_language.v1.json)
- Schema: [`schemas/sonic-language.v1.schema.json`](../schemas/sonic-language.v1.schema.json)
- Existing style contract: [Genre contracts v1](GENRE_CONTRACTS.md)
- Exact hip-hop identity labels: [Anthem Identity Vocabulary v1](ANTHEM_IDENTITY_V1.md)
- Existing production workflow: [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md)

## Language roles and audio mapping

| Role | Musical meaning | Existing parameter families |
|---|---|---|
| `identity` | User-declared genre identity or musical dialect | style and genre profile |
| `medium` | How the sound is carried and presented | source asset, timbre and stereo |
| `idiom` | Recurring production idioms and stylistic devices | production technique and texture chain |
| `register` | The descriptive register selected by the producer | user-authored profile labels |
| `structure` | How phrases and parts are organized | bars, phrase turns, arrangement roles and offline routing |
| `lexicon` | The available palette of sound-producing elements | samples, instrument roles and DSP module IDs |
| `articulation` | How notes and hits begin, move and decay | swing, snare offset, humanization and transient shape |
| `expression` | The intended expressive character | energy, density, aggression and brightness |

The mapping is semantic guidance, not a claim that every listed dimension is currently exposed as a single UI field or that a phrase can be converted automatically into numeric render parameters.

## Supplied vocabulary

| ID | Exact label | Role |
|---|---|---|
| sl-001 | Tongue Tongue Linguistic System | `identity` |
| sl-002 | Speech Lingo Communication Medium | `medium` |
| sl-003 | Lingo Vernacular Speech Form | `identity` |
| sl-004 | Linguistics Idiom Human Speech | `idiom` |
| sl-005 | Dialect Parlance Verbal Communication | `identity` |
| sl-006 | Vernacular Patois Written Communication | `identity` |
| sl-007 | Idiom Dialect Spoken Tongue | `idiom` |
| sl-008 | Expression Jargon Natural Tongue | `expression` |
| sl-009 | Communication Argot Formal Language | `register` |
| sl-010 | Discourse Locution Native Tongue | `structure` |
| sl-011 | Lexicon Discourse Mother Tongue | `lexicon` |
| sl-012 | Vocabulary Speech Foreign Tongue | `lexicon` |
| sl-013 | Terminology Linguistic Medium Artificial Language | `lexicon` |
| sl-014 | Patois Communication Code Constructed Language | `idiom` |
| sl-015 | Diction Linguistic System Symbolic System | `articulation` |
| sl-016 | Manner of Speech Speech Medium Expression System | `articulation` |
| sl-017 | Linguistic System Means of Expression Communication Protocol | `structure` |
| sl-018 | Communication Code Mode of Communication Linguistic Structure | `structure` |
| sl-019 | Speech System Natural Tongue Verbal Code | `structure` |
| sl-020 | Means of Communication Linguistic Framework Means of Expression | `medium` |

## Runtime and safety boundaries

- The vocabulary is metadata only. No natural-language parser, fuzzy synonym resolver, prompt-to-parameter model or hidden command interpreter is introduced.
- The current Reaper `reaper.music.genre-profile.v1` remains the authoritative numeric genre contract. This vocabulary does not modify that schema or its required fields.
- VentuSample remains an offline audio workstation. No real-time audio host, device access, VST/AU hosting, network service or automatic source recording is introduced.
- Cultural identity, geography, native language and provenance must never be inferred from timbre or a style label. Identity labels are producer-supplied descriptors only.
- Existing `ventusample.pack.v2`, preset v1 and genre-report v1 compatibility remain unchanged.

## Acceptance checks

1. The registry contains exactly twenty unique IDs and exact labels.
2. Every term has one documented audio-facing role.
3. The registry validates against its JSON Schema.
4. Existing preset, genre-report, pack and WAV contracts remain unchanged.
5. Any future prompt/parser integration requires a separately versioned contract, bounded input, deterministic interpretation rules and negative tests.
