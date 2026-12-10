# DuckOS core services

The seven requested components are implemented as a small Python 3.10+ user-space
service package. It uses the Python standard library only.

Run commands from the repository root:

    PYTHONPATH=native/services python -m duckos_services status
    PYTHONPATH=native/services python -m duckos_services audio ports outputs
    PYTHONPATH=native/services python -m duckos_services theme audit --name high-contrast
    PYTHONPATH=native/services python -m duckos_services snapshot save --label "Before editing"
    PYTHONPATH=native/services python -m duckos_services po search snapshot
    PYTHONPATH=native/services python -m duckos_services shortcuts bind editor Ctrl+K po.open
    PYTHONPATH=native/services python -m duckos_services shortcuts dispatch Ctrl+K --context editor

Run tests:

    make -C native services-test

The default state directory is ~/.local/state/duckos; use the global
--state-dir option to select another directory.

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
  Only an allow-list of UI/session settings is accepted; user documents and
  application data are not copied.
- **Unify** owns the user-space settings file, profile changes, event bus and
  service command registry. The event bus is currently in-process, not a
  cross-process IPC daemon.

These services are not linked into the freestanding kernel. They are an
executable host-side foundation that can later be attached to the native
session manager and compositor through stable adapters.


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

Newsroom aggregates public RSS/Atom sources through a bounded, loopback-only
HTTP API. It is a user-space service, not a kernel component.

    PYTHONPATH=native/services python -m duckos_services news status
    PYTHONPATH=native/services python -m duckos_services news refresh
    PYTHONPATH=native/services python -m duckos_services news serve

The API uses trusted HTTPS feeds, host allow-lists, bounded request/response
sizes, a five-minute refresh schedule, and an atomic cache under the DuckOS state
directory. It does not fetch client-supplied URLs, expose a generic proxy, or
execute shell commands. Read docs/NEWSROOM.md for source attribution and API
details.
