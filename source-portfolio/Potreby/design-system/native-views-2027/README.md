# Potreby — Native Visual Concepts 2027

This folder contains editable vector concept graphics and the semantic presentation profile for the native application family.

## Files

- [potreby-native-concept.svg](./potreby-native-concept.svg) — primary native desktop/workbench visual.
- [potreby-application-atlas.svg](./potreby-application-atlas.svg) — individual app and window-surface concepts.
- [potreby-native-concept.tokens.json](./potreby-native-concept.tokens.json) — palette, spacing, geometry, typography and accessibility profile.

## Application surfaces covered

- Main Menu
- Fighter Select
- Stage Select
- Versus Intro
- Match HUD
- Pause / Options
- Results
- Training / Move List

## Native integration direction

Native C/C++ gameplay surface; deterministic combat time and sprite coordinate contracts remain separate from interface scaling.

The SVG files are high-fidelity visual specifications, not a claim that the corresponding native runtime screens have already been implemented. Connect each surface to the existing repository contracts, state models and capability boundaries before enabling actions. Values labelled as preview or concept must not be represented as live telemetry or evidence.

## Figma references

- https://www.figma.com/design/RmVJLmtNn4IjT7XuSSBuAE/POTREBY-Arcade-Fighting-Game-2027-Visual-Production
- https://www.figma.com/design/eVrKE5zXo7xUqgss6bQ5Ub/Reaper-Ecosystem---Application-Windows-2026

The accessible Figma references were used to establish layout and visual direction. The connected Figma MCP Starter workspace enforced a tool-call limit during this operation, so this package is a curated visual adaptation of the accessible references, **not a complete export of every layer in every supplied Figma file**. Unmapped references remain unimported.

## Design and asset policy

- Preserve the repository's existing product palette and platform implementation.
- Use repository-owned or properly licensed artwork only.
- Keep status readable without color alone; retain keyboard focus and reduced-motion alternatives.
- Do not move domain logic, authorization or evidence generation into decorative UI components.
