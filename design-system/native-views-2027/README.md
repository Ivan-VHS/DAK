# DAK — Native Visual Concepts 2027

This folder contains editable vector concept graphics and the semantic presentation profile for the native application family.

## Files

- [dak-native-concept.svg](./dak-native-concept.svg) — primary native desktop/workbench visual.
- [dak-application-atlas.svg](./dak-application-atlas.svg) — individual app and window-surface concepts.
- [dak-native-concept.tokens.json](./dak-native-concept.tokens.json) — palette, spacing, geometry, typography and accessibility profile.

## Application surfaces covered

- Mora Native Desktop
- Beelzebub AV
- Digital Necropolis
- Potreby
- DAK ANTHEM Mobile
- System Settings

## Native integration direction

Qt 6 native desktop shell and host adapters.

The SVG files are high-fidelity visual specifications, not a claim that the corresponding native runtime screens have already been implemented. Connect each surface to the existing repository contracts, state models and capability boundaries before enabling actions. Values labelled as preview or concept must not be represented as live telemetry or evidence.

## Figma references

- https://www.figma.com/design/VEB2C0YtVYwtbdRxY677D0/Mora-OS-native
- https://www.figma.com/design/1Hxe0LzJZbrllV5kjBj0Lm/Mora-OS-UI
- https://www.figma.com/design/eVrKE5zXo7xUqgss6bQ5Ub/Reaper-Ecosystem---Application-Windows-2026

The accessible Figma references were used to establish layout and visual direction. The connected Figma MCP Starter workspace enforced a tool-call limit during this operation, so this package is a curated visual adaptation of the accessible references, **not a complete export of every layer in every supplied Figma file**. Unmapped references remain unimported.

## Design and asset policy

- Preserve the repository's existing product palette and platform implementation.
- Use repository-owned or properly licensed artwork only.
- Keep status readable without color alone; retain keyboard focus and reduced-motion alternatives.
- Do not move domain logic, authorization or evidence generation into decorative UI components.
