# Screenshot Atlas

Updated: 2026-12-21

This atlas indexes **checked-in UI screenshots** for the DAK application family. It deliberately distinguishes a captured application surface from concept art, architecture diagrams and visual-system references. A screenshot is not described as a current build unless its source workflow/version is recorded.

## Runtime and product screenshots

### DAK desktop shell

![DAK desktop shell](../assets/screenshots/dak-desktop.png)

Tracked screenshot: `assets/screenshots/dak-desktop.png`.

### DAK mobile shell

![DAK mobile shell](../assets/screenshots/dak-mobile.png)

Tracked screenshot: `assets/screenshots/dak-mobile.png`.

### Pytyliki workbench

![Pytyliki workbench](../projects/pytyliki/assets/screenshots/pytyliki-workstation.png)

Tracked screenshot: `projects/pytyliki/assets/screenshots/pytyliki-workstation.png`. The desktop build is also produced by the [Pytyliki Desktop Build workflow](https://github.com/Ivan-VHS/Pytyliki/actions).

### Reaper Studio

![Reaper Studio](../projects/reaper/assets/screenshots/reaper-studio.png)

Tracked screenshot: `projects/reaper/assets/screenshots/reaper-studio.png`.

A new 1920×1080 native-window capture is being produced by the [Reaper live desktop screenshot workflow](https://github.com/Ivan-VHS/Reaper/actions/workflows/readme-live-desktop-screenshot.yml). Its artifact is kept with the workflow run until a reviewed capture is promoted into this atlas.

### OPlague workbench

![OPlague workbench](../projects/oplague/assets/screenshots/oplague-workbench.png)

Tracked screenshot: `projects/oplague/assets/screenshots/oplague-workbench.png`.

### VentuSample Studio

![VentuSample Studio](../projects/ventusample/assets/screenshots/ventusample-studio.png)

Tracked screenshot: `projects/ventusample/assets/screenshots/ventusample-studio.png`.

### Kaskad live site

![Kaskad live site](https://raw.githubusercontent.com/Ivan-VHS/Kaskad/main/assets/screenshots/kaskad-live-site.png)

Source: [Kaskad repository screenshot](https://github.com/Ivan-VHS/Kaskad/blob/main/assets/screenshots/kaskad-live-site.png). This is a live-site capture, **not** a native Kaskad desktop-workbench capture.

## Capture still required

The following products do not yet have a clearly identified, checked-in native/runtime screenshot in this atlas:

- **Kaskad Research Workbench** — capture the desktop workbench separately from the live site.
- **Ynifed** — capture the local decision archive with a representative record and revision history.
- **MEMENTO** — capture the Qt desktop workbench with its current native theme.
- **SAM Control Center** — capture the real browser UI with the SAM catalogue loaded.
- **Kungen Control Center** — capture the real browser UI with the Kungen catalogue loaded.

## Capture standard

New runtime captures should use the same desktop viewport (1920×1080), show the application itself rather than an isolated concept render, and use a representative non-sensitive sample state. Keep the full window chrome, product identity, navigation, primary work area and status region visible. When a viewport cannot be supported, record the actual dimensions beside the image.

Concept artwork and design explorations belong in the visual atlas, not in this runtime screenshot section.