# IVHS Cloud Core architecture v1

## Ownership and layers

```text
Reaper service/effect contracts (.rpr)
                |
                v
    versioned host boundary (v1)
                |
       +--------+---------+
       |        |         |
       v        v         v
    C11 HTTP  C11 auth  C11 edge ABI
       |        |         |
       +--------+---------+
                |
                v
     tenant-aware store API
                |
       +--------+---------+
       |        |         |
       v        v         v
    records   objects  event_log
       \        |        /
        +-------+-------+
                |
                v
         SQLite WAL store
```

Reaper owns policy vocabulary, route declarations, effects, capability names, migration requirements and version compatibility. The C11 host is the only component that performs I/O. A Reaper contract is not by itself a privileged capability.

## Relational model

The first implementation uses SQLite as an embedded relational engine. The schema consists of:

- `records(tenant_id, collection, record_id, document, version, created_at, updated_at)`
- `objects(tenant_id, bucket, object_key, content_type, body, byte_length, digest64, updated_at)`
- `event_log(sequence, tenant_id, event_type, collection, resource_id, payload, created_at)`
- `_ivhs_migrations(migration_id, checksum, applied_at)`

Every tenant-facing statement binds the tenant from the authenticated token. The API does not accept a tenant identifier from the request body or query. `records` and `objects` use composite tenant keys; event reads filter on tenant plus cursor.

Record/object mutations and their event journal entries are committed in the same SQLite transaction. SQLite is opened in WAL mode with `synchronous=FULL`, a busy timeout and foreign keys enabled. The first schema is applied from the trusted migration directory at process startup.

## Migration lifecycle

1. Discover `NNNN_name.sql` files in lexical order.
2. Read each file under the one-megabyte migration limit.
3. Compute FNV-1a 64-bit change-detection checksum.
4. Skip an already applied migration only when its checksum matches.
5. Refuse startup if an applied migration's contents have changed.
6. Apply a new migration and record its identifier/checksum inside one write transaction.

The checksum detects accidental edits; it is not cryptographic authentication or a publisher signature. Production rollout must additionally pin and review the migration commit and retain a tested backup/recovery process. Production migrations should be forward-only; a rollback should normally be a new compensating migration.

## Edge ABI

A module exports exactly one symbol, `ivhs_edge_handler_v1`, with the signature declared in `include/ivhs_edge_abi.h`. The loader scans only the configured operator-controlled directory at startup. Request data is never interpreted as a module path. The ABI carries a version, tenant id and bounded input/output buffers.

Modules are trusted native code running in the server process. They are not sandboxed. Do not load untrusted plugins. A future isolated edge worker needs a separate process protocol, OS-enforced resource limits, filesystem/network policy, module provenance and explicit capability grants.

## Realtime

The event journal supplies ordered events and a monotonic integer cursor. Clients poll `/v1/realtime/events?after=N`; the `tenant_id` predicate is always enforced by the host. There is no WebSocket transport or cross-process pub/sub in v1.

## Failure model

- Invalid tokens, missing scopes and unknown routes fail closed.
- Missing or malformed required JSON fields return a client error.
- Database mutation plus event append is atomic.
- Migration checksum drift blocks startup.
- Object paths are restricted to a single bucket/key segment; traversal and nested paths are rejected.
- Oversized HTTP headers/bodies are rejected before application processing.
- Unknown content types with control characters are rejected.

## Deployment boundary

The service binds to `127.0.0.1` only. A remote deployment requires a reviewed TLS reverse proxy, secret provisioning, firewall policy, monitored backups, resource limits, and production incident/recovery procedures. The current server processes one request at a time and is a single-node MVP.