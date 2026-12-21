# Test report — IVHS Cloud Core v0.1.0

## Automated native tests

- Compiler: GCC 14.2.0, C11 mode.
- SQLite: 3.46.1.
- CMake: 3.x host build.
- Native contract suite: **30 checks, 0 failures**.
- CTest: **1/1 passed**.
- AddressSanitizer + UndefinedBehaviorSanitizer: **1/1 passed**, leak detection enabled.
- Compiler warnings: clean under `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes`.

Covered cases include ordered schema migration on fresh database, record insert/update/version, tenant isolation, invalid JSON rejection, invalid resource names, deletes, tenant event filtering, binary object round-trip, object isolation, HTTP request parsing, unauthenticated rejection, bearer-scope admission and loading/invocation of the C11 `echo` edge ABI module.

## Live HTTP smoke test

Ran the actual `ivhs-cloud` server bound to `127.0.0.1` with a generated temporary token file and temporary SQLite database. Verified:

1. `GET /health` returns HTTP 200.
2. `POST /v1/db/records` writes a record and returns version 1.
3. `GET /v1/db/records?collection=notes` returns the stored JSON document.
4. `PUT` followed by `GET /v1/storage/assets/sample.bin` returns byte-identical object data.
5. `GET /v1/realtime/events?after=0` returns record and object events.
6. `POST /v1/functions/echo` invokes the loaded C11 edge module and returns byte-identical input.

All six smoke-test operations passed.

## Qualification limits

This report qualifies a Linux local-host MVP only. It does not qualify internet-facing production deployment, PostgreSQL compatibility, multi-node operation, load/performance targets, TLS, multi-threaded serving, sandboxed edge execution or physical DAK kernel integration. The service is a separate host process; it is not linked into the freestanding kernel.