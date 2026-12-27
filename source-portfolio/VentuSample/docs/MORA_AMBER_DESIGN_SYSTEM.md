# Mora Amber native theme — VentuSample

**Maintainer:** Ivan-VHS

VentuSample now uses the shared Mora Amber profile by default. Light and Dark remain available through a named selector. Settings are stored under the existing Qt `QSettings` group; the legacy `dark` boolean is still written for older builds. `MORA_THEME_MODE=amber|mora|light|dark` can override the saved profile at launch.

## Canonical palette

| Role | Value |
|---|---|
| Workspace | `#211913` |
| Panel | `#33261D` |
| Primary text | `#FFF3E2` |
| Secondary text | `#E7D2B8` |
| Muted metadata | `#C4A98A` |
| Primary action | `#D58B3D` |
| Hover / focus | `#EAA653` / `#F3C16B` |
| Critical signal | `#B64A40` |
| Muted olive | `#526347` |
| Selection | `#60442E` |
| Structural edge | `#75543A` |

## Workstation boundary

The native palette is sourced from `mora_theme.hpp`. Parameter labels, units and control sizes remain explicit. Progress tracks use a linear amber fill; red is reserved for critical/destructive states. The visual profile does not change generator parameters, export formats or DSP processing.

Reduced Motion and Eco remain authoritative. GUI transitions stay on the GUI thread and never enter audio render workers or DSP callbacks.

## Verification

The Qt UI/UX test now checks the Mora Amber palette and text contrast alongside the previous Light/Dark profiles. Audio and generator output remain independently tested.

## Imperial Noir companion profile

The optional `Theme::Imperial` palette imports the supplied black-glass / signal-gold material treatment without replacing Mora Amber. It is intended for a media-focused or dark showcase surface when the application explicitly opts into that profile.

| Role | Value |
|---|---|
| Workspace | `#050505` |
| Panel | `#101010` |
| Elevated glass | `#1A1C20` |
| Primary text | `#F5F5F5` |
| Supporting text | `#D8DADF` |
| Muted metadata | `#979BA4` |
| Signal Gold action | `#FFD700` |
| Gold hover / focus | `#FFE36A` |
| Critical signal | `#FF7777` |
| Selection | `#332A00` |
| Structural edge | `#34373D` |
| Secondary information accent | `#79B8FF` |

Use translucent glass only for transient transport/context chrome and compact non-destructive panels. Waveforms, clips, timeline grids, mixer meters, plugin controls, logs and project metadata remain crisp and opaque. Gold may mark transport focus, playhead progress and the selected item; it must not recolour audio data or imply playback/recording when the engine is stopped. Preserve the current light and dark profiles and keep all material work on the GUI thread, outside DSP/audio callbacks.

The source screenshot is an aesthetic reference only. Ventu adopts its hierarchy and material restraint, not its video-player UI or fictional media content.

