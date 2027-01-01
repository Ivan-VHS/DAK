# VentuSample — physical material system v2

**Status:** implemented native Qt painting for the current workstation controls. The system is a product interface treatment, not a claim that the software is connected to physical hardware.

## Material intent

The interface should read as a compact professional sampler / offline production instrument. It is not a flat app skin with shadows added. Every surface has a material, thickness, edge, and interaction response.

The existing Lobster Noir palette is retained:

| Material role | Token | Value |
|---|---|---|
| Deep chassis / recess | Black | `#0A0809` |
| Main faceplate | Coffee Bean | `#200C0C` |
| Signal enamel | Lobster Pink | `#E95D5B` |
| Selected/engraved recess | Night Bordeaux | `#560E11` |
| Machined edge | Graphite | `#443D3E` |

Text and focus colors come from the existing semantic theme. Audio measurements and source content keep their own meaning.

## Physical construction

### 1. Outer chassis — powder-coated metal

- Deep, slightly warm black faceplate with a layered edge and a soft upper reflection.
- Fine deterministic micro-grain is tiled over the faceplate; it is generated locally and does not use external images.
- Four countersunk fasteners have a metal head, dark slot, highlight arc and contact shadow.
- Side bumpers use a rubber-like dark finish with diagonal grip ribs.
- The main content sits inside the faceplate rather than floating as separate cards.

### 2. Section panels — brushed alloy

- Each production section is a raised metal plate with a dark underside, top bevel and narrow accent engraving.
- Horizontal machining grain is clipped to the panel face.
- Corner screws anchor the panel to the chassis.
- Section titles look printed/engraved on a small inset title strip; a fine signal rule continues the panel seam.
- Inner content uses real layouts and controls; the plate does not intercept input.

### 3. Buttons — raised mechanical caps

- A dark metal bezel surrounds a raised cap.
- The cap has a brighter upper bevel, a darker lower edge, micro-ribbing and a contact shadow.
- The primary render action uses the Lobster Pink enamel finish.
- Hover brightens the rim; pressed state lowers the cap and reverses its bevel; disabled state loses contrast without losing its label.
- Checkable buttons can expose a small signal lamp.
- Focus is drawn as a separate high-contrast dashed ring, not confused with hover.

### 4. Faders — recessed rail and machined grip

- The slider well is dark and recessed, with an inner edge and a narrow active channel.
- Fine calibration marks remain visible beneath the thumb.
- The thumb is a bevelled aluminium grip with longitudinal ribs and a red position line.
- Existing QSlider ranges, valueChanged signals, keyboard input and accessibility labels are preserved.

### 5. Switches — rubber well and domed cap

- Checkboxes on the main workstation are painted as physical two-position switches.
- The switch body is a dark recessed well; the cap has a domed metallic/rubber finish.
- The active state has a lens-like signal point as well as a real checked state.
- The control remains an ordinary QCheckBox: click, Space, focus, checked state, tooltip and accessibility semantics remain native.

### 6. Glass readouts and inset controls

- Numeric value labels are rendered as small dark glass windows with a warm signal readout.
- Line edits, combo boxes and numeric entries use recessed wells and metal-capped selector/spinner edges.
- BPM status uses a radial lens treatment with its textual label retained.
- Progress remains tied to the actual renderer state; no decorative or fabricated progress is introduced.

## Native implementation

The material widgets live in `src/material_widgets.hpp/.cpp`:

- `MaterialChassis`
- `MaterialGroupBox`
- `MaterialButton`
- `MaterialSlider`
- `MaterialToggle`

They paint with Qt's QPainter and standard Qt widget events. A small deterministic texture tile is generated once and reused; painting does not perform file or network I/O, use a GPU, or allocate a new texture on every frame. `MainWindow::applyTheme` supplies the selected semantic palette to every material surface so theme changes stay synchronized.

The existing workstation's QGroupBox, QPushButton, QSlider and QCheckBox behavior is retained through subclasses. Secondary Qt surfaces use a matching raised/recessed QSS material treatment.

## What is deliberately not faked

The current product does not expose a dedicated waveform editor, sample-pad performance bank, magnetic tape transport, physical patch-cable bay, jog wheel, analog VU meter, or physical audio jack panel. These are not drawn as functioning devices by this visual update. They should only be added when backed by real product workflows and domain state.

The renderer remains deterministic and offline. This work does not add live audio-device capture, real-time playback, driver support, recording, VST/AU hosting or a DAW transport.

## Accessibility and performance

- Material layers are decorative; hit targets and focus behavior remain owned by Qt widgets.
- Button and switch labels remain textual; status is not represented by color alone.
- The texture is static and deterministic. No looping animation or blur is used.
- Existing Reduce Motion, Eco, keyboard shortcuts, scalable text, minimum target and accessibility labels remain in force.
- The QPainter path uses bounded geometry and a cached tile rather than unbounded per-paint image generation.

## Verification

`tests/test_material_widgets.cpp` exercises button activation, switch toggling, slider value retention and non-flat widget rendering. It is registered as `ventusample-material-widgets` when the Qt 6 desktop target is available.

The current execution container does not include Qt 6 Widgets. Native compilation and the widget render smoke test must therefore be confirmed by repository CI / a Qt-enabled target. The implementation is not reported as native-build verified until those results complete.
