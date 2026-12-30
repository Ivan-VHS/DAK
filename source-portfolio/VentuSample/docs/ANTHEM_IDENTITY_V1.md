# Anthem identity vocabulary v1

**Status:** metadata-only audio vocabulary; not a renderer preset, genre classifier or automatic parameter mapping.

## Canonical ownership

Reaper is the canonical terminology owner in `domains/semantic_lexicons.rpr`. This VentuSample projection pins the Reaper revision `3c7b69beddc76f70d860810d84766c217f69adaf` and the exact lexicon blob `96e7b5a0d24daff171f3ae1237cd3ec083380454`; it preserves the exact label order and spelling for the two audio-facing columns.

- Data: [`vocabulary/anthem_identity.v1.json`](../vocabulary/anthem_identity.v1.json)
- Schema: [`schemas/anthem-identity.v1.schema.json`](../schemas/anthem-identity.v1.schema.json)
- Reaper canonical catalog: [`domains/semantic_lexicons.rpr`](https://github.com/Ivan-VHS/Reaper/blob/3c7b69beddc76f70d860810d84766c217f69adaf/domains/semantic_lexicons.rpr)
- Existing numeric genre contract: [Genre contracts v1](GENRE_CONTRACTS.md)
- Descriptive vocabulary framework: [Sonic Language v1](SONIC_LANGUAGE_V1.md)

## Profiles

| Profile ID | Canonical concept | Labels |
|---|---|---:|
| `dipset_ascent` | God-level Modern Dipset Anthem | 20 |
| `metro_grit_luxe` | Luxe Raw NYC Anthem | 20 |

Each list is an ordered display vocabulary. Ordinal position is retained; the first JSON item is item 1 and the last is item 20. Duplicate or blank labels are not permitted.

## Runtime boundary

The profile is deliberately `metadata-only`. Selecting a descriptive label does not change BPM, swing, density, aggression, sample choice, DSP modules, plugin permissions or render output. Existing typed genre profiles (for example `neo_dipset`, `east_coast` and `g_unit`) remain separate numeric contracts and keep their own validation rules.

The labels do not imply artist identity, geographic origin, cultural identity or provenance. They are user-selectable naming metadata, not facts inferred from audio.

## Compatibility

This vocabulary is additive. It does not alter `ventusample.preset.v1`, `ventusample.pack.v2`, `reaper.music.genre-profile.v1` or `ventusample.genre-report.v1`. Any future mapping from a label into render parameters requires a separately versioned contract, explicit parameter bounds and negative tests.
