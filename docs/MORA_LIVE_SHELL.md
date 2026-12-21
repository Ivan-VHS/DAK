# Mora Live Shell — Reaper policy architecture

**Status:** Reaper policy slice implemented; native application adapters and kernel-owned execution remain separate milestones.  
**Owner:** DAK / Ivan-VHS.  
**Policy language:** Reaper `.rpr`.  
**Current presentation host:** Qt 6 Widgets / C++17, running as a host-native application.

## Purpose

Mora's geometric composition is a map of system capabilities, not a decorative layout. The live-shell model gives each visual region a bounded responsibility and routes its state through one versioned policy surface.

The current implementation adds a deterministic Reaper policy module at `duckos/ui/live_shell.rpr`. It validates contexts, object metadata operations, task lifecycle requests, command envelopes, typed stream routing, graph traversal and semantic state events. Its conformance suite runs on Reaper's tree-walk and VM engines.

A policy decision is not an OS side effect. The Qt host adapter still uses the host OS window manager; the DAK Stage 1 kernel does not launch a user desktop.

## Spatial composition → system responsibilities

### Central context orchestrator

The central geometric node is a context bundle, not an app grid. A context descriptor binds a work domain to a bounded set of applications, documents, services and streams.

Supported domains are `engineering`, `audio`, `drivers`, `creative`, `release` and `general`. Reaper selects a composition profile and rejects resources that are not linked to the current context. This makes "show the right tools" a checkable policy instead of a visual guess.

### Object inspector

The inspector accepts a typed object descriptor for files, sockets, samples, code, processes, repositories, configurations, drivers, windows and checkpoints. Inspection is read-only by default.

The only write operation admitted by this slice is user metadata (`label`, `tags`, `notes`, `color`) on a mutable, trusted or validated, non-system object with `object.metadata.write`. Host ACLs, process priority, device registers, signatures and other privileged properties are not exposed as metadata edits; those require a future native broker and operation-specific capabilities.

### Chronograph and process dispatcher

The chronograph validates a bounded task record and explicit lifecycle transitions. It can decide whether pause, resume, throttle, checkpoint or rollback may be requested, based on task state and named capabilities. A rollback requires a reversible task and a non-empty checkpoint identity.

The policy does not suspend a host process, change OS resource limits or restore memory. A native process service must implement those actions transactionally and publish confirmed outcomes before the UI reports success.

### Universal command bus

The command envelope accepts text, macro, keyboard, pointer, audio or media input modes, but only a finite intent vocabulary. It routes intents such as `context.open`, `app.open`, `object.inspect`, `build.start`, `profile.set`, `audio.route` and `graph.open` through explicit capabilities and user-session scope.

Arbitrary shell command strings are not an intent. Builds, audio routing and profile changes remain requests for their owning native service; the command bus does not run executable manifest strings or grant privilege.

Typed pipelines require matching source/destination stream types, distinct endpoints and bounded payloads. Cross-type conversion requires a separately declared adapter; it is never inferred.

### Dependency graph navigator

The graph model binds typed nodes to explicit relations such as `contains`, `depends-on`, `executes`, `observes`, `owns`, `publishes`, `consumes` and `routes-to`. Edges must resolve to known unique node IDs. Traversal is bounded to 256 nodes, 1,024 edges and depth 8.

A graph is a navigation/evidence surface. It does not grant access to the referenced object or authorize an operation represented by an edge.

## Shared state and semantic design tokens

Every published state event carries schema version, monotonic sequence, entity ID, semantic status, measured value/unit and monotonic timestamp. The policy rejects unknown status values, invalid sequence progression and ungranted publication.

Semantic accent mapping is centralized:

| State | Semantic accent | Meaning |
|---|---|---|
| idle / running | brand | ordinary operation |
| elevated / warning | warning | attention; non-destructive |
| critical / blocked / failed | danger | critical or denied |
| success | success | confirmed completion |
| unknown | muted | unavailable or unverified |

The Reaper theme contract adds an ochre warning token (`#D69E36`) while preserving DAK's existing brand gold and green/red/blue status meanings. Color is accompanied by text and state shape; color alone is not a status channel.

## Architecture and data flow

```text
Input adapters
  text / macro / keyboard / pointer / audio / media
                    |
                    v
             Command envelope
                    |
                    v
           Reaper policy decision
                    |
        +-----------+-----------+
        |           |           |
        v           v           v
    Context      Inspector   Chronograph
    bundle       metadata    task lifecycle
        |           |           |
        +-----------+-----------+
                    |
             Native service API
                    |
          authenticated capability broker
                    |
          prepare -> commit -> publish
                    |
          versioned shared state event
             /       |        \
            v        v         v
      Shell surfaces Timeline  Graph view
```

The transaction owner must authenticate the caller, resolve capabilities from trusted process state, validate the ABI, prepare changes, commit atomically and publish events only after commit. A UI preference or caller-supplied identity is not authority.

## Implementation status

| Slice | Status | Evidence / boundary |
|---|---|---|
| Context schema, profile selection, linked-resource admission | Implemented in Reaper policy | `live_shell.rpr` and conformance assertions |
| Typed object inspection and metadata-only write admission | Implemented in Reaper policy | Privileged permission edits explicitly denied |
| Task transitions, budget admission, pause/checkpoint/rollback decisions | Implemented in Reaper policy | Does not control host processes |
| Command envelope and typed stream routing | Implemented in Reaper policy | No arbitrary shell execution |
| Graph structure, dangling-edge rejection and traversal budgets | Implemented in Reaper policy | No implied object authority |
| Semantic state event and centralized accent mapping | Implemented in Reaper policy | Warning token added to theme contract |
| Native inspector / process / command / graph application windows | Not implemented in this slice | Requires focused Qt surfaces and service adapters |
| Authenticated DABI64/IPC, native Reaper runtime, kernel-owned window system | Planned | See `REAPER_DRIVEN_DUCK_SHELL_ROADMAP.md` |

## Verification

The Reaper contract workflow checks `duckos/ui/live_shell.rpr` and runs `tests/reaper/live_shell_policy_tests.rpr` on both tree-walk and VM engines. The test emits `DAK_LIVE_SHELL_POLICY:PASS` only after all assertions pass.

The policy tests establish deterministic decisions and schema bounds. They do not establish pixel rendering, process suspension, OS ACL changes, checkpoint storage, audio-device routing, GPU submission or kernel compositor behavior.

## Next native gates

1. Add separate Qt host windows for the inspector, chronograph, command bus and graph navigator. Keep each window a renderer/controller over explicit service state.
2. Introduce local service interfaces for read-only host inspection, process inventory, user metadata, command routing, resource samples and graph indexing.
3. Add an authenticated request envelope and DABI64 serializer before cross-process or kernel calls.
4. Implement checkpoint storage and process-control adapters only with atomicity, ownership, crash recovery and reversible-operation tests.
5. Replace the host adapter with the DAK-owned process/session/window/compositor stack only after kernel IPC, input, display and accessibility services exist.

No stage should be promoted from policy-only to implemented without integration tests against the owning native service.
