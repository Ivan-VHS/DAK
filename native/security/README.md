# DAK host-side agent sandbox

`dak-sandbox.py` is a Linux-host development wrapper. It starts a command through Bubblewrap with private PID, IPC, UTS and network namespaces, read-only `/usr`, fresh `/tmp` and `/run`, and one explicitly mounted workspace. It clears the child environment, refuses to run as root, applies CPU/address-space/file-size/process/file-descriptor limits and has no unsandboxed fallback.

Example:

```sh
python3 native/security/dak-sandbox.py \
  --workspace ./agent-work \
  --wall-seconds 180 \
  --cpu-seconds 60 \
  --memory-mib 2048 \
  -- python3 agent.py --task inspect
```

Use `--read-only` when the agent only needs to inspect files. Workspace write access is explicit and limited to that directory.

## Evaluated agent tasks

`dak-agent-workbench.py` adds a manifest-driven task/evaluation flow around the sandbox. It copies only allowlisted inputs into a disposable proposal workspace, runs the task command with bounded resources, then runs named evaluation commands against that workspace read-only. A passing report includes an SHA-256 inventory; the original source workspace is never modified and promotion is manual review only.

```sh
python3 native/security/dak-agent-workbench.py \
  --manifest native/security/agent-task.example.v1.json \
  --workspace ./your-project \
  --runs-dir ./agent-proposals
```

See [DAK Agent Workbench v1](../../docs/DAK_AGENT_WORKBENCH_V1.md), the [manifest schema](agent-task.schema.v1.json) and [example](agent-task.example.v1.json). This remains a host-side development tool; it does not enable inference or claim DAK-kernel enforcement.

## Security boundary

This is a Linux-host development sandbox, not a security boundary implemented by the DAK kernel. It depends on the host kernel's namespaces, Bubblewrap, filesystem permissions and resource limits. The wrapper fails closed if Bubblewrap is missing or cannot create the requested namespaces.

The current policy does not ship a custom seccomp allowlist, syscall broker, GPU/device access, network proxy, signed agent package format or remote attestation. It reduces accidental access by development agents; it is not a guarantee for executing hostile code with high-value secrets. Keep secrets outside the workspace and keep the host kernel and Bubblewrap updated.
