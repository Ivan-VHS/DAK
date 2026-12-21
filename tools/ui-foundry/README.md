# DAK UI Foundry

UI Foundry is a local-first workbench for translating a visual concept into
measurable interface rules. It does not install plugins into the applications
being designed and requires no remote runtime services.

## Run

From the repository root:

\`\`\`sh
python -m http.server 4173 --directory .
\`\`\`

Open <http://127.0.0.1:4173/tools/ui-foundry/>.

## Workbenches

- **Material Lab:** Graphite, frosted glass, paper, brass and mesh profiles;
  live light depth, corner geometry and deterministic material SVG export.
- **Motion Lab:** spring mass, stiffness and damping solver with sampled curve
  and settling-time estimate.
- **Quality Lab:** WCAG contrast calculation, 44 px interaction-target audit,
  compact microcopy lint and DOM effect-layer estimate.
- **Stress Lab:** deterministic long labels, nested paths, mixed scripts and
  varied states, generated without reading user files.
- **Adapters:** export token JSON, CSS custom properties and Qt Style Sheets.

The gesture recorder captures pointer coordinates only while the user has
explicitly enabled recording. The trace stays in memory until manually exported
and is never uploaded. SVG baking creates a static deterministic texture tile;
it is not a real-time shader or a physically based material renderer.

## Tests

\`\`\`sh
npm test
\`\`\`

The dependency-free engine exports token resolution, CSS/QSS compilation,
spring sampling, contrast checks, stress fixtures, material SVG generation and
microcopy validation.

## Measurement boundaries

The inspector estimates DOM elements with effects that may contribute to
compositing work. It is not a GPU overdraw counter. Accurate native overdraw,
frame pacing, input-to-photon timing, DPI transitions and compositor layer
inspection still require platform-specific profilers and a real compositor.
