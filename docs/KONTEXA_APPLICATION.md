# Kontexa — standalone DAK application

**Product:** Kontexa  
**Product ID:** `jora.app.kontexa`  
**Source:** `mora/apps/kontexa/`  
**Runtime:** Python 3.10+ standard library with local HTML/CSS/JavaScript UI  
**Maturity:** implemented user-space application; host-side, not a kernel service  
**License:** Apache-2.0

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


## Architecture

```text
Local browser workspace
  ├─ source editor / language pair / glossary / history
  ├─ document map / progress / review report
  └─ loopback API (127.0.0.1 only)
       ├─ input and option validation
       ├─ document graph + context passport
       ├─ Markdown Structural Shield + semantic chunker
       ├─ bounded translation jobs + cooperative cancellation
       ├─ OpenAI-compatible HTTPS / loopback provider
       ├─ SQLite context-aware translation cache
       └─ deterministic structure, number and glossary checks
```

## Detailed translation contract

- One document is limited to 60,000 Unicode code points.
- Markdown and plain text are primary supported inputs. HTML and RST are accepted as text, not promised as full AST round-trip formats.
- Structural Shield protects code fences (including variable-length and unclosed fences), indented code, multi-backtick code spans, HTML raw/code regions, comments, templates, placeholders, URLs, link destinations, tables and Markdown delimiters.
- Semantic chunking preserves exact source reconstruction before provider calls. Each translated segment receives the global document outline, terminology context and rolling memory from the previous five segments.
- Numeric/unit signatures, protected-token multiplicity and hard glossary locks are deterministic release invariants.
- Ambiguity, negation, reference, semantic and tone checks are review signals; they are not mathematical proofs of correctness.
- Cancellation is cooperative between provider calls; an in-flight request cannot be forcefully interrupted and remains bounded by the configured timeout. Process shutdown may wait for it to complete or time out.

## Extended security controls

The local UI and API bind to `127.0.0.1`; the browser API accepts only configured loopback Host/Origin combinations. The service does not expose API keys through its read API. Provider URLs use HTTPS remotely; HTTP is allowed only for loopback hosts. Redirects are rejected so authorization headers and document payloads are not forwarded to alternate destinations. Request sizes, document code points, glossary entries, option lengths, chunk sizes, provider timeouts and provider response sizes are bounded.

Local responses use Content Security Policy, anti-framing, no-sniff, no-referrer and restrictive Permissions-Policy headers. Documents are sent only to the provider the user explicitly configures. Provider privacy and retention remain the provider's responsibility. Configuration and translation cache remain in the local user profile and can be cleared; API-key persistence is opt-in.

## Cognitive layer v1

The detailed analysis profile, heuristic score layer, counterfactual branch schema and editorial resonance contract are maintained in [Kontexa Cognitive Layer v1](KONTEXA_COGNITIVE_LAYER_V1.md). Motif recurrence and acoustic metrics are inspectable signals, not semantic proofs. A model-produced branch is never applied without a selected target range and explicit user confirmation.
