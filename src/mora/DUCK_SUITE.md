# Duck Suite

Duck Suite is the single application workspace inside Mora. Concept apps no longer create a new top-level window for every launcher: home-screen, Dock and legacy application shortcuts open the same Suite window and select the corresponding section.

## Run the browser workspace

From the repository root:

```sh
python -m http.server 4173 --directory mora
```

Open `http://127.0.0.1:4173`. The Mora service worker caches the Suite modules and styles for offline use after the first successful load.

## Modules

| Area | Modules |
|---|---|
| Workspace | Files, Projects, Workspaces, Documents, Downloads, Duck Cloud, Trash |
| Tools | Terminal, Git, Storage, DuckBridge, Archive Inspector, Proof, Mora Monitor, Kaskad Mat Studio |
| Apps | Kavun, Ka-bon, Gloverty, Illidia, Unify, Po routes, Potreby, VHS Visual Studio |
| Notes & collections | Poi, Poi-2 Knowledge Base, Love-IL Journal, Seu-Beu Share Review, Red Sparrow |
| System | Duck AI, Sentinel, Restore, Control, Duck Desktop |
| Workbenches | Reaper, Pytyliki, OPlague, VentuSample |

## Local data and backup

User-created projects, notes, expense entries, route markers, game records, device register entries, workspace profiles and review checklists are stored in a namespaced browser profile. The browser file panel reads only files explicitly selected by the user.

Duck Cloud exports these collections to a versioned JSON snapshot. Import validates the snapshot schema, allow-listed collection names, collection sizes and workspace identifiers before writing. If a storage write fails, the importer attempts to restore the prior values. The import limit is 4 MiB. This is a local backup/restore feature, not remote cloud synchronization.

## Native boundaries

- The Terminal is an allow-listed command palette, not Bash, PowerShell or a process launcher.
- DuckBridge inspects selected PE/ELF headers without executing the file.
- Mora Monitor exposes only browser-provided hints such as logical processor count, approximate device memory, screen geometry and connection status. It does not read temperature, SMART, PCI, driver or GPU sensor data.
- Unify maintains a manual device register; it does not scan or connect hardware.
- Illidia maintains a manual game library; launching executables belongs to the native DuckBridge host.
- VHS Visual Studio previews selected images and muted video only. Audio tools remain in VentuSample.
- Potreby embeds its visual showcase. Its Linux/X11 native host remains a separate build target.
- Reaper, Pytyliki, OPlague, VentuSample and Kaskad point to their native workbenches; the browser does not pretend to run their executables.

## Tests

Run the focused Suite contract and logic tests with:

```sh
node --test tests/duck-suite.test.mjs
```

The broader repository test command remains:

```sh
npm test
```
