# Duck ecosystem source import

**Scope:** Eight repositories pinned to their observed `main` revisions.

| Project | DAK path | Source commit | Import form | Tracked files |
|---|---|---|---|---:|
| Pytyliki | `ecosystem/Pytyliki` | `68b3787b0a2a` | git submodule | 1,783 |
| Reaper | `ecosystem/Reaper` | `94e2f1882380` | git submodule | 5,145 |
| OPlague | `ecosystem/OPlague` | `b7b541043422` | git submodule | 1,270 |
| VentuSample | `ecosystem/VentuSample` | `3a2fcb2fe1b6` | git submodule | 1,403 |
| Kaskad | `ecosystem/Kaskad` | `23a28b9b9a73` | git submodule | 1,030 |
| SAM | `ecosystem/SAM` | `a0f8013cb7be` | vendor snapshot | 605 |
| Potreby | `ecosystem/Potreby` | `bcc1328c1531` | vendor snapshot | 515 |
| DIND | `ecosystem/DIND` | `f8544c4324d9` | vendor snapshot | 205 |

Combined tree inventory: **11,956 tracked files**, **207.9 MB**, 1,718 directories. Tracked hidden files, tests, docs, assets and build definitions are in scope. Git history overhead and Git LFS objects are excluded.

SHA-256-format repositories (SAM, Potreby, DIND) cannot be represented as DAK's regular SHA-1 gitlinks. Their complete tracked trees are being vendored byte-for-byte under `ecosystem/<name>/` and pinned by source commit/tree hashes. The five SHA-1 repositories use gitlinks and retain their canonical upstream owners.

Checkout submodules with:
```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
git submodule status --recursive
```
Existing checkout: `git submodule sync --recursive && git submodule update --init --recursive`.

Domain boundaries: Duck owns OS/kernel/DABI64/Mora; Reaper owns language/compiler; Pytyliki owns CPU/host inspection; OPlague owns device/driver inspection; VentuSample alone owns audio/DSP; Kaskad owns mathematical claims and proofs; SAM owns merge control; Potreby is a user-space game; DIND produces deterministic Reaper work orders but does not itself render media.

**Kungen is excluded as a source repository.** Note that SAM's own current `.github/federation-repos.json` contains a Kungen automation allow-list entry; this separate SAM policy is unchanged by the Duck source integration and needs its own review if the user means global automation exclusion as well.

Limitations: no untracked files, secrets, other branches/tags or LFS binary payloads; a source pin is not proof of build, runtime, kernel privilege, device support, launchability or release readiness.
