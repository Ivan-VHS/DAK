# C + GitHub Languages bridge — DAK adoption v1

**Owner:** Ivan-VHS/DAK  
**Shared authority:** [VHS C + GitHub Language Bridge v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/C_GITHUB_LANGUAGE_BRIDGE_V1.md)  
**Repository profile:** `.vhs/language-profile.v1.json`

## Rule

Every task that changes executable source code must include a meaningful C implementation anchor in a changed `.c` file and regression coverage. The primary language and any supporting languages are selected from the component's canonical owner and the actual changed source boundary.

The C implementation is an engineering anchor, not a transfer of product ownership. Keep the target's existing C11 or C17 setting, preserve hosted versus freestanding separation, and do not add empty stubs or duplicated business logic to meet a file-count rule.

## DAK language ownership

- **DAK** owns the operating system and all OS-specific source, tests, integrations, policy enforcement, boot, kernel, devices, drivers, services, shells, installer, updater and recovery.
- **Reaper** owns the language, compiler, runtime, standard library and reusable general-purpose language toolchain. DAK-owned `.rpr` files remain in DAK.
- **Pytyliki** owns bounded native mechanisms, processor/host supervision, target-specific services and low-level native operations. DAK owns the OS integration and enforcement policy around those mechanisms.
- Existing C++, Python, JavaScript, PowerShell, Bash and other compatibility surfaces remain until a separately verified migration proves behavior, ABI, numeric, resource, security and test parity.

## Select languages for each task

Before implementation, inspect:

1. DAK `AGENTS.md`, this document and `.vhs/language-profile.v1.json`;
2. the central VHS Language Work Router and the owner of the affected component;
3. actual source files, callers, tests and build configuration;
4. the current GitHub Linguist inventory from `GET https://api.github.com/repos/Ivan-VHS/DAK/languages`.

GitHub's language byte counts show the current repository language composition. They do not decide ownership, feature priority, runtime availability, adapter maturity or whether a language can safely compile/execute a component. Custom ecosystem languages must be selected using their canonical identifiers even when Linguist does not list them.

Use exactly one primary workstream and primary source language. Add supporting languages only for code, tests, adapters or build boundaries genuinely needed by the task. Every selected language must be represented in the task manifest.

## Task manifest and exemptions

For code changes, record the route in `.vhs/tasks/<task-id>.json` using the shared `vhs.task-language-plan.v1` schema. The manifest must match `Ivan-VHS/DAK`, name the primary workstream and primary language, include `c`, list all additional changed source languages and explain the selection.

Documentation-only, schema-only, configuration-only and static-data-only changes are exempt from the C file and code-task manifest requirements. Never create a fake C file for such work.

## Verification

A code task is not complete solely because its language plan validates. Run the affected C tests, the selected-language tests, repository build/CI and relevant integration checks. Preserve negative, malformed-input, boundary, ownership, ABI and resource-limit coverage. Report commands and results exactly. A host test, language parser, metadata entry or policy contract is not evidence of kernel enforcement or physical hardware support.

## Enforcement status

DAK's `.github/workflows/c-github-language-gate.yml` invokes the shared Reaper composite action pinned to an immutable commit SHA. On each pull request targeting `main`, it checks out the DAK diff, compiles the C17 validator, runs its native regression suite, obtains DAK's GitHub Languages API inventory and validates the changed source languages against one task manifest. Documentation/schema/configuration/static-data-only changes are exempt from the C source requirement.

The action currently points at commit `5012fc4c9ec5524d7dc53ca404e0b85d754f0d9b` from the companion Reaper PR. Keep the SHA immutable; update it only through a reviewed change after the shared action is updated and its own checks pass. The DAK workflow is therefore wired to a concrete implementation, not a copied validator or an assumed local executable.
