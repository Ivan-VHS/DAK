# API v1

Base URL: `http://127.0.0.1:8787`

Except for `GET /health`, every request needs `Authorization: Bearer TOKEN`. A token line binds one secret to one tenant and a comma-separated scope set. `admin` implies all current scopes.

## Health

`GET /health`

Returns process liveness and API ABI version. It does not perform a dependency/readiness check beyond the fact that the process initialized successfully.

## Records

`POST /v1/db/records`

```json
{
  "collection": "notes",
  "id": "note-1",
  "document": { "title": "First note", "pinned": false }
}
```

Upserts one JSON object and increments its version on conflict. The server adds tenant and timestamps; clients cannot choose tenant identity.

`GET /v1/db/records?collection=notes&limit=100`

`GET /v1/db/records?collection=notes&id=note-1`

Returns a JSON array. `limit` is clamped by the store contract to 1..200; default 100.

`DELETE /v1/db/records?collection=notes&id=note-1`

Returns `{"deleted":true|false}`.

Collection and id names use a restricted ASCII identifier alphabet: letters, digits, underscore, dot and hyphen.

## Object storage

`PUT /v1/storage/{bucket}/{key}` with the raw object bytes and a validated `Content-Type` header.

`GET /v1/storage/{bucket}/{key}` returns the stored bytes and media type. The first implementation stores objects inside SQLite, bounded by the HTTP body limit. The key is one path segment; slash-separated object prefixes are not accepted in v1.

## Realtime event cursor

`GET /v1/realtime/events?after=0&limit=100`

Returns events after the supplied non-negative sequence. Event sequence is global in SQLite but results are filtered by tenant. Clients persist the last received sequence and poll again with that cursor.

## Edge functions

`POST /v1/functions/{name}` passes the request body to a trusted native module loaded from the configured function directory. The output is returned as `application/octet-stream`.

The example `echo` module returns the input bytes unchanged. Functions scope is required. There is no dynamic code upload API, hot reload, sandbox or runtime-level preemption.