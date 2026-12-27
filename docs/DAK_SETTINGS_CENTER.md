# DAK unified Settings Center

**Status:** integrated in the canonical browser Mora shell and native Qt Mora catalogue as a profile-aware settings workspace.  
**Entry point:** open **Настройки** from the system catalogue or the top system bar. **Control** remains the compact workspace/power shortcut.

## Coverage

The Settings Center is organized around the 13 domains from the supplied DAK settings specification. Folder controls live under **Storage and backups**; pointer and mouse controls live under **Input and peripherals**:

1. System and performance
2. Power, energy and thermal behavior
3. Displays and graphics
4. Sound, multimedia and cameras
5. Input and peripherals
6. Network and remote access
7. Storage and backups
8. Accounts and workspaces
9. Security and identity
10. Privacy and permissions
11. Personalization and notifications
12. Accessibility
13. Applications, updates and languages

Each parameter has a stable ID, description, input type, default, scope, impact note and maturity/source label. Search matches names, IDs, descriptions, keywords, scope labels and units. Workload profiles are stored independently (Home, Work, Development, Audio, Games, Travel, Presentation).

## Scope precedence

The native C11 settings contract in `foundation/settings_contract.h` defines the precedence:

`Policy / Managed > System / Machine > User / Session > App / Profile`.

A present-but-invalid higher-priority candidate fails closed rather than silently falling back to a lower scope. Duplicate scopes and unknown scope values are rejected.

## Persistence and safety

The browser Mora Settings Center stores its versioned document under `dak.settings-center.v1` in the current browser profile, with a 256 KiB document cap, 12-profile cap, 20-snapshot cap and 100-event cap. Changes are drafted first; Apply validates and persists them. Cancel, per-domain reset, profile reset, JSON import/export and a profile snapshot history are provided. Rollback is a preview until the user applies it.

The native Qt Mora app exposes the same 13-domain concept through `SettingsCenterDialog` (`mora/native/settings_center.cpp`) and opens it from the application catalogue. Native user-profile values are persisted through `QSettings`; JSON import/export is capped at 256 KiB and changes stay in a draft until Apply. Its native UI calls the shared C11 scope resolver for source arbitration. Neither browser nor Qt implementation writes privileged host settings yet.

Folder preferences include compact/list versus details view, sort field and direction, and hidden-file visibility. The native Mora Files workbench reads these values from the active QSettings profile when it refreshes the folder inventory. It remains a read-only inventory/inspection workbench; it does not delete, move or grant access to files.

Mouse preferences include pointer speed, acceleration profile, primary button, wheel speed, double-click interval, cursor size/theme and natural scrolling. The Nexus cursor pack adds 16 named visual presets and 14 cursor roles. Native Qt Mora applies the selected preset and size to all widgets in the Mora process; its Settings Center is connected to the desktop settings button. The browser preview ships the Nexus SVG default pack. This does not change the host pointer or other processes: system-wide use still requires a DAK compositor/input provider, a policy boundary and target-specific integration tests.

The documented host/OS setting is not necessarily applied:
- **Works in Mora** means the value is connected to the existing shell preference model (power-profile UI, focus mode, density, reduced motion/transparency, locale, Mora-scoped permission preferences, native file-workbench folder listing preferences, and the native Mora-process cursor theme/size).
- **Saves in profile** means the value is stored as a desired user/workload preference, not enacted on the host; mouse acceleration, global pointer speed, button mapping, wheel speed, double-click timing and OS-wide cursor theme remain in this category until the DAK compositor/input provider exists.
- **Needs native service** means a privileged native provider, policy arbiter, permission flow and target-specific tests are required before changes can be applied.
- **Policy** means the value is fixed and read-only.

No browser control silently changes host networking, firewall, display modes, audio devices, storage layout, encryption, account credentials, kernel scheduler, firmware, hardware power limits or system services. The Mora browser shell cannot represent those privileged operations as completed.

## Verification

- JavaScript settings tests: `node --test tests/settings_center.test.mjs`
- Native scope contract: `cmake -S . -B build/settings-center -DBUILD_TESTING=ON`, `cmake --build build/settings-center --target dak_settings_contract_tests`, `ctest --test-dir build/settings-center --output-on-failure -R dak-settings-scope-contract`
- Full project checks remain platform/dependency dependent; browser reference and C contract tests do not prove kernel boot, privileged operation or hardware integration.


## Portable profile interchange

Both Mora frontends exchange a portable single-profile JSON document with schema `dak.settings-center.profile.v1`. Browser Mora also exports its complete versioned workspace document (`dak.settings-center.v1`); native Qt can import that full export by selecting its active profile and retaining the settings it understands. Native-only exports can be merged into a browser profile; unknown fields are skipped, while invalid known values are rejected. Enum values for power mode, locale and density are migrated between the two UI representations.

## Nexus cursor asset pack v2

- Pack manifest: `assets/cursors/nexus/cursor-pack.v1.json`.
- Presets: Nexus, Noir, VHS, Dipset, Matrix, Neon, Philly, Soviet, Elbrus, Minimal, Cinema, Kung-Fu, Grime, Drill, Ukraine and DAK Gold.
- SVG reference roles: 14 assets under `assets/cursors/nexus/svg/`; native Qt cursors are rendered from the same role/palette contract so presets recolor without duplicating raster files.
- Native application: `mora/native/cursor_theme.cpp` maps Qt cursor roles to themed pixmaps and applies them to widgets in the Mora process. The Settings Center applies the selected theme/size after a successful profile save.
- Browser Mora: `desktop/mora-cursor-pack.css` emits standard CSS cursor roles, allowing the active host Xcursor/Wayland cursor-shape-v1 provider to render the selected DAK theme instead of hardcoding the Nexus preview SVG.
- Verification: `dak-mora-cursor-theme` checks 16 presets across 14 Qt roles with hotspot bounds under the offscreen Qt platform; `node --test tests/settings_center.test.mjs` checks the 16-option profile catalog.

The current native desktop target is a host-native Mora application. Its cursor application is process-scoped and must not be described as a global DAK operating-system cursor service. The future compositor/input-provider integration should consume the versioned manifest and reuse the same preset IDs.


## System cursor provider

The DAK Nexus cursor selection is stored in the Mora user profile and mirrored
to `~/.config/dak/cursor.conf` for the shared desktop cursor provider. The
native X11 Mora window manager reloads the profile through a user-owned SIGHUP
signal and updates its root/frame/client default cursor. Xcursor theme and
size are also set in the systemd user-manager environment and in
`~/.config/dak/cursor.env` for later-launched X11 applications.

The wlroots preview consumes the same theme IDs and role mapping through
`cursor-shape-v1` for applications requesting standard cursor shapes.
Applications that explicitly provide their own custom cursor surfaces remain
in control of those surfaces; this is an intentional client ownership boundary.
