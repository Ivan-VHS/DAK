# OPL Web preview

This example is the first executable OPL v2 application profile. It serves a small browser page, static assets and JSON endpoints.

## Run

From the repository root:

    python -m oplague.lang web-check examples/web/hello.opl
    python -m oplague.lang serve examples/web/hello.opl

Open http://127.0.0.1:8080.

## Preview capabilities

- HTTP GET and POST routes.
- Static assets under an explicit mount.
- HTML file response.
- JSON and text responses.
- Path parameters and query interpolation.
- Bounded JSON echo.
- Loopback-first server binding.

This is a development preview, not yet the production OPL runtime. Do not expose it directly to the public internet. TLS, persistent data, authentication, WebSockets and the native production backend are staged in the roadmap.
