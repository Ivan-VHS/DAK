# Getting started with Kungen

This guide explains how to build and validate the Kungen digital handbook from a clean checkout. It does not replace the school's technical curriculum or supervised instruction.

## Requirements

- Python 3.12 or newer
- `pip`
- Git

The documentation dependencies are declared in `requirements.txt` and the site configuration is in `mkdocs.yml`.

## Create an isolated environment

### Windows PowerShell

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

### Linux / macOS

```sh
python3.12 -m venv .venv
. .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

## Build and preview the handbook

Start the local development server:

```sh
python -m mkdocs serve
```

Build the handbook with strict navigation and reference checks:

```sh
python -m mkdocs build --strict
```

Create the self-contained offline handbook:

```sh
python tools/build_offline.py
```

The generated site and offline archive are build outputs; do not edit them by hand.

## Validate governance metadata

Run the repository's governance validator:

```sh
python tools/validate_governance.py
```

This validator checks the structured readiness register, schema and document metadata. The GitHub Actions workflow `.github/workflows/validate-docs.yml` runs the governance validation, strict handbook build and offline build.

## Where to make changes

- `docs/` — canonical handbook chapters and navigation content.
- `data/` — structured school, curriculum, safety and governance records.
- `templates/` — reusable editorial and learning templates.
- `tools/` — bounded validation and handbook-build utilities.
- `mkdocs.yml` — published navigation and site configuration.

When adding or renaming a chapter, update `mkdocs.yml` in the same change. Preserve the distinction between documented history, traditional terminology and Kungen's authorial methods. Any training material involving contact, throws or partner work must retain the applicable safety, progression and supervision limits.

## Before opening a pull request

1. Run `python tools/validate_governance.py`.
2. Run `python -m mkdocs build --strict`.
3. Run `python tools/build_offline.py`.
4. Check links, navigation and the relevant chapter's source/evidence labels.
5. Record the repository-level change in `CHANGELOG.md`.

The pull request checks are the final shared verification layer; a successful documentation build is not a claim of sporting recognition, historical lineage or technical qualification.

## Local knowledge map

Validate the document graph, learning paths and glossary, then explore the handbook locally:

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py search "kata"
~~~
