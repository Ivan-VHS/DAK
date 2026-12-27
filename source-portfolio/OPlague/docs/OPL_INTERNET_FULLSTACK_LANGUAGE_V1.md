# OPL Internet Fullstack Language v1

**Status:** OPL Web v2 preview implemented; the complete fullstack surface is specified and staged.  
**Language identity:** OPL (OPlague Language).  
**Source:** .opl · **Application profile:** oplague 2; · **Inspection profile:** oplague 1;  
**Compatibility rule:** v1 inspection programs retain their current grammar, IR and read-only semantics.

## 1. Purpose

OPL is evolving from a domain-specific inspection language into a unified application language for web products. The target is one typed source model spanning browser-facing interfaces, server logic, HTTP APIs, data contracts, persistence, realtime communication, tests, builds and deployment.

OPL is not a syntax skin for JavaScript, TypeScript, Python, SQL or HTML. Those concerns become explicit language domains with a shared type system, intermediate representation, diagnostics and build graph. Existing OPlague hardware inspection remains a separate effect profile and cannot inherit web capabilities.

The current preview is a real, deliberately bounded vertical slice: application declarations, loopback-first HTTP server, literal and parameterized routes, JSON/text/file responses, bounded JSON echo, static assets and a development CLI. Database writes, authentication, WebSockets, general server actions, browser hydration, production serving and a native compiler are roadmap items, not claims of completed functionality.

## 2. Two profiles, one language family

| Source header | Profile | Permitted effects |
|---|---|---|
| oplague 1; | Inspection | Workspace-confined reads, bounded inspection adapters, explicit report output |
| oplague 2; | Internet application | Declared HTTP listener, bounded request reads, declared static-file reads and application capabilities explicitly enabled by the manifest |

The compiler must reject an unknown major version. OPL v1 cannot import OPL v2 modules, and OPL v2 cannot silently elevate an inspection plan's effects. Shared types and tooling may be reused, but effect manifests are profile-specific.

## 3. Fullstack language surface

The target language has the following first-class domains. Each domain compiles into the same typed OPL application IR.

### 3.1 Modules and packages

- Namespaced modules with explicit imports and exported declarations.
- A lockfile containing exact package versions, content digests and source identities.
- Reproducible dependency resolution with no implicit install during compilation.
- Workspace-confined imports by default; signed/verified registry sources are an opt-in package capability.
- Cyclic import detection and bounded module graph depth.

### 3.2 Types and server logic

- Bool, Int, Float, Decimal, String, Bytes, Date, DateTime, Duration, Uuid, Json, Unit, Option<T>, Result<T, E>, arrays, tuples, records, enums and generics.
- Functions with explicit parameters, return types, visibility and effect signatures.
- Pattern matching, bounded iteration, structured error propagation and exhaustive enum handling.
- Immutable values by default; mutable state requires a local declaration and visible ownership.
- No ambient shell, process, filesystem, network or environment access. Effects are imported from explicit capability modules.
- Deterministic pure functions can be evaluated at compile time; server actions execute only inside the application runtime.

### 3.3 Browser UI

- Native page, component, layout, form and style declarations.
- Typed properties, slots, events, accessibility labels and keyboard semantics.
- Server-rendered HTML with hydration islands and client-only components where declared.
- Route-aware navigation, form actions, pending/error states and progressive enhancement.
- CSS tokens, responsive constraints, theme variables and scoped component styles.
- Browser APIs are capability modules; storage, clipboard, camera and location are never ambient privileges.
- HTML output is escaped by default. Raw HTML requires an explicit trusted/sanitized value.

### 3.4 HTTP and API

- Typed routes for GET, HEAD, POST, PUT, PATCH, DELETE and OPTIONS.
- Static, parameterized and versioned routes with compile-time conflict detection.
- Request/response types, headers, cookies, query values, path parameters and validated bodies.
- JSON, HTML, text, file, stream and redirect response types.
- OpenAPI-compatible schema emission from the same route/type declarations.
- Middleware for request IDs, tracing, CORS, compression, rate limits, security headers and structured logging.
- Timeouts, body limits, header limits and concurrency limits are part of the route/application contract.

### 3.5 Data and SQL

- Schema declarations compile to versioned migration plans.
- SQL is a dedicated typed language fragment with prepared parameters; string concatenation is not a query-parameter mechanism.
- PostgreSQL and SQLite adapters share typed query/result contracts; other adapters must pass the same conformance suite.
- Transactions, isolation policy, connection pools, pagination and migration checks are explicit.
- Query result fields are statically checked when schema metadata is available.
- Secrets and connection strings are supplied at runtime through named secret capabilities and are never embedded in source or reports.

### 3.6 Realtime

- WebSocket endpoints with typed inbound/outbound message enums.
- Explicit origin checks, authentication, message-size limits, heartbeat and backpressure policies.
- Server-sent events for one-way event streams.
- Disconnect and reconnect semantics are explicit; the runtime does not promise exactly-once delivery.

### 3.7 Identity and security

- Authentication providers and session stores are declared capabilities.
- Authorization rules use typed principals, roles and resource predicates.
- CSRF protection is required for cookie-authenticated state changes.
- Passwords are never handled by custom cryptographic primitives in OPL source; approved password-hashing adapters own that boundary.
- Output encoding, request validation, secure cookies, secret redaction and audit events are default contracts.
- No eval, dynamic host-code loading, unrestricted reflection or arbitrary shell escape hatch.

### 3.8 Testing and operations

- Unit, integration, route, schema, browser and contract test declarations.
- Deterministic fixtures, fake clocks and in-memory test adapters.
- Build profiles for development, test, production and offline/reproducible output.
- Source maps, diagnostics JSON, formatter, language server, debugger protocol and profiler hooks.
- Deployment targets describe artifacts and health checks; deployment credentials remain in the external execution environment.

## 4. Implemented OPL Web preview syntax

    oplague 2;

    application "hello-web" {
        server {
            bind "127.0.0.1";
            port 8080;
            max_request_bytes 1048576;
            public false;
        }

        static "/assets" from "public/assets";

        route GET "/" {
            file "public/index.html" as "text/html; charset=utf-8" status 200;
        }

        route GET "/api/health" {
            json "{\"ok\":true,\"language\":\"OPL\"}" status 200;
        }

        route GET "/api/hello/:name" {
            json "{\"hello\":\"{{param.name}}\",\"source\":\"{{query.from}}\"}" status 200;
        }

        route POST "/api/echo" {
            echo json status 200;
        }
    }

### Preview grammar and behavior

- Exactly one application declaration and one server block.
- bind, port, max_request_bytes and public are explicit server settings.
- Non-loopback bind addresses require public true.
- Static mounts and file responses are relative to the source workspace; traversal and symlinks are rejected.
- Routes use literal paths or :identifier path segments.
- text, json, echo json, file and same-origin redirect are the implemented response actions.
- JSON literals reject duplicate keys and non-finite numbers.
- {{param.name}}, {{query.name}}, {{request.method}} and {{request.path}} are the only interpolation forms in this preview.
- Requests and responses have compiled size limits; transfer-encoded request bodies are rejected.
- The preview server emits security headers and is intended for local development or controlled testing, not direct production exposure.

Run the example:

    python -m oplague.lang web-check examples/web/hello.opl
    python -m oplague.lang serve examples/web/hello.opl

The preview uses the repository's current Python-hosted reference implementation. This is an implementation bridge, not the intended final OPL runtime or an assertion that Python is the language users write.

## 5. Canonical compilation pipeline

    OPL source
       |
       v
    lexer + parser
       |
       v
    module resolver
       |
       v
    type checker + schema resolver
       |
       v
    effect / capability checker
       |
       v
    typed application AST
       |
       v
    OPL Application IR (stable, versioned)
       |
       +------> server runtime
       +------> browser renderer / client bundle
       +------> SQL schema + query plans
       +------> OpenAPI + source maps
       +------> test graph
       +------> deployable artifacts

The IR is canonical and backend-neutral. It carries source spans, stable symbol IDs, type references, capability manifests, route contracts, schema versions, resource limits and deterministic build inputs. It is data with validated opcodes, not arbitrary host bytecode.

## 6. Effect system

Every program declares capabilities from a closed catalogue. The compiler rejects effects not present in the application manifest.

| Effect | Example capability | Default |
|---|---|---|
| HTTP listen | net.listen.loopback | Enabled for web profile |
| Public listen | net.listen.public | Explicit opt-in |
| Incoming request body | net.request.read | Bounded |
| Static assets | fs.static.read | Declared mount only |
| Database access | db.connect.adapter | Disabled until declared |
| Secret retrieval | secret.read.name | Disabled until declared |
| Browser storage | browser.storage | Disabled until declared |
| WebSocket | net.websocket.listen | Disabled until declared |
| Process execution | process.exec | Forbidden in safe application profile |
| Driver/device mutation | — | Forbidden in every OPlague profile |

The inspection profile remains read-only. Internet application capabilities do not grant access to device installation, driver loading or hardware mutation.

## 7. Security and reliability invariants

- Validate source size, token count, AST depth, import graph size and generated artifact size.
- Normalize and validate route paths before matching.
- Resolve file paths under an explicit application root and reject symlink traversal.
- Bound request bodies, response bodies, header counts, query-field counts, concurrency and execution time.
- Use prepared SQL parameters and explicit transaction boundaries.
- Authenticate before authorization; deny by default.
- Escape HTML and JavaScript contexts separately.
- Never expose stack traces, filesystem paths, environment variables, tokens or SQL connection details in user responses.
- Keep unknown and unsupported behavior explicit; never invent an allow decision.
- Deterministic builds record compiler version, IR version, dependency digests and target profile.
- Network listeners default to loopback. Production TLS terminates in a declared, auditable deployment boundary.

## 8. Compatibility and migration

- Existing .opl files beginning with oplague 1; continue to compile with the v1 parser, v1 IR and read-only runtime.
- New application files begin with oplague 2;.
- v1 keywords, field types and report JSON are not silently reinterpreted.
- Shared standard-library namespaces are versioned and imported explicitly.
- Any incompatible grammar or IR change increments the major schema version and ships a migration note.
- Existing driver and package inspection adapters remain the only owners of their evidence formats.

## 9. Maturity labels

The repository must distinguish implemented, preview, specified, planned and forbidden. A language feature is implemented only after parser, typed IR, runtime, positive/negative tests, security limits and CI are present. A syntax example or architecture document alone is not implementation evidence.

The current OPL Web preview is intentionally narrow. The complete Internet Fullstack target is the specification and delivery contract for the O7–O14 roadmap, not a claim that all stages are already complete.
