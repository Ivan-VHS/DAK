# Duck System App Suite for Mora

Version: 1.0.0
Status: integrated user-space implementation
Visual language: Duck black / white / yellow; green diagnostics; red emergency recovery.

## Included applications

| App ID | Application | Mora implementation | Native Qt host |
|---|---|---|---|
| settings | Настройки | Existing 13-domain Settings Center and profile import/export | Existing native preference dialog |
| general-settings | Общие настройки | Host-visible platform, CPU hint, memory estimate and display summary | QSysInfo and root-volume overview |
| accounts | Пользовательские логины | Local Mora profile creation, switching and deletion | Local profile list in QSettings |
| rescue-scan | Duck Rescue Scan | Read-only checks of Mora app manifest, wallpaper manifest and local preference storage | Read-only package file presence and host volume status |
| emergency | Duck Emergency | Mora appearance safe mode, validated JSON export/import and shell reload | Appearance safe-mode preferences and atomic JSON backup export |
| live-wallpapers | Динамические обои | Picker and immediate application of 13 original SVG wallpapers | Wallpaper choice saved as a native host preference |
| personalization | Персонализация | Dark/light theme, scale, density, reduced motion and contrast | Theme, scale and accessibility preferences saved to QSettings |

## Mora integration

- ecosystem/mora/duck-system-apps.js owns the six new browser panels and their local behavior.
- ecosystem/mora/duck-system-apps.css provides the visual system and responsive layouts.
- ecosystem/mora/app.js registers app definitions, resolves their markup, initializes controls and disposes panel state.
- ecosystem/mora/index.html exposes all six applications in the Mora system-app launcher.
- mora/apps.json declares stable application identities and capability boundaries.
- The existing 13-domain settings application remains the canonical Settings Center; general-settings is a lightweight system overview, not a duplicate settings registry.

## State and storage

Browser Mora stores this suite's state under duckos.mora.system-suite.v1. The document is versioned and validated before acceptance. Profile count is capped at 12, profile names at 48 characters, and roles are restricted to the local labels owner, standard and profile-admin.

The recovery export uses duckos.mora.recovery.v1. It contains only wallpaper and appearance preferences. It excludes profile names, user documents, browser credentials and arbitrary localStorage keys. Imports are size-bounded, schema-validated and confirmed before application.

The wallpaper picker uses only the original local SVG files described in desktop/wallpapers/wallpapers.v1.json. No external images, network wallpaper providers or remote font resources are used.

## Native Qt host integration

desktop-native/src/application_services.cpp maps the new stable IDs to the duck-system-panel host action. desktop-native/src/native_apps.cpp implements the Qt panels, and native_apps.hpp declares the entry point. The application-catalog test verifies that all IDs resolve to native routes.

Native profile labels are stored in the user's QSettings namespace. They are not OS login accounts and do not change PAM, Windows logon, account databases, authentication or privilege boundaries. Wallpaper selection and theme preferences are persisted; a compositor/theme provider must consume those preferences for system-wide native rendering.

## Safety and capability boundaries

These panels do not edit partitions, format disks, remove Windows or modify user files; rewrite a bootloader; repair kernel files; install drivers; restart privileged services; change hardware power state; create OS users, passwords or credentials; or claim animated GPU wallpaper playback where no wallpaper engine is connected.

Duck Rescue Scan is intentionally read-only. It checks only the Mora manifests, suite preference document and browser storage availability. A damaged suite preference document can be reset after explicit confirmation; no other files are modified.

Duck Emergency is a Mora profile recovery workspace, not a bootable offline recovery environment. A future native Diagnostics Service, OS account provider, wallpaper compositor provider and boot recovery service can extend these UI contracts without changing app IDs.

## Verification

Run browser contract tests with: npm test

The new test checks app registration, bounded state validation, safe wallpaper IDs and capability-boundary messaging. The native catalog test checks that the six new app IDs and the existing Settings Center map to native actions.

A green CI build is still required to confirm the C++ Qt host compiles on the repository's configured toolchains. No ISO build, kernel integration or privileged host-repair test is claimed by this change.