# Veles sampler theme

## Outcome
Add an optional wood, brass and parchment visual profile inspired by the uploaded MPC/Veles reference. Preserve Imperial Noir, Mora, Light and Dark, and keep the audio path offline.

## Ten-stage forecast
1. Add the Veles semantic palette to the native theme model. Status: implemented in branch; build pending.
2. Expose Veles as a selectable theme and as the first-install default. Status: implemented in branch.
3. Preserve saved theme IDs and prior settings migration. Status: pending test.
4. Keep palette contrast legible across menus, sliders, editors and status labels. Status: pending visual review.
5. Confirm no generator or render parameters are modified. Status: pending diff review.
6. Build the Qt desktop target on Windows. Status: pending CI.
7. Run generator determinism and audio regression tests. Status: pending CI.
8. Verify MIDI export and preset save/load remain unchanged. Status: pending.
9. Capture a real Windows application screenshot at common DPI scales. Status: pending; current preview will be illustrative.
10. Review and merge only after required checks. Status: pending.

## Known / inferred / unknown
- Known: the Qt workstation already has a persisted theme selector and a mora::ui::palette contract.
- Inferred: a new enum value and palette branch can be added without altering DSP or generator behavior.
- Unknown: exact appearance with all installed system fonts and Windows scaling until native execution.
