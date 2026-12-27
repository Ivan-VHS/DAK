# Kaskad — Native Visual Concepts 2027

This folder contains editable vector concept graphics and the semantic presentation profile for the native application family.

## Files

- [kaskad-native-concept.svg](./kaskad-native-concept.svg) — primary native desktop/workbench visual.
- [kaskad-application-atlas.svg](./kaskad-application-atlas.svg) — individual app and window-surface concepts.
- [kaskad-native-concept.tokens.json](./kaskad-native-concept.tokens.json) — palette, spacing, geometry, typography and accessibility profile.

## Application surfaces covered

- Research Home
- K3 Calculator
- Definitions
- Claim Ledger
- Proof Lab
- Publication

## Native integration direction

Mathematical research surfaces; exact values, assumptions, dependencies and provenance are first-class.

The SVG files are high-fidelity visual specifications, not a claim that the corresponding native runtime screens have already been implemented. Connect each surface to the existing repository contracts, state models and capability boundaries before enabling actions. Values labelled as preview or concept must not be represented as live telemetry or evidence.

## Figma references

- https://www.figma.com/design/eVrKE5zXo7xUqgss6bQ5Ub/Reaper-Ecosystem---Application-Windows-2026
- https://www.figma.com/design/VEB2C0YtVYwtbdRxY677D0/Mora-OS-native

The accessible Figma references were used to establish layout and visual direction. The connected Figma MCP Starter workspace enforced a tool-call limit during this operation, so this package is a curated visual adaptation of the accessible references, **not a complete export of every layer in every supplied Figma file**. Unmapped references remain unimported.

## Design and asset policy

- Preserve the repository's existing product palette and platform implementation.
- Use repository-owned or properly licensed artwork only.
- Keep status readable without color alone; retain keyboard focus and reduced-motion alternatives.
- Do not move domain logic, authorization or evidence generation into decorative UI components.
