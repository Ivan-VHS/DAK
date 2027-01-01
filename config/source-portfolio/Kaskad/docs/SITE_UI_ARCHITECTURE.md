# Kaskad research portal — interface architecture

## Product boundary

Kaskad is a mathematics-first research corpus. Its website is a static reading and navigation surface over the authoritative research documents; it is not a standalone application, IDE, framework showcase or source of mathematical truth.

The interface may improve navigation, legibility, responsive reading and access to evidence. It must not rewrite definitions, axioms, proofs, theorem statements, notation, epistemic status or research claims.

## Layer ownership

- **Research source:** Markdown, LaTeX, formal artifacts, citations and proof records remain authoritative.
- **Presentation:** \`site/index.html\` is a semantic, read-only projection that introduces the corpus and links to source documents.
- **Visual system:** \`site/styles.css\` owns layout, typography, contrast, responsive behavior and reduced-motion preferences.
- **Navigation:** links resolve to canonical repository documents or in-page landmarks. No hidden client-side data store or remote runtime is needed.

Keep the portal static and dependency-light. Do not add a SPA framework, analytics beacon, remote font requirement or backend solely to reproduce ordinary document navigation.

## Interaction contract

- Use semantic landmarks, a single primary heading hierarchy, descriptive link text and a visible skip link.
- Navigation remains usable by keyboard and touch; focus indicators must be visible on dark surfaces.
- The mobile menu must expose its expanded / collapsed state through native semantics.
- Hover is progressive enhancement only; every action must remain understandable without hover.
- Respect reduced-motion preferences and avoid scroll or transition effects that interfere with reading.
- At narrow widths and high zoom, content reflows without horizontal page scrolling.

## Data and content integrity

The site must remain a navigation layer, not a parallel database. Every scientific formula, number, status and explanatory claim must be traceable to its source document. A UI-only change must not silently modify mathematical source files or imply that visual presentation validates a proof.

## Validation

- HTML structure and internal-link checks.
- Keyboard-only navigation and visible-focus review.
- Contrast checks for body text, metadata, links, buttons and focus indicators.
- Responsive review at narrow viewport widths and 200% zoom.
- Reduced-motion behavior and text scaling review.
- Manual verification that prominent claims still link to the intended source documents.

## Non-goals

No desktop GUI, general-purpose component framework, dynamic client-side state layer, telemetry, external content service or mathematical claim rewriting.
