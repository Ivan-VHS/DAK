# DuckOS · Mora Desktop

DuckOS now contains **Mora**, the unified desktop shell for the Ivan-VHS application family.

## Run Mora

Open [mora/index.html](mora/index.html) in a browser. For installable offline-shell behavior, serve the repository through HTTPS or localhost:

```sh
python -m http.server 8000
``

Then open `http://localhost:8000/mora/`.

## Connected native workspaces

| Project | Role | Desktop technology |
| --- | --- | --- |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor diagnostics and metrics | Win32 |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language and Studio IDE | Tk |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device and driver inspection | Tk |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Procedural audio workstation | Qt |
| DuckOS | OS and desktop shell | Mora web shell prototype |

Implementation maturity, supported platforms and subsystem behavior must be stated from the current source, build configuration and tests. Architecture proposals and roadmap entries are not implementation evidence.


## Visual language

See [Mora Amber design system](docs/MORA_AMBER_DESIGN_SYSTEM.md) for the desktop shell palette, composition, motion and accessibility contract.
