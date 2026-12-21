# DAK host-side core services

The current service set is implemented as a small Python 3.10+ user-space package using the Python standard library. The module name `duckos_services` and default `duckos` state directory are historical compatibility identifiers retained by the current source. They do not describe a kernel namespace or change the canonical product name DAK.

Run commands from the repository root:

```sh
PYTHONPATH=native/services python -m duckos_services status
PYTHONPATH=native/services python -m duckos_services audio ports outputs
PYTHONPATH=native/services python -m duckos_services theme audit --name high-contrast
PYTHONPATH=native/services python -m duckos_services snapshot save --label "Before editing"
PYTHONPATH=native/services python -m duckos_services po search snapshot
PYTHONPATH=native/services python -m duckos_services shortcuts bind editor Ctrl+K po.open
PYTHONPATH=native/services python -m duckos_services shortcuts dispatch Ctrl+K --context editor
```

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

```sh
make -C native services-test
```

The default state directory is `~/.local/state/duckos`; use the global `--state-dir` option to select another directory.

## Component boundaries

- **Cockos** talks to PipeWire through pw-link. It lists ports and creates or
  removes graph links after validating both endpoints. Install PipeWire's command
  line tools to use audio routing. Effects, a DSP host, and a DuckOS kernel audio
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
  These are user-session checkpoints only. They do not capture the installed
  OS, kernel, system files, boot metadata, user documents or application data,
  and they cannot satisfy the system restore-point requirement for capsule
  migration. See docs/DAK_RESTORE_POINTS_V1.md.
  Only an allow-list of UI/session settings is accepted; user documents and
  application data are not copied.
- **Unify** owns the user-space settings file, profile changes, event bus and
  service command registry. The event bus is currently in-process, not a
  cross-process IPC daemon.

These services are not linked into the freestanding kernel. They are executable host-side components that may later connect to a native session manager and compositor through stable adapters.

## DAK-KV — Redis/Valkey-compatible local data service

DAK-KV is a bounded host user-space service that speaks RESP2 for the supported
command set. It is started independently; it is not compiled into the freestanding
kernel and does not imply that the current boot image can launch user processes.

Start it from the repository root:

    PYTHONPATH=native/services python -m duckos_services kv serve \
      --host 127.0.0.1 --port 6379 \
      --maxmemory 256MiB --eviction-policy noeviction \
      --durability everysec

Check status and write an explicit snapshot:

    PYTHONPATH=native/services python -m duckos_services kv status
    PYTHONPATH=native/services python -m duckos_services kv save

Use standard RESP2 clients for the implemented command subset:

    redis-cli -h 127.0.0.1 -p 6379 PING
    redis-cli -h 127.0.0.1 -p 6379 SET session:42 active EX 300
    redis-cli -h 127.0.0.1 -p 6379 GET session:42

Supported types are String, Hash, List, Set and ZSet. The initial command
surface includes GET/SET, MGET/MSET, DEL/EXISTS, INCR/DECR, EXPIRE/TTL,
hash/list/set/sorted-set operations, INFO, SAVE and BGSAVE. Persistence uses
CRC32-framed WAL records and atomic checksummed snapshots. Recovery skips records
already covered by the snapshot and truncates an incomplete or corrupt WAL tail.
The active-expiration worker and sampled memory eviction are bounded.

**Security and maturity:** the default listener is loopback-only. A non-loopback
bind requires the DAK_KV_PASSWORD environment variable (or another name passed
with --password-env). Do not expose the current service directly to an untrusted
network: native TLS/mTLS, per-user ACLs, replication/failover, RESP3, Streams,
cross-shard transactions and a C11 shared-nothing engine are not implemented.
A remote deployment needs a trusted TLS tunnel and firewall policy. DAK-KV is an
integrated host service, not a kernel subsystem; native service-supervisor and
authenticated kernel IPC binding remain future work.

## Newsroom — «Вечерний курьер»

Newsroom aggregates public RSS/Atom sources through a bounded, loopback-only HTTP API. It is a host-side service, not a kernel component.

```sh
PYTHONPATH=native/services python -m duckos_services news status
PYTHONPATH=native/services python -m duckos_services news refresh
PYTHONPATH=native/services python -m duckos_services news serve
```

The API uses trusted HTTPS feeds, host allow-lists, bounded request/response
sizes, a five-minute refresh schedule, and an atomic cache under the DuckOS state
directory. It does not fetch client-supplied URLs, expose a generic proxy, or
execute shell commands. Read docs/NEWSROOM.md for source attribution and API
details.

## IVHS Cloud Core

The internal cloud service foundation is under [`ivhs_cloud/`](ivhs_cloud/). It uses Reaper for policy/effect contracts and C11 for the native host. Build and run its contract tests from this directory's parent with `make -C native cloud-core-test`. The current adapter is SQLite-backed (not PostgreSQL-wire-compatible); native edge modules are trusted in-process code, not a sandbox.
