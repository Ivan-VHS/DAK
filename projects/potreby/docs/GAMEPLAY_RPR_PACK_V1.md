# Potreby Gameplay RPR Pack v1

This addition extends existing Potreby and HopeYouRise contracts without introducing a second combat world.

- gameplay_rpr_pack.rpr: local HopeYouRise action admission, existing move validation and procedural phrase admission.
- gameplay_animation_pack.rpr: 60 Hz semantic clip validation for the canonical Potreby fighter IDs.
- gameplay_replay_pack.rpr: monotonic local replay event checks.

Potreby remains authoritative for its 60 Hz simulation, contacts, hitboxes, damage, stun, rounds and replay recording. No matchmaking, servers, online rollback, remote AI or network requirement is added. Slide remains disabled and Feint remains a no-op until the corresponding game states exist. Animation metadata is not artwork and cannot apply damage.

Run projects/potreby/tests/gameplay_rpr_pack_tests.rpr with the Reaper interpreter and VM.
