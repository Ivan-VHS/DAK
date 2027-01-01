# Potreby music assets

All music is game-owned content. Keep MP3 bytes unchanged; do not copy tracks into the DAK kernel, boot image, system audio player or global OS sound pack.

The canonical manifest separates:
- four legacy tracks described by the Ponble 0.4.0 report; their role mapping is known, but hashes were not present in that report;
- six additional tracks from the Pondl game-only music pack, with duration, format and SHA-256 metadata;
- the duplicate Terminal Knockout 2 upload, excluded from the runtime playlist because its SHA-256 matches the retained source.

The manifest is metadata only. Import original files into this directory and verify hashes before packaging. The four legacy tracks remain separate until their original bytes are re-imported and hashed; do not assume differently named files are unique or identical.

Music stays outside the combat resolver. Decode/output failure degrades to silence and never changes damage, priority, timing, stamina, match outcome or replay state.
