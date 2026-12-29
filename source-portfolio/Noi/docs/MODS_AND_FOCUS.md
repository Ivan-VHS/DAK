# Noi Mods, Focus and Optical Library

## Built-in mods

Noi ships 33 `.noi-mod` packages, within the requested 23–42 range. They include Soviet optics, film looks, detail guards, archive restoration, focus/detail tools, broadcast cleanup, night looks and skin-safe tonal recipes.

A `.noi-mod` archive contains exactly one `manifest.json`. It cannot contain scripts, binaries, symlinks, nested paths, network hooks or arbitrary shader code. The manifest uses `noi.mod.v1`; each pipeline has at most 12 stages and may use only the allowlisted FFmpeg operations with bounded numeric values.

Imported add-ons are stored under the per-user Noi configuration directory. Built-in add-ons cannot be deleted through the GUI.

## Focus Assist

- **Off** — no overlay.
- **Smart** — chooses low/standard/strong peaking based on stream metadata.
- **Low / Standard / Strong** — manually selected focus-edge visibility.

Focus peaking is an inspection overlay; it is not an autofocus system and does not improve the underlying recording.

## Period optics

The selectable library includes Helios 44-2/40-2, Jupiter-9/37A, Mir-1B, Industar-61/50-2, Zenitar-M, Tair-11A and Vega-12B character approximations, plus Biotar, Sonnar and Petzval-inspired looks. The optical effect controls are bounded FFmpeg filters rather than an expensive physically based lens renderer.
