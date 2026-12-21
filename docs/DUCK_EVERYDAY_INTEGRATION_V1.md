# Duck Everyday — DAK integration v1

## Product ownership

The product source lives at `projects/duck-everyday/`. The subtree owns its PWA entry point, ten domain workflows, IndexedDB store, backup/restore, static assets, service worker, C11 money primitives and tests. DAK owns the host integration and launch policy.

## Mora browser desktop

The DAK browser desktop registers Duck Everyday in the project sidebar, dock and command palette. It opens the PWA in an embedded Mora application window. The iframe is initialized on first launch and unloaded when the window closes so browser media capture does not silently continue in a hidden view.

## Native Qt desktop

`mora/apps.json` registers a separate `browser_workbenches` record. The native Qt application catalog validates the runtime marker, user-initiated-only policy, fixed relative HTML entry point, extension and canonical path containment. When the user presses Open, the host opens that local file through `QDesktopServices`.

The launch path does not use QProcess, a shell interpreter, arbitrary arguments, elevation, or an OS service. The browser profile owns the PWA's IndexedDB data.

## Runtime and security boundary

- The product is a browser PWA running in host user space.
- It is not a native Duck package, kernel module, system daemon, or compositor service.
- The PWA cannot access host files outside explicit browser file pickers.
- A canonical resolved path must remain inside the DAK root before launch.
- Browser launch is user initiated; the manifest forbids auto-execution.
- Data synchronization, payment transfer, OCR, offline speech recognition and spatial AR are not implied.

## Verification

- Python catalogue test validates the Mora registration and browser-shell iframe route.
- Native Qt catalogue test verifies the fixed path, runtime classification and launchability.
- DAK CI is responsible for compiling and executing the native Qt catalogue tests on its supported build job.
- Product-domain and C11 tests remain in `projects/duck-everyday/tests` and `projects/duck-everyday/native`.
