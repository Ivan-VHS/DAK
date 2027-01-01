# DAK experience shells — Mora desktop and Lanthem mobile

**Status:** unified experience contract v1  
**Date:** 2027-01-01  
**Desktop product:** DAK  
**Desktop shell:** Mora  
**Mobile product:** DAK Anthem  
**Mobile shell:** Lanthem  
**Scope:** shell UX, design system, shared contracts, native-host integration and verification boundaries.

## 1. Product decision

DAK and DAK Anthem remain two distinct operating-system products. Their user experiences share one visual language and a small set of versioned, platform-neutral contracts, but they do not become one identical interface.

- **Mora** is the native desktop shell and everyday workspace for DAK workstations.
- **Lanthem** is the touch-first mobile shell and adaptive workspace for DAK Anthem phones, tablets, foldables and supported specialist handhelds.
- **DAK** owns the operating systems, shell implementations, native services, platform integration and release evidence. Reaper remains a language/toolchain and policy implementation technology; it does not own either product.

The same brand, application metadata and preference vocabulary may cross the boundary. Kernel, compositor, window manager, display/input stack, device ABI, power model and privileged services remain platform-owned.

## 2. Shared experience foundation

The shared foundation is a contract layer, not a shared desktop/mobile renderer.

| Shared contract | Responsibility | Platform-specific implementation |
|---|---|---|
| Product and shell identity | Stable IDs, display names, shell version and surface kind | Mora desktop identity; Lanthem mobile identity |
| Design tokens | Black/white/yellow brand, neutral surfaces, semantic roles, typography and spacing | Qt/QSS, desktop CSS, Android Compose and Lanthem CSS adapters |
| Application metadata | Stable app IDs, categories, compatibility and maturity state | Native process launch on DAK; Android package/deep-link lifecycle on DAK Anthem |
| User preferences | Theme, text scale, contrast, motion, pinned apps and workspace choices | Desktop settings store vs mobile app-private/platform-backed store |
| Notifications | Event identity, source, timestamp, grouping, urgency and user actions | Desktop notification center vs mobile shade/system notification provider |
| Capability and trust labels | Explain what an action requires and whether a provider is connected | DAK process/session capabilities vs DAK Anthem permissions/AppOps/SELinux |
| Provider evidence | Value, unit, source, sample time, freshness and unavailable state | Host telemetry vs mobile system services and hardware providers |
| Accessibility | Keyboard/focus semantics, screen reader names, contrast, motion and scalable text | Desktop pointer/keyboard semantics vs touch, posture, stylus and mobile assistive APIs |

A positive UI-policy decision does not create a capability, launch a process, change hardware or prove that a native provider exists. A missing or stale provider remains visibly unavailable; demo values must never be presented as live device telemetry.

### Brand contract

The canonical brand palette is deliberately restrained:

| Token | Value | Use |
|---|---|---|
| Black | \`#080808\` | Chassis, primary dark canvas and structural surfaces |
| White | \`#FFFFFF\` | Primary content, high-contrast foreground and inverse text |
| Signal yellow | \`#FFE600\` | Focus, selection, primary action and DAK identity |
| Neutral greys | \`#111111\`–\`#A6A6A6\` | Surface hierarchy, dividers and secondary text |

Dark and light modes invert the neutral surfaces while preserving the yellow signal. NXE Noir, NXE White and other visual explorations are profiles of the same system, not separate brands. No additional cyan, red, violet or green accent palette is introduced as decoration. State meaning must also use labels, icons and shape, not colour alone.

## 2.1 Consolidated source material

The consolidation draws from three layers of prior work:

- The Library prototype **DAK_Mobile_Mora_Rev02.html** contributes the desktop app/window interaction grammar, workspace state and bounded local actions. Its phone-sized frame is not treated as the final Lanthem layout.
- **DAK-demo-2026-v3.html** contributes the mobile screen history/back-stack, search, adaptive navigation and compact home/workspace ideas. These are translated into Lanthem's touch-first phone and tablet surfaces.
- The 15 desktop concept boards contribute visual profiles and workspace presets (Mora Core/Classic, NXE Noir/White, Work Studio, Creative Studio, GameZone, WorkSpace, Study & Life, Home & Family and Accessibility); they do not create 15 competing shell architectures.
- Repository baselines remain the technical authority: `DAK_MORA_SHELL_CONSOLIDATED_V1.md`, `DAK_ANTHEM_MOBILE_OS_V1.md`, `UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md` and `DAK_CROSS_PLATFORM_SHELL_POLICY_V1.md`. Where an older concept conflicts with these platform boundaries or the new shared contract, the newer contract wins.

## 3. Mora — DAK desktop shell

### 3.1 Canonical composition

Mora uses one stable desktop composition:

1. **Top system bar:** DAK/Mora identity, current workspace, global command/search, notifications, quick settings, session and clock.
2. **Left application rail:** pinned and recent apps, with an expandable labelled launcher and categories.
3. **Central workspace:** the primary canvas for windows, task context, pinned tools and recent work.
4. **Right Orbit rail:** compact Context, Focus and System Summary surfaces. System Summary only displays readings published by a known provider with timestamp and freshness.
5. **Bottom dock/taskbar:** pinned apps, active/minimized windows and system actions, with clear running, attention and progress states.

The central workspace remains visually dominant. The Orbit rail and dock must not cover window controls or essential content.

### 3.2 Desktop behavior

- Support open, focus, move, resize, minimize, maximize/restore, close, snap/tile, grouping and recovery.
- Keep workspace and context distinct. A workspace changes window arrangement; a context changes relevant apps and task streams. Neither grants privileges.
- Keep global search/command palette, with \`Ctrl+K\` as the primary keyboard entry point. Commands are typed, validated and allowlisted; arbitrary shell text is never executed.
- Preserve stable app IDs and manifests. The shell shows implementation maturity and platform availability before launch.
- Support keyboard, pointer, touch on convertible devices, screen scaling, multiple displays, focus restoration and reduced motion.
- The Qt host shell and browser preview are development/qualification surfaces. They are not evidence of a kernel-launched Mora session.

### 3.3 Consolidating the 15 desktop concepts

The 15 concept boards are treated as a design exploration set. They feed a single Mora shell through presets and workspace layouts rather than becoming 15 independent shells:

| Concept family | Mora destination |
|---|---|
| Mora Classic / Mora Core | Default, balanced everyday workspace |
| NXE Noir | Dark, reduced-noise performance profile |
| NXE White | Light, high-readability profile |
| Work Studio / WorkFlow Pro / Studio Pro | Development and project workspace |
| Creative Studio / Creator Studio | Visual creation workspace; audio/DSP execution remains owned by VentuSample |
| Game Mode / GameZone | Illidia and the game-runtime/compatibility surfaces |
| WorkSpace | Tasks, calendar, files and project overview |
| Study & Life | Reading, notes, learning and planning layout |
| Home & Family | Simplified everyday and shared-device layout |
| Accessibility | Larger text, high contrast, reduced motion and simplified navigation |
| Spatial / cinematic / neon explorations | Optional wallpaper/material presets, never additional shell architectures |

A profile changes presentation and workspace arrangement; it does not duplicate app registries or claim that a planned service exists.

## 4. Lanthem — DAK Anthem mobile shell

Lanthem is a mobile operating-system shell, not a music player, media hub or compressed Mora desktop. The product name remains **DAK Anthem**; **Lanthem** names its shell and mobile workspace.

### 4.1 Phone experience

The phone layout is built around reachability and continuity:

- **Status and lock surface:** time, verified device indicators, unlock and setup/recovery entry points.
- **Home / Today:** concise system state, widgets, pinned apps, recent activity and personal context.
- **App launcher:** searchable, category-aware application library with install, compatibility and maturity states.
- **Quick Control Center:** only connected radio, display, sound, privacy and power providers are actionable.
- **Notification shade:** grouped events, actions, quiet modes and per-app controls.
- **Task switcher and navigation stack:** predictable back behavior, focus restoration and lifecycle-safe screen history.
- **Settings and setup:** appearance, accessibility, privacy, connectivity, accounts, security, update and recovery surfaces as providers become available.
- **Persistent bottom navigation/dock:** the most common destinations, with safe-area-aware gesture and system navigation.

The earlier mobile prototypes contribute the useful patterns: safe-area handling, a clear screen history/back stack, quick search, readable 14–16sp content, local preference persistence and no horizontal page overflow. Their desktop-style free-floating windows are not copied onto a phone.

### 4.2 Adaptive device classes

| Device class | Lanthem adaptation |
|---|---|
| Phone | One-column touch-first home, bottom navigation, reachability and one-hand mode |
| Tablet | Two-pane/multi-column workspace, persistent app rail or dock, keyboard and stylus support |
| Foldable | Separate outer/inner display profiles, posture-aware reflow and continuity across fold/unfold |
| Rugged/specialist handheld | Large controls, physical-key mappings and verified scanner/accessory adapters where present |
| Docked/mobile PC | Keyboard/pointer navigation, external display and expanded workspace where the platform provider supports them |

A small phone screen is never stretched into a desktop grid. Layout decisions use available size, density, orientation, safe areas, posture and input capabilities.

### 4.3 Mobile interaction and accessibility

- Use a **48dp** minimum target for primary touch controls, with spacing that prevents accidental activation.
- Use 14–16sp as the default mobile reading range; text scaling must not clip controls or remove essential actions.
- Respect safe-area insets, system gestures, display cutouts, keyboard visibility and orientation changes.
- Keep navigation stacks bounded and recoverable; back closes the current surface before leaving the workspace.
- Support screen readers, meaningful labels, keyboard/stylus navigation on larger devices, high contrast, reduced motion and one-hand reachability.
- Prevent horizontal overflow at 320px and above; content scrolls within its own surface rather than moving the entire screen sideways.
- Unknown battery, thermal, radio, network, location and sensor values remain unknown. A preview must say that a provider is unavailable rather than inventing a value.

## 5. Application ecosystem and ownership

Mora and Lanthem discover applications through the existing canonical catalogue and versioned adapter contracts. They must not create competing catalogues or embed copies of other projects' domain engines.

- Keep \`mora/apps.json\` as the first-party application registry until a reviewed migration says otherwise.
- Keep mobile compatibility and repository adapter status in \`src/mobile-dak/contracts/repository-adapters.v1.json\`.
- Launch only known, allowlisted targets through the trusted native host or the platform's package/deep-link API.
- A catalogue card is not proof that an application is installed, native, supported or release-ready.
- The shell owns navigation and system surfaces; application repositories own their app-specific domain logic.
- Audio/DSP implementation remains exclusively in VentuSample. Mora and Lanthem may discover or route to it, but do not embed a second audio engine.

## 6. Canonical implementation map

| Area | Canonical responsibility |
|---|---|
| \`src/desktop-native/\` | Native Qt Mora host shell and desktop qualification |
| \`src/desktop/\` and \`mora/\` | Browser reference experience, wallpapers and first-party app catalogue |
| \`config/foundation/\` and \`config/policy/specs/ui/\` | Versioned desktop, window, input, theme and cross-platform policy contracts |
| \`src/mobile-dak/index.html\`, \`shell-core.rpr\`, \`shell-ux.rpr\` | Lanthem PWA/reference shell and bounded local state/interaction policy |
| \`src/mobile-dak/android/\` | Android/Compose Lanthem companion surface and JNI adapters |
| \`src/mobile-dak/native/\` and \`src/mobile-os/native/\` | Mobile/portable C11 components and native contracts |
| \`src/mobile/\` | DAK Anthem visual concepts, shell assets and mobile tokens |
| \`docs/\` and \`design-system/\` | Product decisions, experience contracts and machine-readable design tokens |

The active DAK desktop kernel path and DAK Anthem platform/runtime remain separate. Shared experience policy does not make their kernels, device ABIs, compositors or drivers interchangeable.

## 7. Implementation truth and release gates

| Surface | Present baseline | Still required for the full product claim |
|---|---|---|
| Mora native host | Qt shell, app catalogue, workspace/window surfaces, theme and host smoke-test paths | Kernel-owned display/input/compositor providers, DABI64-launched session, service lifecycle and target hardware qualification |
| Mora browser preview | Reference UX and local interactions | Never treated as a native OS session |
| Lanthem PWA | Touch-first reference shell, app catalogue, local preferences, quick controls and notification/navigation UX | Remains a preview; it cannot own privileged mobile OS behavior |
| Lanthem Android companion | Compose/JNI surface and bounded native adapters | Platform service integration, release signing, device lifecycle qualification and incorporation into a real system image |
| DAK Anthem OS | Product/runtime contracts and platform integration work | Exact supported device, verified boot chain, BSP/HAL, recovery, OTA and physical-device qualification |

The first practical DAK Anthem route remains an ARM64 AOSP-compatible platform with Linux GKI and the selected device's vendor interfaces. The target phone is not selected; no generic firmware, device tree or flash operation is implied. Experimental Linux-native Anthem work remains a separately qualified track, not a substitute for the AOSP/GKI baseline.

Advance each capability only through **specified → implemented → tested → integrated → release-verified**. A UI preview, catalogue entry, host-only test or source file cannot skip a stage.

## 8. Delivery sequence

### E0 — identity and consolidation
- Freeze the two shell identities and their ownership boundaries.
- Publish the shared token/manifest contract.
- Map existing concepts to Mora profiles and Lanthem form-factor layouts.
- Remove stale product branding from active shell surfaces while retaining compatibility IDs and legacy launch aliases where external scripts may depend on them.

### E1 — shared contract and visual parity
- Validate shell manifest, stable IDs, palette, spacing, typography and status/evidence semantics.
- Apply the shared brand contract to Qt, desktop web, Lanthem PWA and Android Compose.
- Keep dark/light/high-contrast and reduced-motion behavior consistent without forcing the same layout on all devices.

### E2 — functional Mora and Lanthem surfaces
- Mora: launcher/search, workspaces, windows, dock, Orbit, notification center, quick settings and accessibility.
- Lanthem: home, app library, quick controls, notification shade, back stack, task switcher, settings, one-hand mode and adaptive tablet/foldable layouts.
- Every control has a real provider, a safe local-only action or a clear unavailable state.

### E3 — native integration
- Mora: connect trusted window/session and process providers behind the DAK native host contracts.
- Lanthem: connect Android/platform services through scoped adapters and permissions.
- Validate denied, unavailable, offline, empty, stale, error and recovery states.

### E4 — OS session and release qualification
- Mora is complete as a DAK OS shell only when launched by the DAK kernel session with real compositor/input/process authority.
- Lanthem is complete as a DAK Anthem system shell only when its platform image, service permissions, update/recovery and supported device profile are verified.
- Produce reproducible build artifacts, automated tests, provenance, signed release metadata and hardware qualification evidence.

## 9. Acceptance criteria

1. The machine-readable contract contains distinct product and shell IDs: \`dak/mora\` and \`dak-anthem/lanthem\`.
2. Both shells use the same black/white/yellow brand tokens, while their composition and interaction models remain desktop- and mobile-native.
3. The Lanthem entry page identifies the shell as Lanthem and the OS as DAK Anthem; the Android companion uses the same identity.
4. Mora identifies itself as Mora for DAK Desktop; legacy command-line/session aliases remain compatible until their separate migration is tested.
5. No shell presents invented telemetry, arbitrary command execution, unverified app launch or unimplemented privileged controls as working system behavior.
6. The Lanthem contract test checks identity, palette, mobile targets, safe areas, reduced motion and the preview/native boundary.
7. Native Qt, Android/Compose, kernel session and physical-device release gates remain separate and report their own evidence.

This document consolidates the shell experience. It does not claim that either operating system is production-complete.
