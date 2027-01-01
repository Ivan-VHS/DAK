# OPL Internet Fullstack Roadmap

**Target:** OPL Internet Fullstack Language  
**Compatibility:** preserve OPL v1 inspection plans; grow OPL v2 as the application profile.  
**Delivery rule:** no stage is complete without executable fixtures, negative tests, security evidence and CI.

| Wave | Focus | Deliverables | Exit evidence |
|---|---|---|---|
| O7 | Web language foundation | OPL v2 parser, app manifest, route AST, preview HTTP runtime, static mounts, JSON/text/file responses, source-aware diagnostics | Parser negatives, path/symlink tests, bounded HTTP integration tests, v1 conformance unchanged |
| O8 | Language core | Functions, records, enums, generics, modules, imports, typed expressions, Option/Result, control flow, formatter | Type errors, deterministic symbol resolution, formatter idempotence, import-cycle limits |
| O9 | Server application model | Request/response types, dynamic handlers, middleware, validation, cookies, CORS, rate limiting, OpenAPI emission | Route contract tests, fuzzed request parser, auth-independent security headers and limits |
| O10 | Data platform | SQL fragment, SQLite and PostgreSQL adapters, schemas, prepared queries, migrations, connection pools and transactions | SQL injection corpus, migration replay, transaction rollback, adapter conformance |
| O11 | Browser platform | HTML component model, CSS tokens/scoping, server rendering, forms, client hydration, browser capability modules | Accessibility checks, XSS fixtures, deterministic SSR/hydration and browser tests |
| O12 | Identity and realtime | Auth/session contracts, policy engine, CSRF, WebSocket and SSE, typed events, backpressure | Permission matrix, session rotation, origin tests, message/resource limits |
| O13 | Toolchain and developer experience | Unified CLI, package manager, lockfile, LSP, debugger, profiler, test runner, source maps and diagnostics JSON | Clean-machine build, editor protocol tests, reproducible package resolution |
| O14 | Native production platform | Rust native compiler/runtime, optimized server, client bundle pipeline, deployment adapters, observability and release packaging | Differential IR conformance, load/security tests, SBOM, reproducible releases and staged rollout |

## Required command surface

The target CLI is one executable:

- opl check — parse, resolve, type-check and effect-check without running an application.
- opl fmt — canonical formatter.
- opl build — deterministic server/client artifacts.
- opl dev — local server, client rebuild and diagnostics.
- opl test — unit, integration, browser and contract tests.
- opl db plan|migrate|verify — explicit schema lifecycle.
- opl package add|remove|verify — locked dependency management.
- opl inspect — existing OPL v1 read-only driver/package inspection.
- opl serve — run a built application under a selected runtime profile.
- opl deploy plan|verify|publish — produce and validate deployment plans; credentials are supplied externally.

## Native target architecture

The native backend is the intended production execution platform. The current Python-hosted runtime is a compatibility/reference bridge only. The stable application IR is the boundary that allows a future Rust implementation to replace the host without changing OPL source semantics.

The backend should be split into frontend, type/effect checker, IR verifier, HTTP runtime, renderer, SQL adapters, identity/realtime adapters, package graph and deployment packager. Each adapter exposes a narrow ABI and owns its resource limits. unsafe code is prohibited in the safe core; any platform-specific unsafe boundary requires a separately audited crate and conformance suite.

## Definition of done for O14

- One OPL project can declare browser pages, server routes/actions, database schema/queries, auth policies and realtime channels.
- A single type checker validates shared records across client, server and database boundaries.
- A single lockfile and build graph produce deterministic server and browser artifacts.
- A single test command verifies unit, route, browser, SQL migration, auth and WebSocket contracts.
- A deployable package includes runtime manifest, health endpoint, dependency inventory, SBOM and provenance.
- No feature silently expands the OPL v1 inspection profile or removes its read-only guarantees.
