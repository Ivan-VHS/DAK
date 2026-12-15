# Security boundary and deployment notes

## Required operational controls

- Keep the listener on loopback. The current server rejects non-loopback IPv4 binds.
- Store credentials in `config/tokens.txt` with owner-only permissions (`chmod 600`). The committed example file contains a placeholder only.
- Never commit real tokens, SQLite databases or state directories.
- Do not load untrusted edge modules. Native modules execute in-process with the server's full OS identity.
- Run behind a separately hardened TLS reverse proxy for remote access; the application server itself does not implement TLS.
- Restrict the database and migration directories to the service account.
- Back up the SQLite database consistently and test restore before any production use.
- Review migration SQL before deployment. The migration runner executes trusted local SQL with database-owner authority.

## Tenant isolation

Tenant identity is derived from the bearer token file. Every records, objects and event query contains a `tenant_id` predicate. The client cannot provide a replacement tenant id. Scopes are checked before dispatch.

SQLite does not provide PostgreSQL-style row-level security policies. Isolation is enforced in this application layer and must be covered by every newly added host method and negative tenant-crossing tests.

## Important limits

The migration FNV-1a checksum is a change detector, not a cryptographic digest. Object `digest64` is also an integrity hint, not authenticity. There is no key rotation API, audit-signature system, TLS termination, rate limiter, multi-threading, process sandbox or edge module signature verification in v1. The API is not internet-facing production-hardened software.