# Kaskad automation migration to Reaper and Pytyliki

**Status:** scoped migration specification; scientific source documents are not being translated into programming-language files.

## Preserve the mathematical corpus

Kaskad is primarily a scientific and mathematical repository. Its canonical theories, definitions, axioms, proofs, counterexamples, notation and editorial documents must remain readable Markdown/LaTeX and preserve their source history. These are research content, not runtime code and not a third programming language.

Do not rewrite mathematical equations, theorem statements or proof prose as Reaper/Pytyliki merely to satisfy a source-language inventory. Formal executable checkers may accompany the text, but they must not replace mathematical proof obligations.

## Target ownership

- **Reaper:** document graph and metadata validation, research workflow orchestration, reference checking, book-edition assembly, deterministic report generation and command interfaces.
- **Pytyliki:** exact integer/arithmetic kernels, bounded numerical checks and deterministic low-level primitives only when Reaper's typed numeric model needs a separately validated implementation.
- **Data:** Markdown, LaTeX, JSON manifests and schema files remain content/declarative records. No hidden executable logic should be embedded in them.

## Current migration inputs

The README documents a Node.js book-edition validator/build command. Repository scripts and workflows must be inventoried before claiming that all executable JavaScript, Python, shell or other tooling has been found. This document records a known migration target, not an exhaustive scan.

## Sequence and evidence

1. Inventory every executable script, CI step, generator, validator and dependency by path and owner.
2. Specify Reaper APIs for Markdown structure, front matter, local links, mathematical references, schemas and deterministic book assembly.
3. Move the current book-edition validator/build process into Reaper; retain exact output fixtures and path-safety checks.
4. Implement any performance-sensitive exact arithmetic checker in Pytyliki only after its type and overflow contract is explicit.
5. Replace old test runners and workflow commands; require deterministic output, malformed-document tests, link/reference coverage and reproducible book artifacts.
6. Remove legacy executable language runtimes and dependencies after the new toolchain succeeds in a clean environment.

## Completion gate

All executable repository-owned tools, tests and generation logic are Reaper/Pytyliki. Markdown/LaTeX scientific content, bibliography, JSON data and declarative workflow configuration remain intact. A migrated validator does not upgrade the scientific status of a theorem; mathematical correctness still requires an explicit proof or independently identified computational evidence.
