# Future Luminous Functionalism — Shell Standard v1

**Status:** shared visual-material contract for DAK shell surfaces.  
**Scope:** browser desktop shell, Mora desktop shell and the mobile shell.  
**Palette ownership:** unchanged; each product continues to own its semantic colors.

## Visual direction

The target is a finished, tactile interface rather than a flat wireframe or a glow-heavy sci-fi dashboard. The shell should feel carefully manufactured: calm geometry, layered materials, soft relief, directional highlights and clear spatial hierarchy.

## Material grammar

1. **Canvas:** use a quiet, low-contrast radial light field and restrained vignette. Wallpaper remains independent of functional controls.
2. **Chassis:** the outer workspace has a readable silhouette, a subtle rim, a real shadow and a small inner highlight.
3. **Panels:** separate elevation with surface tone, edge light and soft shadow. Do not rely on blur alone to distinguish layers.
4. **Controls:** give frequently used controls a tactile pressed/hover response, visible focus and a practical minimum touch target of 44 CSS px.
5. **Glass:** reserve translucency for shell chrome, dock and overlays. Text, logs, waveforms, metrics, evidence and forms retain stable opaque fallbacks.
6. **Lighting:** use one broad key light and restrained edge highlights. Avoid stacking bright glows around every object.
7. **Geometry:** use organic but disciplined radii. Keep a stable grid and consistent spacing; do not turn every control into a pill.
8. **Typography:** retain the product's chosen interface and display typefaces. Keep data, identifiers and measurements tabular or monospaced.

## Identity and semantic invariants

- The shared stylesheet design-system/future-luminous-shell-v1.css defines material, radius and motion tokens only.
- It must not replace a product's page, surface, text, accent, focus or status palette.
- DAK/Mora yellow remains a focused brand signal, not a long-form text color.
- Success, warning, error and information continue to use the owning product's semantic roles; color is never the only status cue.
- User-authored media, waveforms, charts, security severity and technical measurements are never recolored as decoration.
- Presentation code remains outside DSP, kernel, compiler, hardware and other domain-critical execution paths.

## Motion and accessibility

- Direct feedback: 80–140 ms.
- Panel transition: 160–240 ms.
- Context transition: 260–380 ms.
- Respect reduced-motion and reduced-transparency preferences.
- Keep keyboard focus visible against both light and dark surfaces.
- Test at 320, 390, 768, 1024 and 1440 CSS px; verify 100%, 125%, 150% and 200% scaling.
- Retain opaque fallbacks for browsers without backdrop-filter support.

## Adapters

- desktop/technical-atlas.css: DAK desktop reference shell; retain its Technical Atlas grid and Triad palette while restoring layered surfaces and depth.
- ecosystem/mora/styles.css: Mora desktop shell; keep its existing black/yellow identity and app-owned icon accents.
- mobile-dak/styles.css: touch-first mobile shell; keep its warm gold accent, safe-area behavior and existing settings modes.
- Native Qt, Win32 and compositor renderers require separate toolkit adapters and physical-device validation. A browser theme is not evidence of native compositor support.

## Verification gates

1. Shared material tokens load locally and are included in both PWA cache manifests.
2. Dark and light appearance modes retain their original semantic colors.
3. Focus, touch-target, reduced-motion and responsive contracts continue to pass.
4. CSS effects have opaque fallbacks and do not invent device or system state.
5. Automated UI contract tests and existing shell/browser checks pass before release.
