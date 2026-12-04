# Executable LCO + Digital Necropolis backend v1

**State:** implementation committed to the integration branch; deployment and CI verification remain separate acceptance gates.

## Runtime components

- `dak/life_continuity/service.py` — SQLite-backed, provenance-aware observation ledger, environmental-domain validation, bounded queries, research-only SASV evaluation and an append-only SHA-256 audit chain.
- `dak/digital_necropolis/service.py` — content-addressed file archive, explicit digital-estate directives, fixity, verified restore, erasure/revocation and disclosed derivative-persona manifests.
- `dak/digital_necropolis/http_api.py` — authenticated local API joining the two services. It binds to IPv4 loopback only, caps JSON request bodies and file uploads, and never serves raw archive bytes or starts an AI model.
- `dak/life_continuity/cli.py` and `dak/digital_necropolis/cli.py` — local maintenance and ingest commands.

## Start locally

Install the package in the repository's supported Python environment:

```sh
python -m pip install -e .
dak-lco --root ./var/lco init
dak-lco --root ./var/lco verify-chain
dak-digital-necropolis --root ./var/necropolis init
```

For the HTTP service, set a random bearer token of at least 32 characters in `DAK_DN_API_TOKEN`, then run:

```sh
dak-digital-necropolis --root ./var/necropolis serve --host 127.0.0.1 --port 8765
```

Unauthenticated health endpoint: `GET /health`. Authenticated routes include `POST /v1/estates`, `POST /v1/estates/{id}/assets`, `GET /v1/estates/{id}/assets`, `GET /v1/assets/{id}/fixity`, `POST /v1/lco/observations`, `GET /v1/lco/observations`, `POST /v1/lco/sasv` and `GET /v1/lco/summary`.

The SASV request must supply an explicit acceptance profile and all required assay measurements. Its verdict is limited to `research_sample_qualification_only`; it cannot authorize clinical use, human-subject work or cryogenic equipment.

## Verification

```sh
python -m unittest tests.test_digital_necropolis tests.test_digital_necropolis_api tests.test_life_continuity_service -v
```

## Boundaries

The API is a loopback development service, not a deployed production system. There is no remote ingress, identity provider, cloud replication, web dashboard, model execution, brain emulation, consciousness transfer, human cryopreservation or automated cryogenic control. The persona record is an inert, explicitly disclosed capability manifest. Storage replication and off-site recovery still need independent infrastructure and restore exercises.
