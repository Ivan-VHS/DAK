# Reaper backend: OPlague static inspection profile

**Owner:** Reaper owns backend language semantics and route/capability policy.  
**Consumer:** OPlague OPL v1 + OPLAG v1, as an offline audit bundle.  
**Status:** static declarations only; not a server adapter.

## Purpose

The PHP-backend keyword inventory supplied for this work describes a broad family of server-side workloads: HTTP routing, REST and GraphQL, middleware, authentication, SQL and ORM, cache, queues, workers, files, webhooks, streaming, metrics, API schemas and deployment. Reaper is the canonical language and contract owner for general product/backend logic. OPlague must not become a second general-purpose web language: OPLAG remains a static resource and policy manifest.

The OPLAG manifest at `examples/backend-audit.oplag` declares three versioned JSON snapshots, and the OPL program at `examples/backend-audit.opl` reads those snapshots through OPL's typed, read-only configuration accessors:

- `examples/backend-audit/api.v1.json` — the existing local API routes and transport boundary;
- `examples/backend-audit/capabilities.v1.json` — host-issued authority names and default-deny policy;
- `examples/backend-audit/features.v1.json` — implemented, compatibility, contracted and specified feature maturity.

The `.opl` program verifies the schema IDs, loopback-only transport policy, absence of a public listener, default-deny capability policy and explicit feature maturity labels. It emits only OPL inspection metadata; it does not execute Reaper source or start a backend.

## Safe inspection

From the repository root, the current bootstrap entrypoints are:

```sh
python -m oplague.lang check examples/backend-audit.opl
python -m oplague.lang run examples/backend-audit.opl
python -m oplag check examples/backend-audit.oplag
python -m oplag check examples/backend-audit.oplag --root examples
```

The OPL `check` command parses and type-checks the read-only audit; `run` inspects only the three declared JSON configuration files. The OPLAG `--root` check verifies that declared resources resolve beneath the selected root. Neither language starts a listener, performs outbound requests, loads native libraries, installs drivers or executes payloads. OPLAG policy fixes network, native loading and driver installation to `false`.

These `python -m` commands are the repository's current reference/bootstrap entrypoints only. They are not target runtime architecture or a recommendation to add Python backend logic. Reaper-owned CLI dispatch is a later migration gate and is not claimed as implemented here.

## Integration boundary

The native Reaper slice in `include/reaper/http_request.h` and `src/http_request.c` validates a bounded HTTP/1.1 request line without allocation. It is not a full HTTP parser, body decoder, router, socket server or OS sandbox. `backend/web.v1.rpr` owns the versioned route and feature inventory. The existing `reaper/backend.py` remains a loopback-only compatibility host until a separately tested native transport, authentication, storage and runtime path replaces each part.

Maturity labels are evidence labels, not aspirations: `native_c17` requires native source and regression coverage; `compatibility` identifies the existing Python host; `reaper_contract` identifies language-owned contracts; `specified` is not implemented; and `delegated` requires independent provider evidence. Do not promote a feature without positive, negative, boundary, replay and integration tests.
