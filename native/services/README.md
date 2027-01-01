# DAK core services

The core components are implemented as a small Python 3.10+ user-space service
package. Most services use the Python standard library only. The optional
**DuckID** identity adapter uses the separate Python 3.11+ DuckID package.
DuckID now provides both an independent local identity authority for native apps
and adapters for external OIDC providers such as GitLab, Google, Microsoft Entra
and self-hosted identity servers.

Install DuckID once on the machine when provider-backed identity is needed:

    # Windows
    py -3.11 -m pip install ./projects/duckid

    # Linux / macOS
    python3.11 -m pip install ./projects/duckid

Run commands from the repository root:

    PYTHONPATH=native/services python -m duckos_services status
    PYTHONPATH=native/services python -m duckos_services identity status
    PYTHONPATH=native/services python -m duckos_services identity whoami local
    PYTHONPATH=native/services python -m duckos_services identity app list
    PYTHONPATH=native/services python -m duckos_services identity whoami github
    PYTHONPATH=native/services python -m duckos_services audio ports outputs
    PYTHONPATH=native/services python -m duckos_services theme audit --name high-contrast
    PYTHONPATH=native/services python -m duckos_services snapshot save --label "Before editing"
    PYTHONPATH=native/services python -m duckos_services po search snapshot
    PYTHONPATH=native/services python -m duckos_services shortcuts bind editor Ctrl+K po.open
    PYTHONPATH=native/services python -m duckos_services shortcuts dispatch Ctrl+K --context editor

To configure a non-interactive GitHub App identity, first create a GitHub App,
install it on the selected repositories, and generate its private key. Then
import it once into the OS credential manager:

    duckos-services identity configure github-app --app-id 123456 --installation-id 789012 --private-key-file "$HOME/Downloads/duckid-app.private-key.pem"

Alternatively use the user-attributed OAuth device flow:

    duckos-services identity login github

Initialize the independent local identity and register an app once:

    python -m pip install ./projects/duckid
    python -m duckid.cli init --name "Ivan"
    python -m duckid.cli app register --name Mora --redirect-uri http://127.0.0.1:43123/callback --scope openid profile

Native Duck applications can use either the in-memory local identity SDK or an external provider token bridge:

    from duckos_services.identity import get_local_access_token, get_access_token

    local_token = get_local_access_token("YOUR_DUCK_CLIENT_ID", "http://127.0.0.1:43123/callback")
    github_token = get_access_token("github")

Never print or persist the returned token. It is an in-memory capability for
trusted applications. DuckID fails closed if no secure OS credential store is
available; there is no plaintext fallback.

Run tests:

    make -C native services-test

The default state directory is ~/.local/state/dak (existing ~/.local/state/duckos is retained as an upgrade fallback); use the global
--state-dir option to select another directory.

## Component boundaries

- **Cockos** talks to PipeWire through pw-link. It lists ports and creates or
  removes graph links after validating both endpoints. Install PipeWire's command
  line tools to use audio routing. Effects, a DSP host, and a DAK kernel audio
  driver are not part of this first adapter.
- **Kavun** calculates bounded logical-pixel rectangles for main/stack, columns,
  grid, and floating layouts. A compositor adapter must still apply those
  rectangles to Wayland surfaces.
- **Ka-bon** normalizes keyboard chords, resolves active-context bindings, and
  rejects actions outside a fixed allow-list. An evdev/libinput seat adapter is
  still required for system-wide input capture.
- **Gloverty** provides semantic dark, light, and high-contrast palettes plus a
  WCAG-style contrast audit. The browser preview still has its own CSS theme.
- **Po** searches registered commands. It never interprets text as a shell
  command, and commands marked destructive require an explicit confirmation.
- **Illidia** atomically stores versioned, SHA-256 checked session snapshots.
  Only an allow-list of UI/session settings is accepted; user documents and
  application data are not copied.
- **Unify** owns the user-space settings file, profile changes, event bus and
  service command registry. The event bus is currently in-process, not a
  cross-process IPC daemon.
- **DuckID** provides one provider identity for trusted native apps and
  integrated tools. GitHub App installation mode supports non-interactive
  automation; OAuth device flow is available when actions must be attributed to
  a human user. GitLab, Google, Microsoft and other provider adapters still
  require their own supported integrations.

These services are not linked into the freestanding kernel. They are an
executable host-side foundation that can later be attached to the native
session manager and compositor through stable adapters.

## Newsroom — «Вечерний курьер»

Newsroom aggregates public RSS/Atom sources through a bounded, loopback-only
HTTP API. It is a user-space service, not a kernel component.

    PYTHONPATH=native/services python -m dak_services news status
    PYTHONPATH=native/services python -m dak_services news refresh
    PYTHONPATH=native/services python -m dak_services news serve

The API uses trusted HTTPS feeds, host allow-lists, bounded request/response
sizes, a five-minute refresh schedule, and an atomic cache under the DAK state
directory. It does not fetch client-supplied URLs, expose a generic proxy, or
execute shell commands. Read docs/NEWSROOM.md for source attribution and API
details.
