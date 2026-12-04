# AETHER-WIN03 — Spectre-K integration

**Status:** Browser application slice implemented on a feature branch; runtime integration remains conditional on the existing MORA web entrypoint dependencies being restored.  
**Owner:** DAK / MORA.  
**Application ID:** \`aether-win03\`.  
**Entry:** \`ecosystem/mora/aether-win03.html\`; dynamic MORA panel through \`ecosystem/mora/app.js\`.

## Product boundary

AETHER-WIN03 is a first-party task and manual route-node workspace hosted by MORA. It is an application surface, not an operating-system shell, a replacement for MORA, or a global MORA theme.

The Spectre-K visual language is scoped to AETHER-WIN03. Its local dark profile uses Void Black, Kable Yellow, Ghost Cyan, Steel Grey and semantic red/green states. The local light profile uses a Luna/Windows-XP-inspired blue title surface. The controls are named **MORA Dark** and **MORA Light** to avoid inventing global MORA theme names. Switching them changes only the AETHER application root.

The four archetype profiles (Cable, Spectre, Ging and Shanks) only change the app's local accent, status code and explanatory copy. They do not change DAK security policy, hardware configuration or shell behavior.

## Implemented behavior

- Add, complete, reopen and remove tasks.
- Add manual route nodes, select a node and edit its descriptive note at creation time.
- Display completion percentage and a ten-segment progress indicator.
- Switch app-local MORA Dark / MORA Light and Desktop / compact КПК layout.
- Switch between four archetype profiles.
- Persist the versioned state in browser-local storage under \`dakos.mora.aether-win03.v1\`.
- Bound the local record set to 100 tasks and 32 route nodes; normalize loaded data before rendering.
- Render user-authored task and route text through DOM text nodes, not interpolated HTML.

The app starts with three sample tasks and three sample route nodes when no saved state exists. An intentionally empty list remains empty after reload.

## Deliberate non-goals

- No GPS, geolocation, compass access, live navigation or travel-time calculation.
- No hardware sensors, system telemetry, process control, shell execution or privileged action.
- No cloud synchronization or cross-device state replication.
- The route nodes are manually authored. The sample names describe generic workflow points, not real places or verified directions.
- The app is not the Qt host-native shell or a kernel-owned compositor.

## MORA integration

The MORA home page exposes a direct link to the standalone app entry. The MORA application registry also includes \`aether-win03\`, with a native-window panel hook and a dedicated local style sheet. This means the panel can use the established MORA window manager when the main module graph is loadable.

**Known repository blocker:** the current \`ecosystem/mora/index.html\` and \`app.js\` refer to pre-existing assets/modules that are absent from the checked-out \`main\` tree, including \`news-feed.css\`, \`i18n.js\`, \`jora.js\` and \`category-shell.js\`. The standalone AETHER entry does not import those files, so the feature can be exercised independently. Full MORA application-window execution and PWA service-worker installation must not be marked verified until those existing dependencies are restored and the MORA shell smoke test passes.

The application module is integrated through the existing extension-panel registry without redefining the MORA global palette. The service-worker manifest is updated to include the new app assets; the existing missing precache entries remain an independent blocker to offline-install verification.

## Visual and accessibility contract

- Keep the app palette and textures under \`.aether-win03\`; do not leak Spectre-K tokens into \`:root\` or MORA shell components.
- Use local CSS gradients and pattern layers only; no external font, image, CDN or runtime network dependency is introduced.
- Preserve visible keyboard focus and labels; touch controls use practical 40–44 px minimum heights.
- Reflow three columns to two and then one column; the compact mode can force a single-column layout.
- Honor \`prefers-reduced-motion\` for segment pulsing and transitions.
- State is always accompanied by readable text; status is not communicated by colour alone.

## Verification

The focused Node test covers state normalization and limits, empty-list persistence semantics, safe markup and static integration hooks. The test command is \`node --test tests/aether-win03.test.mjs\`.

A browser interaction smoke test, MORA window-manager launch test, offline service-worker test and native Qt integration test remain separate acceptance gates.
