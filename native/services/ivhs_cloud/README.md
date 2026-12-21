# IVHS Cloud Core

**A first-party, Reaper-governed cloud service foundation implemented in C11.**

IVHS Cloud Core provides a tenant-scoped record API, transactional relational persistence, versioned SQL migrations, binary object storage, an append-only event feed and a versioned C11 edge-function ABI. Reaper owns the language-facing service catalogue and policy contract; C11 owns the bounded native host mechanisms.

This is an internal platform foundation, not a clone of the Supabase product or a PostgreSQL-compatible server. SQLite is an embedded relational storage adapter. The API is not the PostgreSQL wire protocol, and the current event feed uses cursor polling rather than WebSockets.

## Language ownership

| Surface | Owner | Role |
|---|---|---|
| Service, route, capability and migration policy | Reaper (`.rpr`) | Canonical policy contract and effect declarations |
| HTTP host, auth, tenant isolation and storage adapter | C11 | Native service implementation |
| Edge function modules | C11 | Trusted, versioned native extension ABI |
| Schema evolution | SQL migrations | Transactional, ordered schema changes |

No Python, TypeScript, Go, Rust, JavaScript or external language runtime is part of this service implementation.

## Features implemented

- HTTP/1.1 loopback server with bounded headers and request bodies.
- Bearer-token authentication with tenant identity and explicit scopes from a local owner-only token file.
- Tenant-scoped JSON records with create/update, query, delete and version numbers.
- SQLite WAL mode, full synchronous commits, foreign-key enforcement and migration ledger.
- Startup migration runner with ordered `NNNN_name.sql` files, transactions and immutable applied checksums.
- Binary object storage in SQLite with tenant/bucket/key isolation and content-type validation.
- Append-only tenant event feed with monotonically increasing cursor values.
- Trusted C11 edge modules loaded only from an operator-configured directory through `ivhs_edge_handler_v1`.
- CTest coverage for persistence, tenant isolation, migration-backed schema, API auth and edge ABI.

## Build

Requirements: C11 compiler, CMake 3.16+, SQLite 3.35+ and a POSIX host (Linux is the verified target for this first implementation).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

When integrated into the DAK checkout, the same target is exposed as `make -C native cloud-core-test`.

The build produces:

- `build/ivhs-cloud` — HTTP service.
- `build/libivhs_cloud_core.a` — reusable native core.
- `build/echo.so` — example C11 edge module.
- `build/ivhs-cloud-tests` — native contract tests.

## Configure and run locally

Create a private token file. Each non-comment line has exactly three whitespace-separated fields:

`TOKEN TENANT SCOPE[,SCOPE...]`

Scopes: `read`, `write`, `storage`, `functions`, `admin`.

```sh
mkdir -p config state
cp config/tokens.example.txt config/tokens.txt
chmod 600 config/tokens.txt
```

Replace the example token before use. Generate a strong token with `openssl rand -hex 32`; never commit the real token file.

Run from the project root:

```sh
./build/ivhs-cloud \
  --bind 127.0.0.1 \
  --port 8787 \
  --db state/ivhs-cloud.sqlite3 \
  --migrations migrations \
  --tokens config/tokens.txt \
  --functions build
```

The process refuses non-loopback bind addresses. Keep it on loopback for local development. For remote access, place a separately hardened TLS reverse proxy in front of it and review the security notes before exposing anything. This first server is single-threaded and is not yet qualified for internet-facing production traffic.

## API v1

All endpoints except `/health` require `Authorization: Bearer TOKEN`.

| Method | Path | Scope | Purpose |
|---|---|---|---|
| `GET` | `/health` | — | Liveness |
| `POST` | `/v1/db/records` | `write` | Upsert a JSON document |
| `GET` | `/v1/db/records?collection=...` | `read` | List records |
| `GET` | `/v1/db/records?collection=...&id=...` | `read` | Read one record |
| `DELETE` | `/v1/db/records?collection=...&id=...` | `write` | Delete one record |
| `PUT` | `/v1/storage/{bucket}/{key}` | `storage` | Store binary object |
| `GET` | `/v1/storage/{bucket}/{key}` | `storage` | Read binary object |
| `GET` | `/v1/realtime/events?after=N` | `read` | Read events after sequence N |
| `POST` | `/v1/functions/{name}` | `functions` | Invoke a loaded C11 edge module |

Example record request:

```http
POST /v1/db/records HTTP/1.1
Authorization: Bearer REPLACE_ME
Content-Type: application/json

{"collection":"notes","id":"note-1","document":{"title":"First note"}}
```

The tenant is derived from the authenticated token. A request cannot choose or override `tenant_id`.

## Reaper contract

`reaper/cloud_platform.rpr` defines the canonical route, scope, migration and edge ABI catalogue. `docs/CLOUD_PLATFORM_HOST_V1.md` specifies the boundary between Reaper policy and the C11 host. The Reaper compiler's current native backend is not assumed to execute every host operation; the C11 service owns actual effects and rejects ambient authority.

## Maturity and non-claims

Current state: **native MVP**.

Not implemented or not yet qualified:

- PostgreSQL wire protocol, PostgreSQL SQL dialect, extensions, replication or Postgres-compatible roles/RLS.
- Distributed database, multi-node consensus, replication, backup orchestration or point-in-time recovery.
- WebSocket realtime delivery, durable message broker or fan-out across processes.
- Edge-function sandboxing, preemption, per-function memory quotas, signing/attestation or hot reload. Loaded modules are trusted in-process native code.
- TLS, internet-facing hardening, multi-threaded request scheduling, rate limiting and production DDoS controls.
- Online migration administration endpoint; migrations are applied from the configured trusted directory at startup.
- Reaper-to-host runtime dispatch generated by a fully native Reaper compiler. The Reaper source is the policy contract; C11 is the running host for this milestone.

See [Architecture](docs/ARCHITECTURE.md), [API v1](docs/API_V1.md), [Security](docs/SECURITY.md) and [Test report](docs/TEST_REPORT.md).