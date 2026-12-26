# DAK Agent Workbench v1

**Status:** host-side implementation, using the existing Linux Bubblewrap sandbox. It is not a kernel agent runtime and does not enable model inference.

## Why this exists

The Workbench adds an evaluation and proposal layer around `native/security/dak-sandbox.py`. It gives an agent task a declared input set, bounded execution budget, at least one evaluation command and a reproducible output inventory. It follows the current engineering direction of bounded agent workflows and eval-driven development without introducing an unrestricted autonomous system.

## Guarantees and boundaries

- Only manifest-listed inputs are copied into a fresh disposable workspace.
- `.git`, common credential locations, private-key files, symlinks and special files are rejected from the input set.
- The source workspace is never mounted into the sandbox and is never modified by the Workbench.
- Commands are argv arrays; the Workbench does not concatenate them into a shell command.
- Every command is delegated to `dak-sandbox.py`; Bubblewrap is required and there is no unsandboxed fallback.
- The existing wrapper uses private namespaces, including a private network namespace, read-only system binaries and explicit CPU, memory, file-size, process and descriptor limits.
- Evaluation commands run with the proposal workspace mounted read-only.
- A run is `passed` only when the task exits successfully, every declared evaluation exits successfully and the output inventory remains within bounds.
- The report records exit codes and SHA-256 hashes, not stdout/stderr contents.
- Outputs remain in a separate proposal directory. Promotion is manual review only; there is no automatic copy-back, commit, package install or privileged action.

The security boundary is the host Linux kernel plus Bubblewrap. This host-side tool does not claim DAK-kernel enforcement, a custom seccomp policy, remote attestation, GPU isolation or hostile-code containment equivalent to a dedicated VM. Do not place secrets in the allowlisted input tree.

## Manifest

See `native/security/agent-task.schema.v1.json`. A task manifest must include:

- `task_id`: stable lowercase identifier;
- `inputs`: explicit relative file/directory allowlist;
- `command`: argv array for the agent or build task;
- `checks`: one or more named argv evaluation commands;
- `limits`: optional bounded CPU, memory, wall-time, file-size and process limits.

Example:

```json
{
  "schema": "dak.agent-task.v1",
  "task_id": "lint-and-test",
  "description": "Run a bounded repository check in a disposable copy.",
  "inputs": ["src", "tests", "pyproject.toml"],
  "command": ["python3", "-m", "ruff", "check", "src"],
  "checks": [
    { "name": "unit-tests", "command": ["python3", "-m", "unittest", "discover", "-s", "tests"] }
  ],
  "limits": {
    "wall_seconds": 300,
    "cpu_seconds": 120,
    "memory_mib": 2048,
    "file_size_mib": 256,
    "process_count": 32
  }
}
```

## Run

```sh
python3 native/security/dak-agent-workbench.py \
  --manifest ./agent-task.json \
  --workspace ./your-project \
  --runs-dir ./agent-proposals
```

The command prints the report path and proposal workspace. The run folder contains:

- `workspace/` — the disposable result, suitable for a manual diff/review;
- `report.json` — task status, evaluation exit codes, limits and SHA-256 output inventory.

Exit codes: `0` passed, `1` task/evaluation failed, `2` invalid manifest or preparation failure.

## Maturity

| Capability | Status |
|---|---|
| Manifest validation and bounded resource profiles | Implemented |
| Input allowlist, symlink/special-file rejection | Implemented |
| Disposable workspace with no automatic copy-back | Implemented |
| Bubblewrap wrapper integration | Implemented; host-dependent |
| Read-only evaluation pass | Implemented; host-dependent |
| SHA-256 output inventory | Implemented |
| DAK-kernel sandbox enforcement | Not implemented |
| Local model inference or model routing | Not implemented |
| Automatic promotion/merge/install | Intentionally not implemented |

A successful host-side run is evidence only for the tested Linux host, Bubblewrap version, manifest and commands.
