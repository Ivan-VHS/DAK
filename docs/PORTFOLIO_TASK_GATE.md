# DAK local portfolio task gate

The DAK gate makes repository participation inspectable without duplicating Reaper's portfolio coordination.

## Ownership

- DAK validates its own task record, source provenance, exact local check commands and every declared deliverable.
- Reaper remains the single global owner that checks the complete 13-repository work order and remote task records.
- A DAK task is `implemented` after its local deliverables and checks pass. It becomes `verified` only after the Reaper portfolio gate reports success.

## Local use

Run the focused regression suite:

```sh
python3 -m unittest discover -s tests -p 'test_portfolio_task_gate.py' -v
```

Validate the current task record:

```sh
python3 scripts/validate_portfolio_task.py --expected-repository Ivan-VHS/DAK
```

The validator uses only the Python standard library. It checks the task identifier, repository identity, substantive contribution, unique repository-relative deliverable paths, symlink/path escape safety, 40-character source commit, exact branch, passed local check receipts and the Reaper gate state.

## Failure behavior

The gate exits non-zero for malformed records, missing deliverables, missing/duplicate paths, path traversal, symlink escapes, omission markers, incomplete provenance, unpassed local checks or an unsupported status. It does not download, execute or trust task-supplied commands. The commands are evidence labels only; CI executes its own fixed commands.

This is a local participation gate, not proof of kernel, boot, driver, ABI or hardware functionality.
