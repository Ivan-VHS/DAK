# DAK Neuro Code Improvement v1

**Status:** host-side model-backed reviewer; provider credentials and model selection are operator-configured.  
**Owner:** DAK repository.  
**Boundary:** developer tooling only. This is not a kernel service, privileged OS agent, compiler or autonomous merge bot.

## Purpose

DAK Neuro Improve reviews committed source changes through an explicitly configured OpenAI-compatible chat-completions endpoint. It returns structured findings and, where justified, a unified diff proposal. It never executes model-generated commands, writes files during analysis, commits, approves pull requests or merges branches.

The implementation has three parts:

1. **agent/neuro_improve.py** is the host-side Git/HTTPS adapter. It enumerates committed changed files, reads Git blobs, redacts common secret patterns, enforces context limits and validates model output.
2. **dak_neuro_policy** is a C11 shared library. It performs allocation-free source path, file type and resource admission. Protected DAK areas are findings-only; generated/dependency paths and unsupported input are rejected.
3. **.github/workflows/neuro-code-improvement.yml** runs after trusted pushes to main or by manual dispatch. It stores a JSON proposal as a workflow artifact for review.

## Scope and safety

- Only committed additions and modifications from a three-dot Git diff are considered. Deleted files, renames, submodules and binary data are not submitted.
- The source allowlist is .c, .h, .cc, .cpp, .hpp, .py, .js, .mjs, .ts, .tsx and .rpr.
- Limits: 24 files per scan, 64 KiB per file, 192 KiB combined context, 64 KiB patch, 160 KiB provider response and 30 findings.
- .git, build/dependency/generated directories and non-source files are excluded.
- Paths under kernel/, boot/, foundation/, native/, drivers/, firmware/, .github/, .vhs/, ecosystem/, projects/, aur/, syscall/ and desktop-native/ are findings-only. The model cannot propose patches for these protected areas.
- Common token formats, secret assignments and PEM private-key blocks are redacted before provider submission. Redaction is defense in depth, not a guarantee that arbitrary proprietary or confidential content is safe to send.
- Remote provider endpoints must use HTTPS. Plain HTTP is permitted only for a loopback model server. No provider call occurs until the operator configures endpoint, model and API key.
- Source text is passed to the provider as untrusted data. The response must be bounded JSON. No tool call, shell command or model-authored script is executed.
- Proposals can modify existing allowlisted source files only. New files, deletions, renames, copies, mode changes, symlink changes, binary patches and protected-area patches are rejected. Git apply check validates patch context before a proposal is saved.
- Applying a proposal is a separate local operation. The operator must supply the exact SHA-256 printed by propose; the repository HEAD must still match the recorded base commit and the tracked working tree/index must be clean. Application changes the working tree only and creates no commit.
- Passing proposal validation is not evidence that a patch is correct. The normal DAK tests, CI and human review remain mandatory.

## Build the native gate

From the repository root:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build --target dak_neuro_policy
ctest --test-dir build -R dak-neuro-policy-contracts --output-on-failure
~~~

The shared library is placed under build/neuro/lib on Linux/macOS and build/neuro/bin on Windows. The Python adapter discovers normal CMake output automatically. Set DAK_NEURO_GATE_LIBRARY if the library is stored elsewhere.

## Configure a model provider

Set these variables in a local shell or in the repository's GitHub Actions settings:

- **DAK_NEURO_ENDPOINT:** complete OpenAI-compatible chat-completions URL, such as https://api.openai.com/v1/chat/completions or a loopback model-server URL.
- **DAK_NEURO_MODEL:** provider model identifier.
- **DAK_NEURO_API_KEY:** provider credential. Store it in a secret manager; never commit it or put it in workflow YAML or shell history.

Review the provider's data-processing and retention terms before enabling remote analysis. Each eligible changed source file is included in the model request after redaction and budget checks.

## Run locally

~~~sh
python agent/neuro_improve.py propose \
  --root . \
  --base-ref origin/main \
  --output build/neuro/neuro-proposal.json
~~~

The command writes a JSON proposal and prints its exact patch SHA-256. After reviewing the summary, findings and diff, apply it with:

~~~sh
python agent/neuro_improve.py apply \
  --root . \
  --proposal build/neuro/neuro-proposal.json \
  --confirm-sha256 <exact-patch-sha256>
~~~

Run the full relevant repository tests after applying a patch, then review the working-tree diff before committing.

## Automatic GitHub workflow

The workflow runs only for pushes to main and manual dispatch. Configure the DAK_NEURO_API_KEY repository secret and the DAK_NEURO_ENDPOINT / DAK_NEURO_MODEL repository variables. With no API-key secret, the workflow records a skip and sends no source to a provider. A successful run uploads neuro-proposal.json as an artifact. It never writes to a branch, posts a review, approves a PR or merges changes. It intentionally does not run on pull-request code with provider secrets.

## CLI contract

~~~text
propose --root PATH --base-ref REF [--tool-root PATH] [--output PATH]
       [--endpoint URL] [--model ID] [--gate-library PATH]
apply --root PATH --proposal FILE --confirm-sha256 HEX
     [--tool-root PATH] [--gate-library PATH]
~~~

Exit status 0 means the requested local operation completed. Exit status 2 means configuration, input or validation failed. A successful propose creates a proposal; it does not certify that the proposed code passes tests.

## Current limitations

- Provider quality depends on the configured model and its response compatibility. DAK does not bundle a model and does not train or fine-tune one.
- Redaction uses bounded pattern matching and cannot guarantee removal of all sensitive values. Review data-sharing settings before enabling a remote endpoint.
- Analysis is limited to committed changed source files and may report a truncated scan when the configured per-run budgets are reached.
- Protected system areas are findings-only and require review by an engineer familiar with the relevant boot, ABI, memory, driver and kernel contracts.
- The GitHub workflow produces an artifact only. Human review, local tests, CI and branch protection remain mandatory.
