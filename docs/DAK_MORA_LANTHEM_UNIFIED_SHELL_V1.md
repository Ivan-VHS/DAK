# DAK family — Mora + Lanthem unified shell architecture v1

**Status:** consolidation and implementation baseline  
**Desktop OS:** DAK  
**Desktop shell:** Mora  
**Mobile OS:** DAK Anthem  
**Mobile shell:** Lanthem  
**Canonical repository:** `Ivan-VHS/DAK`

This document combines the desktop and mobile shell work from the DAK repository, the 15 desktop concepts, earlier Mora/NXE/UTKA designs, the DAK Anthem mobile design archive, and the existing native/preview implementations. It is an implementation contract, not a claim that the complete desktop or mobile operating system is already release-ready.

## 1. Product decision

There are two OS products and two shells:

| Product | Primary devices | Shell | Canonical implementation |
|---|---|---|---|
| DAK | Desktop, workstation, convertible PC | **Mora** | `src/desktop-native/`, `src/mora/`, kernel-owned graphics/session path |
| DAK Anthem | Smartphone, tablet, foldable, rugged handheld, mobile PC | **Lanthem** | `src/mobile-dak/`, `src/mobile-dak/android/`, `src/mobile/`, `mobile-os/` |

Mora and Lanthem are not two skins for one layout. They are platform-native shells with separate composition, navigation, input models, lifecycle, windowing, power behavior, build targets, test targets and release gates.

The products may share:
- versioned application identity and catalog metadata;
- semantic meanings for status, capability, permission and availability;
- user-facing terminology, localization and icon meaning;
- accessibility expectations and quality gates;
- portable settings/preferences where the value has the same meaning;
- authenticated, consent-based cross-device continuity contracts;
- selected portable C11 policy and data contracts.

They must not share by assumption:
- a kernel, process ABI, device ABI or driver implementation;
- a compositor or window manager;
- phone gestures mapped mechanically to desktop shortcuts;
- desktop window geometry applied to a phone;
- power, sensor, radio, telephony or battery authority;
- build, signing, installation, OTA or recovery flows.

DAK desktop continues to target its x86_64 native path. DAK Anthem's first practical device route remains an AOSP-compatible ARM64 platform with Linux GKI and device-specific BSP/Treble HAL integration. The reference phone is not selected; no universal ROM or hardware qualification is implied.

## 2. What was consolidated

### Desktop concept archive

The 15 concepts are retained as design profiles and task patterns, not 15 separate shells:

1. **Mora Classic / Mora Core** — balanced everyday home.
2. **NXE Noir** — quiet dark mode, low distraction.
3. **NXE White** — light, readable work and study.
4. **WorkFlow Pro** — calendar, tasks, files, projects and recent work.
5. **Creative Studio** — media creation and visual workspaces.
6. **GameZone / Illidia** — game library, controllers and game session.
7. **Developer Core / Studio Pro** — Reaper, project tree, terminal and diagnostics.
8. **Media Hub** — photos, video and media library.
9. **Everyday / Home & Family** — familiar, simple access to daily apps.
10. **Focus Zen** — focused work and notification suppression.
11. **Minimal One** — low-resource and low-clutter layout.
12. **Mobile Sync** — continuity with DAK Anthem, not a mobile desktop clone.
13. **Multi-Workspace** — Home, Studio, Play and System contexts.
14. **Accessibility** — large text, high contrast, keyboard and assistive navigation.
15. **Aurora / Future DAK** — optional atmosphere and personalization, subordinate to content.

Mora combines their best interactions into one default home and exposes the rest as optional profiles, contexts or application workspaces. It does not load all panels at once.

### Mora and DAK repository work

The baseline preserves:
- the Qt 6 / C++20 native host shell and its top bar, application rail, central workspace, Orbit context rail and dock;
- the single application catalog and launch broker;
- the Home / Studio / Play / System workspace vocabulary;
- Ctrl+K Command Deck, quick settings, Attention Center, System Atlas and system-state surfaces;
- Workspaces, window state, local session capsules and Chrono Vault recovery boundaries;
- host-native, browser-preview and future kernel-owned session distinctions;
- the kernel-rendered Mora boot scene as a separate milestone, not an interactive desktop claim.

### DAK Anthem and mobile archive

Lanthem consolidates the existing touch-first PWA, BLACKLINE visual system, Sapphire/White workspace, mobile app catalog, Android Compose/JNI companion, mobile contracts, AnthemBus and device-class requirements. The current Android app remains a companion/qualification surface until integrated into a qualified device image. The PWA remains a preview and offline shell.

## 3. Shared shell foundation

The machine-readable contract is `src/design-system/dak-shell-experience.v1.json`; its schema is beside it.

Shared contracts define meaning, not layout:
- application IDs, display names, categories, launchability and maturity;
- capability request/decision states and least-privilege rules;
- notification identity, severity, source, timestamp and read state;
- workspace/context IDs and portable preference fields;
- semantic color roles, focus, target size, spacing and motion limits;
- truthful system-state vocabulary: `unknown`, `unavailable`, `stale`, `pending`, `ready`, `degraded`, `failed`;
- explicit source/provider/time for every live system metric;
- consent, revocation and generation/epoch rules for native services.

The shells consume platform-specific adapters:
- Mora consumes `src/mora/theme.json` and the native Qt theme/layout contracts.
- Lanthem consumes `src/mobile/anthem.tokens.css`, the mobile shell CSS and Android Compose theme adapter.
- Lanthem's Signal/Yellow presentation is an explicit profile over the DAK brand; the BLACKLINE and Sapphire mobile profiles remain available as named mobile profiles. They do not silently recolor Mora.
- The desktop's Signal Modern, Noir, White and warm Editorial directions are profiles over Mora's own design contract. They are not imported into the phone's layout.

## 4. Mora — the DAK desktop shell

Mora is the one desktop/session shell. The default **Mora Everyday** home is calm, familiar and immediately useful:

1. **Top system bar:** DAK/Mora identity, current workspace, global search, notifications, quick settings, session/profile and local date/time.
2. **Left application rail:** Home, Files, Applications, pinned apps and stable system destinations. It can collapse to icon mode.
3. **Central home/workspace:** recent files, pinned applications, calendar, tasks and the current task surface. The content stays dominant.
4. **Right Orbit rail:** contextual items such as selected workspace, next task, calendar summary and provider-backed device/session state. It can be hidden without losing content.
5. **Bottom dock/taskbar:** pinned, active and minimized apps, workspace switcher and explicit running/attention states.

Primary workspaces:
- `home` — all everyday applications and recent work;
- `studio` — productivity, development and creative work;
- `play` — Illidia and game-related entries;
- `system` — settings, devices, security and maintenance.

Required shell behaviors:
- native top-level windows with focus, stacking, move/resize, minimize, maximize, close and modal rules;
- snap/tile/stack layouts with minimum-size and display-bound checks;
- Ctrl+K Command Deck, keyboard equivalents for every major action, and visible focus restoration;
- multi-monitor, DPI and scale handling; narrow windows reflow instead of clipping;
- per-user, atomic session and preference persistence with safe migration and recovery;
- truthful unavailable states for missing compositor, input, device or telemetry providers;
- no arbitrary command execution from the UI or app manifests.

Implementation and delivery are specified in [Mora Everyday Desktop v1](MORA_EVERYDAY_DESKTOP_V1.md). The native Qt host must remain separate from the DAK kernel-owned compositor/session until the end-to-end boot-to-user-session path is demonstrated.

## 5. Lanthem — the DAK Anthem mobile shell

Lanthem is the mobile home and system-navigation shell for DAK Anthem. Its information architecture is touch-first:

1. **Lock / wake surface:** time, date, user state, safe-area aware notifications and device-authentication handoff. PWA previews must not pretend to be a secure OS lock screen.
2. **Home / Today:** glanceable widgets, pinned apps, next event/task, recent activity and a calm visual canvas.
3. **App launcher:** searchable app grid, categories, favorites and app permission/install status.
4. **Universal search:** apps, settings, documents and supported actions; results reveal whether they are local, provider-backed or unavailable.
5. **Notification shade:** grouped notifications, quick actions, read state and quiet/focus modes.
6. **Quick Control Center:** network/radio, brightness, sound, privacy, connectivity and power controls only when the Android/native system provider owns the operation. Preview controls are labelled as local UI state.
7. **Task switcher / multitasking:** recent apps, split-screen, floating windows where supported and fold/unfold continuity.
8. **Settings / Setup / Recovery:** device, display, input, privacy, security, network, battery, accessibility, updates and recovery entry points.

Device adaptation:
- phone: one-hand reach, bottom-reachable primary actions, compact widget stack and vertical navigation;
- tablet: adaptive two/three-column home, split-screen and keyboard/stylus access;
- foldable: posture-aware outer/inner display transitions and continuity;
- rugged handheld: large targets, hardware keys and accessory modules when supported;
- mobile PC/external display: desktop-like productivity mode without reusing Mora's kernel or ABI.

The Android Compose adapter is the native application-development surface; the PWA is the browser reference. Neither is an OS lock screen, ROM, privileged system UI or firmware image. True system integration requires Android platform/system-app privileges or the qualified DAK Anthem device image.

Implementation and delivery are specified in [Lanthem Mobile Shell v1](LANTHEM_MOBILE_SHELL_V1.md).

## 6. Visual language

The unified identity is recognizable but not visually identical:
- DAK brand mark and signal-yellow accent;
- legible white/near-white content on graphite or clear light surfaces;
- clean geometry, restrained elevation and low background noise;
- expressive scenic wallpaper is optional and stays behind readable controls;
- warm Editorial surfaces are available as a named Mora profile;
- BLACKLINE and Sapphire/White remain named Anthem profiles;
- no remote fonts, remote images or network-dependent first paint;
- reduced-motion and high-contrast modes are first-class settings.

Use color as a second cue, never the only cue. Normal text contrast target is at least 4.5:1; interactive targets are at least 44 logical px, with 48 dp preferred for touch-heavy Lanthem controls. Motion must respect OS settings. High-contrast/reduced-motion modes take precedence over visual effects.

## 7. Trust, privacy and system truth

- UI state is not system authority.
- A catalogue card does not prove that an app is installed, launchable or privileged.
- A host preview is not a DAK kernel session.
- A PWA or Android companion is not a DAK Anthem ROM.
- Every metric carries provider/source, timestamp and freshness; missing data is `unknown` or `unavailable`, never synthetic zero.
- All system-changing actions go through the owning native service and capability broker.
- Destructive actions need scope, preview, user confirmation, audit record and a recovery/rollback path where possible.
- Cross-device sync is opt-in, encrypted/authenticated, bounded and conflict-aware. It does not sync secrets, capability tokens, driver state or machine-specific kernel configuration.

## 8. Canonical source map

| Responsibility | Canonical path |
|---|---|
| Unified shell contract | `src/design-system/dak-shell-experience.v1.json` |
| Mora visual palette | `src/mora/theme.json` |
| Mora native host | `src/desktop-native/` |
| Mora browser/reference shell | `src/mora/` and existing desktop preview surfaces |
| Mora kernel-rendered boot scene | `src/kernel/graphics/mora_kernel_shell.c` |
| Lanthem PWA entry | `src/mobile-dak/blackline.html` (manifest start URL) |
| Lanthem PWA fallback/catalog shell | `src/mobile-dak/index.html` |
| Lanthem mobile styling | `src/mobile-dak/lanthem.css` plus existing mobile tokens |
| Anthem mobile design tokens | `src/mobile/anthem.tokens.css` |
| Android Compose companion | `src/mobile-dak/android/` |
| Mobile platform and core contracts | `mobile-os/` and the existing `mobile-dak/native/` adapter |
| Cross-device protocol | existing versioned mobile/session and AnthemBus contracts |

Do not create a second app catalogue, a second desktop shell, a second mobile kernel, or a second capability authority. Extend the canonical owner through versioned adapters and tests.

## 9. Delivery sequence

### S0 — consolidation and identity
- Add the shared shell contract and schema.
- Publish the Mora and Lanthem experience specifications.
- Align PWA and Android visible shell identity to Lanthem while preserving DAK Anthem as the OS identity.
- Keep existing app IDs, session stores and provider boundaries.

### S1 — working host shells
- Mora: unify the Qt native home, application catalog, workspaces, command deck, quick panel, attention center and window/session inspector under one default home.
- Lanthem: unify the Android Compose companion and PWA home, launcher, local preferences, app catalog and control surfaces; add phone/tablet/foldable layout profiles.
- Add accessibility, layout and theme conformance tests for both adapters.

### S2 — native platform integration
- Mora: compositor-managed surfaces, input routing, focus/window authority, process broker and DABI64 launch from the DAK user session.
- Lanthem: Android system-service adapters, permission/AppOps integration, platform signing and device-profile qualification.
- Keep x86_64 DAK and ARM64/AOSP Anthem build/release paths independent.

### S3 — continuity and release
- Implement consent-based profile/notification/task continuity with versioned schemas and conflict handling.
- Verify offline, reconnect, stale provider, permission-denied and recovery flows.
- Require host build, device build, automated UI tests and exact target evidence for every release claim.

## 10. Definition of done

- One canonical Mora desktop shell and one canonical Lanthem mobile shell.
- No duplicate catalogues, preference stores or privilege brokers.
- All 15 concept directions are represented as reusable profiles, workspaces or task-oriented surfaces.
- Mora remains usable with keyboard and mouse at multiple screen sizes and DPIs.
- Lanthem remains usable at phone/tablet sizes, in portrait/landscape and across foldable postures.
- Touch, keyboard, stylus and assistive inputs have explicit contracts where supported.
- No essential action disappears at large text scale or high contrast.
- Unknown and unsupported states remain visible and actionable.
- Native/preview/ROM/kernel maturity is labelled accurately.
- CI verifies schemas, assets, shell contracts, platform build and accessibility/layout smoke tests.

## 11. Evidence and current maturity

The existing DAK source tree contains a Qt native Mora host, browser/reference shells, a freestanding Mora boot scene, a mobile PWA, Android Compose/JNI companion source, shared mobile C11 adapters and multiple visual/interaction contracts. These are useful implementation foundations. They do not by themselves prove a kernel-launched interactive DAK desktop or a bootable, device-qualified DAK Anthem image.

Promote each capability only through: **specified → implemented → tested → integrated → release-verified**.
