# Lanthem — DAK Anthem mobile shell v1

**Mobile OS:** DAK Anthem  
**Shell/home experience:** Lanthem  
**Native application surface:** Android Compose/JNI under `src/mobile-dak/android/`  
**PWA reference:** `src/mobile-dak/blackline.html` and `src/mobile-dak/index.html`  
**Status:** mobile shell architecture and first implementation slice. Neither PWA nor companion APK is a mobile OS image.

## 1. Product identity

DAK Anthem is the mobile operating system. **Lanthem** is its home screen, launcher and system-navigation shell. It must never be described as a music player, desktop launcher or separate operating system.

Lanthem has its own phone/tablet/foldable composition. Mora remains the desktop shell. Shared concepts are adapted, not copied.

## 2. Main surfaces

### Lock / wake
- Large readable clock and date, device-authentication handoff, privacy-aware notification preview and quick camera/emergency routes where platform policy permits.
- Respect safe areas, cutouts, display posture and always-on display power budgets.
- A browser preview may show a visual welcome screen only; it cannot claim to be the secure Android or DAK Anthem lock screen.

### Home / Today
- User greeting and date/time.
- One glanceable stack: next event/task, calendar, weather and device status only when their providers are connected.
- Pinned app grid with user-managed folders/favorites.
- Recent apps, recent local files and contextual actions.
- Dock for the user's most-used apps.
- Optional widgets with explicit size, refresh, privacy and battery budgets.

### Launcher
- Search-first application catalog with favorites, categories and recent apps.
- Clear installed / available / preview / unsupported / permission-required status.
- App details expose permissions and data behavior before first use.
- Grid columns adapt to screen width, density and accessibility scale.

### Universal search
- Searches app names, settings destinations, local files and approved action providers.
- Results show their source and whether they are local, stale, unavailable or provider-backed.
- No arbitrary shell command execution or hidden remote inference.

### Notification shade
- Grouped, chronological notifications with per-app controls and explicit read state.
- Quiet/focus profiles, clear-all confirmation and notification history limits.
- Actions route to the owning app/service, not to untrusted manifest strings.

### Quick Control Center
- Reachable from the top edge and mirrored by a visible button/gesture alternative.
- User controls for Wi-Fi, Bluetooth, mobile data, airplane mode, brightness, sound, privacy, battery saver and screen rotation only when backed by a real system provider.
- Unsupported controls are disabled with an explanation; the PWA may show local preview toggles only with a visible Preview label.

### Task switcher / multitasking
- Recent apps, app lifecycle state, split-screen and floating windows where the device supports them.
- Foldable continuity preserves the current task when moving between cover and inner display.
- Tablet layout can show multiple app surfaces; phone layout remains a focused single-column task flow.

### Settings / Setup / Recovery
- Device, display, input, personalization, connectivity, privacy, security, apps, notifications, battery, accessibility, updates and recovery.
- Permissions are understandable, revocable and least-privilege.
- Setup and recovery flows remain separate from the ordinary home surface.

## 3. Device classes and layout rules

| Device | Lanthem composition |
|---|---|
| Phone | One-column Today feed, 4–5-column app grid where scale permits, bottom-reachable dock/actions, one-hand reach mode |
| Large phone | Wider widget cards and adaptive launcher columns; no desktop window chrome |
| Tablet | Two/three-column home and launcher, optional persistent side rail, split-screen, keyboard and stylus support |
| Foldable cover display | Phone layout with its own density and safe-area profile |
| Foldable inner display | Tablet layout; folding preserves app/task identity and scroll position |
| Rugged handheld | Large targets, hardware-key navigation, glove mode/accessory profile where supported |
| External display/mobile PC | Optional productivity stage with pointer/keyboard, still governed by Anthem services and permissions; never reuse Mora's kernel ABI or compositor by implication |

Layout adapts to available width, height, density, orientation, safe areas, posture and input capabilities. A phone screen must not simply stretch across a tablet.

## 4. Navigation and gestures

- Bottom dock is the always-visible primary route on compact phones.
- Pull down from top: notifications; a second pull or an adjacent handle: Quick Control Center.
- Swipe up: Home/launcher; swipe up and hold: task switcher.
- Back always has a visible/accessible alternative and a predictable history.
- Long-press reveals a context menu, but every long-press action also exists in a button/menu path.
- One-hand mode moves actionable content into the lower reachable zone without hiding essential labels.
- Gesture conflicts with app content must be resolved by explicit priority and edge-safe zones.

Gestures are progressive enhancement. Keyboard, switch access, accessibility actions and on-screen buttons remain available.

## 5. Visual profiles

Default direction: **Lanthem Signal** — DAK graphite/black surfaces, readable white text and restrained signal-yellow actions. This ties the shell to DAK without turning every surface into a desktop panel.

Preserve mobile alternatives:
- **BLACKLINE:** industrial instrument-panel density, square framing, chalk-white text and semantic red/olive/amber cues;
- **Sapphire / White:** light, friendly pocket-office profile for reading, study and tablet use;
- **Quiet:** simplified home, fewer widgets and subdued motion;
- **Focus:** only time, selected task and essential apps;
- **Accessibility:** large type, high contrast, larger hit targets and simplified navigation.

Profile changes do not alter app permissions, device services or security policy. No wallpaper, motion or glass effect may make the home controls harder to read.

## 6. Shared components and local ownership

Lanthem may consume versioned application manifests, semantic status values, localization, notification records, theme roles, preference fields and authenticated sync envelopes from the DAK family.

Lanthem owns:
- phone/tablet/foldable geometry;
- touch/gesture navigation and safe-area rules;
- mobile launcher and home widget layout;
- Android activity/task behavior;
- notification and quick-setting presentation;
- mobile power and background policy integration;
- Android-specific accessibility and input adaptation.

Mora owns desktop windows, dock/taskbar, multi-monitor geometry, keyboard-first command routing and desktop sessions. No Lanthem component may import Mora's window manager or reuse desktop-only privilege assumptions.

## 7. Privacy, power and truthful state

- Metrics include provider, timestamp, units and freshness.
- Unknown is not zero; preview values must be labelled.
- PWA cannot control radios, brightness, power plans, cellular or secure lock state.
- Native actions use Android platform APIs or qualified DAK Anthem services through scoped capability contracts.
- Notifications and widgets obey lock-screen privacy settings.
- Widget refresh and background work are budgeted and user-controllable.
- App permissions are revocable; sensitive data is never synchronized by default.
- A service crash, provider loss, offline state or expired capability must have an explicit UI response.

## 8. Implementation anchors and boundaries

Reuse:
- `src/mobile-dak/blackline.html` as the current PWA manifest entry surface;
- `src/mobile-dak/index.html` as the PWA fallback/reference catalog;
- `src/mobile-dak/anthem-theme.css`, `blackline-theme.css`, `shell-ux.css` and `src/mobile/anthem.tokens.css`;
- `src/mobile-dak/android/` Compose/JNI companion and native Continuum adapters;
- `src/mobile-dak/catalog/`, `contracts/`, `bridge/` and `mobile-os/` capability/session contracts.

Keep the Android companion, the AOSP/GKI system image and the experimental Linux-native Anthem track distinct. A PWA/companion build does not prove bootability, kernel ownership, secure radio control or device qualification.

## 9. Verification gates

PWA:
- 320 px to tablet widths; portrait and landscape;
- safe-area insets and browser install/offline behavior;
- keyboard and touch operation;
- theme, high contrast, text scaling and reduced motion;
- no horizontal overflow or clipped actions;
- catalogue search and app details preserve existing app IDs;
- missing services are labelled unavailable.

Android companion:
- Gradle unit tests and debug build;
- emulator plus physical-device smoke on each declared profile;
- app lifecycle, rotation, background/foreground and process recreation;
- screen reader, large text, contrast, touch target and gesture alternatives;
- permission denial/revocation and provider loss;
- power/thermal and offline states.

DAK Anthem OS release:
- exact device profile, boot chain, kernel/GKI, vendor HAL/VINTF, SELinux, verified boot, encryption, recovery and OTA evidence;
- physical hardware qualification;
- separate signed image and release provenance.

PWA and Android companion tests do not certify a mobile OS image.
