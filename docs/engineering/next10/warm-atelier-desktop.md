# Warm Atelier visual rollout — Ivan-VHS/DAK

**Task:** Apply the photo-derived Warm Atelier visual language to the existing interface without changing product behavior or introducing an unapproved language/runtime.

## Known / Inferred / Unknown

- **Known:** undefined
- **Inferred:** undefined
- **Unknown:** undefined

## Rolling NEXT-10

1. **Shell inventory** — Inspect Mora preview, native shell boundary, theme manifest and responsive styles.  
   Gate: Changed paths are limited to browser preview and static manifest/theme.  
   Risk / fallback: Native shell uses a separate host boundary.  
   Confidence: High; Status: Verified

2. **Shared visual contract** — Adopt the shared Warm Atelier color and component rules.  
   Gate: Palette and status roles are explicit.  
   Risk / fallback: Avoid making the desktop feel like a clothing-store website.  
   Confidence: High; Status: Verified

3. **Mora desktop CSS** — Restyle shell, navigation, workspace, cards, dialogs and dock.  
   Gate: No cold neon base remains in primary shell surfaces.  
   Risk / fallback: Some nested styles may require browser screenshots to catch.  
   Confidence: High; Status: In progress

4. **Default theme and app accent** — Set the preview to warm light and manifest accent to burgundy.  
   Gate: HTML metadata and app manifest agree.  
   Risk / fallback: Saved settings are not implemented by the preview; preserve existing toggle.  
   Confidence: High; Status: Verified

5. **Responsive review** — Inspect compact and narrow breakpoints.  
   Gate: Navigation and command actions stay reachable.  
   Risk / fallback: Browser/device screenshots not yet available.  
   Confidence: Medium; Status: Ready

6. **Keyboard and reduced motion** — Validate focus, theme toggle, dialogs and reduced-motion selectors.  
   Gate: No keyboard trap; visible focus; no ambient motion in reduced mode.  
   Risk / fallback: Needs browser runtime test.  
   Confidence: Medium; Status: Ready

7. **Native Mora parity map** — Compare preview tokens with Qt/Win32 adapter tokens.  
   Gate: Differences are documented without CSS runtime dependency.  
   Risk / fallback: Native shell source is separate and must be tested on host.  
   Confidence: Medium; Status: Ready

8. **App-surface adoption** — Apply tokens to Mora panels only where the app surface exists.  
   Gate: No placeholder panels or invented workflows.  
   Risk / fallback: Some catalog entries are partial or policy-only.  
   Confidence: High; Status: Ready

9. **Visual regression capture** — Capture light/dark desktop and compact screenshots.  
   Gate: Screenshots are from the actual app revision.  
   Risk / fallback: Requires browser/host runner.  
   Confidence: High; Status: Ready

10. **Final diff and delivery** — Review stylesheet specificity, JSON and accessible states; open PR.  
   Gate: PR has clean diff and exact validation notes.  
   Risk / fallback: Do not claim Windows-native parity from browser preview.  
   Confidence: High; Status: Ready

## Current execution note

Changes are isolated on `feat/warm-atelier-visual-system`. A written theme or stylesheet update is not proof of a native application screenshot. Report build, browser, Windows-host and visual-regression checks only after they are actually run.


### Native palette contract anchor

The DAK C + GitHub Language Gate treats HTML/CSS as changed source and requires one meaningful C implementation file plus one task-language plan. The branch now includes `foundation/mora_theme_contract.c/.h`, a host-testable C11 contract that checks semantic palette contrast, distinct status roles and the 44 px target-size floor. `tests/test_mora_theme_contract.c` covers both Warm Atelier palettes and negative cases; the CMake target is registered as `dak-mora-theme-contract`. This validator is a real regression boundary, not a UI renderer and not a new runtime dependency.
