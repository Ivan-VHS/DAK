# DAK live repository synchronization v1

## Purpose

DAK periodically mirrors the live Git repository into a local bare Git database and publishes a machine-readable catalog. The mirror contains the objects reachable from every discovered remote branch and every currently open pull request. The catalog records each branch head, open PR head, commit count, and a short recent-history preview. The complete commit graph remains available locally in the bare repository.

This makes new branch commits and open PR revisions immediately discoverable to DAK services and UI surfaces without treating an arbitrary Git ref as a trusted operating-system release.

## Runtime

Install the project package so the console entry point is available:

    python -m pip install .
    dak-repository-sync --sync-once
    dak-repository-sync --status

The default state directory is /var/lib/dak-repository-sync. It contains:

- repository.git — bare Git mirror with remote branch and open-PR refs;
- catalog.json — atomically replaced index of branch heads, commit history and PR metadata;
- sync.lock — prevents overlapping sync jobs.

An optional read-only GitHub token may be supplied as GITHUB_TOKEN through the protected service environment file. It is not written to the catalog.

## systemd

Install the two units from systemd/ and enable the timer:

    sudo install -D -m 0644 systemd/dak-repository-sync.service /etc/systemd/system/dak-repository-sync.service
    sudo install -D -m 0644 systemd/dak-repository-sync.timer /etc/systemd/system/dak-repository-sync.timer
    sudo systemctl daemon-reload
    sudo systemctl enable --now dak-repository-sync.timer
    sudo systemctl start dak-repository-sync.service
    dak-repository-sync --status

The timer performs an initial sync after boot and refreshes every 15 minutes. The service uses a dynamic unprivileged identity and can write only to its state directory.

## Revision semantics

- A branch is represented by its current remote HEAD. Every commit reachable from that HEAD is stored in the local Git object graph; the catalog provides a compact recent-history preview.
- An open PR is fetched from GitHub's pull-request head ref. Its exact API SHA must match the fetched Git ref or the sync is rejected and retried on the next run.
- Draft and non-draft PRs are both indexed. A draft PR remains a candidate; it is not promoted to the stable branch.
- A closed PR disappears from the open-PR catalog and its pull ref is removed from the mirror.
- The default branch is identified as the stable source candidate, not as an installed binary release.

## Trust and activation boundary

The synchronizer is an ingestion/indexing service. It does not merge PRs, run repository scripts, invoke Git hooks, initialize submodules, install drivers, execute remote instructions, or write the active system slot. Repository source is data until an isolated builder and a qualified package/slot installer accept it.

The existing background-update policy requires signed artifacts, expected repository/workflow identity, atomic inactive-slot staging, health confirmation and rollback. The repository profile still marks its native A/B slot writer as pending. Therefore this implementation makes all refs and commit objects locally available immediately, while automatic activation into the running kernel/root filesystem remains disabled until that native A/B and boot-health path exists. This is intentional: a branch or open PR can change boot code and must not silently replace a working system.

## Validation

Run:

    PYTHONPATH=python python -m unittest discover -s tests -p 'test_repository_sync.py' -v
    PYTHONPATH=python python -m py_compile python/dak/repository_sync.py

The dedicated GitHub Actions workflow runs the same focused checks for changes to the synchronizer, policy, tests and systemd units.
