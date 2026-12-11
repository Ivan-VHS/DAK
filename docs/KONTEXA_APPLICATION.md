# Kontexa — standalone DAK application

**Product:** Kontexa  
**Product ID:** `jora.app.kontexa`  
**Source:** `mora/apps/kontexa/`  
**Runtime:** Python 3.10+ standard library with local HTML/CSS/JavaScript UI  
**Maturity:** implemented user-space application; host-side, not a kernel service

## Purpose

Kontexa is a separate document translation and review application in the DAK application tree. It handles long technical, analytical and Markdown documents while preserving structural content, terminology and numeric markers. Its cognitive workspace provides lexical recurrence, approximate rhythm signals, tension cues and four review-only translation alternatives.

Kontexa has no runtime dependency on Reaper. It is not part of the DAK kernel, does not run as a privileged service and is not launched by the Stage 1 boot path. It runs as a separately installed user-space host process.

## Install and run

From the DAK repository root:

```sh
python -m pip install ./mora/apps/kontexa
kontexa
```

To run directly from a checkout without installing the console entry point:

```sh
cd mora/apps/kontexa
python -m kontexa
```

The local workspace binds to `127.0.0.1` and opens at `http://127.0.0.1:8765`. Use `kontexa --help` for the port and browser options. Stop the local server with `Ctrl+C`.

## Main capabilities

- UTF-8 Markdown and plain-text translation, with a 60,000 Unicode-code-point source limit.
- Semantic chunking, whole-document context, rolling context memory and a reversible Structural Shield for code, markup, templates, URLs and structural Markdown.
- User-defined glossary rules: hard lock, preferred/allowed term and do-not-translate.
- OpenAI-compatible Chat Completions providers, including local loopback services.
- Context-aware SQLite cache and deterministic checks for protected-token multiplicity, numeric/unit signatures and glossary locks.
- Optional semantic/tone audit and contextual alternatives.
- Cognitive timeline, approximate score layer, tension map, four counterfactual branches and explicit editorial-decision controls.

The limit is an input contract, not a guarantee that a single provider request accepts the entire document. Work is split into bounded sequential segments.

## Provider and privacy boundary

- Remote provider endpoints must use HTTPS. Plain HTTP is accepted only for loopback services.
- Redirects are rejected; the application does not forward credentials or document content to a redirected destination.
- The local API is loopback-only, validates same-origin requests and does not expose the stored API key in its read API.
- API keys stay in process memory unless the user explicitly enables local persistence.
- Only the provider configured by the user receives document segments. Check that provider's retention and data-handling terms before submitting confidential material.
- Local configuration and cache are kept in the user's profile; browser history is local to the browser profile.

## Quality and maturity boundaries

Protected-token, numeric-marker and hard-glossary checks are deterministic. Ambiguity, negation, semantic and tone audits are review signals, not proofs of correctness. Human review remains necessary for consequential documents.

PDF/DOCX ingestion, OCR, full HTML/RST AST transformations and multi-document batch processing are outside the current release contract. Cancellation is cooperative between provider requests; an in-flight request is bounded by its configured timeout.

## Build and verification

From `mora/apps/kontexa/`:

```sh
python -m compileall -q kontexa
python -m unittest discover -s tests -p 'test_kontexa*.py' -v
python -m pip wheel --no-deps . --wheel-dir dist
```

The dedicated `.github/workflows/kontexa.yml` workflow runs the test suite, browser-module syntax checks and standalone wheel smoke test on Python 3.10–3.13.

## Ownership

DAK owns the standalone application package, its release contract and its MORA catalogue metadata. The app remains an ordinary user-space application; catalogue registration is not evidence of native kernel process management or inclusion in a boot image.
