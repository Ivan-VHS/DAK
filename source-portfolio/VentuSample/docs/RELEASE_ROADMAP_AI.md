# Ventu — cross-platform desktop release roadmap

Use this repository as the Ventu desktop product. Preserve the existing framework and design direction unless audit evidence justifies a change.

## Delivery sequence

1. **Baseline audit:** identify app framework, entrypoints, UI routes/screens, state and persistence, native integrations, build system, test coverage and current OS support.
2. **Product foundation:** complete startup/shutdown, configuration, logging, error reporting, navigation and workspace persistence; remove dead-end controls and placeholder screens in primary flows.
3. **Desktop integration:** verify filesystem access, native dialogs, keyboard shortcuts, deep links, notifications and safe application permissions where applicable.
4. **Ecosystem workspace:** define stable integration seams for Reaper, Oplag and Cascade; add functional end-to-end paths instead of mock-only integrations.
5. **Design-system completion:** establish shared tokens/components, responsive layout, accessibility, localization strategy and high-DPI behavior; record before/after evidence for substantial UX changes.
6. **Platform support:** validate Windows, Linux and macOS build/run/install paths supported by the chosen framework. Separate verified targets from aspirational ones; account for Intel/Apple Silicon where applicable.
7. **Packaging and update:** automate platform artifacts, versioning, signing/notarization when credentials and platform requirements permit, checksums and upgrade/uninstall tests.
8. **Release gate:** smoke-test clean machines, document prerequisites/limitations, publish user guide, changelog, troubleshooting and RC feedback.

## Definition of done

Ventu is a real installable desktop application with working core journeys on each declared supported OS. CI results and release artifacts substantiate every platform claim.