# Warm Atelier visual rollout — Ivan-VHS/Pytyliki

**Task:** Apply the photo-derived Warm Atelier visual language to the existing interface without changing product behavior or introducing an unapproved language/runtime.

## Known / Inferred / Unknown

- **Known:** undefined
- **Inferred:** undefined
- **Unknown:** undefined

## Rolling NEXT-10

1. **Native source inventory** — Read current Win32 theme constants and existing UI contrast test.  
   Gate: Only presentation constants and tests are changed.  
   Risk / fallback: Keep non-UI and DSP paths untouched.  
   Confidence: High; Status: Verified

2. **Token mapping** — Define warm dark/light semantic colors.  
   Gate: Palette roles preserve focus, warning, error and success meaning.  
   Risk / fallback: Brand never replaces status hues.  
   Confidence: High; Status: Verified

3. **Native header update** — Update current MORA theme constants.  
   Gate: Existing C Win32 functions resolve to the new palette.  
   Risk / fallback: Native screenshot still pending.  
   Confidence: High; Status: Verified

4. **C UI regression** — Update the C contrast test.  
   Gate: Warm palette contrast values are asserted.  
   Risk / fallback: Need run through CMake/CTest.  
   Confidence: High; Status: In progress

5. **Task manifest** — Record C-only task language plan.  
   Gate: Manifest satisfies the task plan schema.  
   Risk / fallback: Directory created under .vhs/tasks.  
   Confidence: High; Status: Verified

6. **Build and CTest** — Run test_ui_ux_40026 target and relevant suite.  
   Gate: Test passes on Linux or Windows as configured.  
   Risk / fallback: Not executed in this session.  
   Confidence: Medium; Status: Ready

7. **Windows host screenshot** — Capture actual native light/dark windows.  
   Gate: Screenshot corresponds to branch build.  
   Risk / fallback: Requires Windows runner.  
   Confidence: High; Status: Ready

8. **Accessibility validation** — Check keyboard, DPI, font scaling and focus in host.  
   Gate: No existing behavior regresses.  
   Risk / fallback: Host-dependent.  
   Confidence: Medium; Status: Ready

9. **Documentation parity** — Update user-facing theme notes after evidence.  
   Gate: Docs match actual compiled palette.  
   Risk / fallback: Don't claim unverified host appearance.  
   Confidence: High; Status: Ready

10. **PR review** — Review diff and open narrow PR.  
   Gate: C source/test and manifest are consistent.  
   Risk / fallback: Await CI evidence for native build.  
   Confidence: High; Status: Ready

## Current execution note

Changes are isolated on `feat/warm-atelier-visual-system`. A written theme or stylesheet update is not proof of a native application screenshot. Report build, browser, Windows-host and visual-regression checks only after they are actually run.
