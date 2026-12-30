# Kaskad — Technical Atlas UI adapter

Kaskad is a mathematical research corpus and a reading/navigation site, not an operational desktop application. Its adapter therefore applies the Technical Atlas system to document hierarchy, mathematical plates, claim registers, evidence references and reading surfaces rather than inventing application controls.

## Shared contract

The normative visual rules live in [Ivan-VHS Technical Atlas Visual System v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md). Kaskad adopts the 4 px spacing scale, compact technical labels, opaque reading surfaces, thin separators, reduced decorative motion, visible focus and text-plus-color status semantics.

## Preserved identity

The site's Jade / Ruin / Obsidian palette remains its research identity. Jade marks active mathematical structure; the existing gold accent remains reserved for secondary emphasis. The shared system supplies layout, geometry and information hierarchy, not a forced brand recolor.

## Reading and evidence hierarchy

- Distinguish definitions, axioms, conjectures, theorems, proof review, counterexamples and computational evidence.
- Show identifiers, assumptions and provenance beside research objects.
- Use annotated plates to map relationships; never treat an illustration as proof.
- Keep unresolved claims and missing evidence explicit.
- Preserve source links, version history and semantic distinctions between independent research programs.

## README image and runtime capture policy

`assets/kaskad-jade-atlas.svg` is a mathematical navigation illustration. It is not a screenshot of the web site. The live-site screenshot workflow captures the rendered page in CI and uploads it as an artifact for review. A reviewer must inspect and commit any selected capture before it is embedded in the README.
