# LCO Audio Evidence and Archive Sidecar — VentuSample NEXT-10

**Scope:** deterministic offline sonification, audio provenance and archive metadata. No real-time audio host, live sensor capture, medical signal analysis or consciousness/voice-identity inference.

## Known / Inferred / Unknown
- **Known:** VentuSample has an offline renderer, pack.v2 manifest, deterministic seeds, audio evidence and an LCO sonification profile; the new archive record is a sidecar linked to pack.v2 by hash.
- **Inferred:** archive provenance can extend package audit without changing the render manifest or DSP core.
- **Unknown:** cross-platform bit-exact parity, approved external dataset rights, ultrasonic sensor formats and qualified mapping profiles for every scientific metric.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Bind archive sidecar to canonical pack.v2 | Existing manifest and sidecar schema | Schema ID and hash resolve to exact pack.v2 artifact | Competing manifest; pack.v2 stays canonical | High | In progress |
| 2 | Map selected non-identifying LCO series to versioned audio controls | Sonification profile | Units, normalization, time order and missing-data behavior declared | Sound mistaken for raw data; chart/table remains equivalent | Medium | Ready |
| 3 | Preserve source lineage, rights and privacy | Dataset and licences | Every source has hash, permission and attribution | Unknown rights; block export or mark restricted | High | Predicted |
| 4 | Record renderer/DSP revision, seed and parameter hash | Offline engine | Re-render resolves to exact configuration | Seed alone insufficient; include platform/revision | High | Predicted |
| 5 | Define replay comparison and tolerance | Golden renders | Exact/tolerant result with documented metric | Floating-point variation; separate outcomes | Medium | Predicted |
| 6 | Expand golden audio regression corpus | Known outputs | Samples, channels, loudness/peak and hashes checked | Metrics mistaken for artistic quality; keep descriptive | Medium | Predicted |
| 7 | Verify source immutability and no live capture | Offline architecture | Dataset hash unchanged; no microphone/network polling | Scope creep; deny live capture APIs | High | Predicted |
| 8 | Add archive index and sidecar round-trip | Pack.v2 and sidecar | Export/import preserves references and integrity | Migration risk; keep old pack versions readable | Medium | Predicted |
| 9 | Validate accessible sonification | Mapping profiles | Listening review plus numeric comparison and visual equivalent | Misleading mapping; expose mapping and limits | Medium | Predicted |
| 10 | Release reproducibility report | Stages 2–9 | CI parity, rights review, integrity and migration notes | No sensor validation; scope remains offline audio | Medium | Predicted |

Branch status: archive sidecar schema and LCO integration docs present. No renderer migration, live sonification or sensor/ultrasound capability is claimed.
