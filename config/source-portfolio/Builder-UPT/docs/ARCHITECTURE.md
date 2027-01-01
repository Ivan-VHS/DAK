# Builder-UPT architecture

## Product boundary

Builder-UPT is a local build orchestration and packaging workbench. It does not compile source code itself; it detects project types, validates a declarative plan, invokes explicitly declared local toolchains, collects evidence, verifies declared output files by path and SHA-256, and packages approved outputs.

## Main layers

1. **Project discovery** — identifies CMake, Cargo, .NET, Go, Python, Node, Java, and Make markers and inventories local tools.
2. **Manifest contract** — `builder-upt.json` is the source of truth for project identity, target maturity, steps, argv, dependencies, timeouts, and expected artifacts.
3. **Planner** — stable topological ordering, duplicate/missing edge rejection, cycle detection, and a plan-only result. This keeps the core Reaper planner semantics intact.
4. **Execution broker** — local only; direct argv, no shell by default, explicit `--yes`/GUI confirmation, cleaned environment, bounded command size and timeouts, logs, and structured receipt.
5. **Output and packaging** — output is kept outside the selected source tree; ZIP packaging excludes VCS, build caches, credentials, private keys and environment files; every packaged file gets a SHA-256 manifest entry.
6. **Desktop workbench** — native Tk GUI: source overview, toolchain matrix, release control and execution console. No HTML/CSS frontend.

## Build graph

Each target declares steps:

```json
{
  "step_id": "compile",
  "dependencies": ["configure"],
  "toolchain": "cmake",
  "argv": ["cmake", "--build", "{output}", "--config", "Release"],
  "timeout_seconds": 3600
}
```

`{output}` is the only interpolated variable. The planner does not launch processes. Execution happens only after a separate explicit confirmation.

## Error codes

- `BUILDER-E001` duplicate step identifiers
- `BUILDER-E002` dependency cycle / unresolved edge
- `BUILDER-E003` missing project ID
- `BUILDER-E004` missing target ID
- `BUILDER-E005` empty build graph
- `BUILDER-E006` unresolved dependency
- `BUILDER-E010` project discovery/access
- `BUILDER-E020` manifest validation
- `BUILDER-E030` planning
- `BUILDER-E040` execution
- `BUILDER-E050` safety policy
- `BUILDER-E060` packaging

## Security posture

Execution is opt-in and local. There is no network command, privilege escalation, shell pipeline, automatic system-wide installation, automatic code signing or automatic publication. Release signing, attestation and package-manager publication require separately configured credentials and review. Unknown project types remain unsupported instead of being guessed.
