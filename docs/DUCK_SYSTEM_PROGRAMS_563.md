# Duck system programs — 563 Reaper applets and host handlers

## Installed command surface

Duck exposes 563 unique command names across 24 categories. The Reaper catalogue remains the control-plane registry; the Python host broker provides the effectful execution plane.

- Reaper source: `DAK/userland/system_programs.rpr`
- Source catalogue: `catalogs/system-programs.v1.json`
- Installed manifest: `/usr/share/duck/system-programs.v1.json`
- Default policy: `/etc/dak/system-programs-policy.json`
- Host broker: `dak/system_programs/broker.py`
- CLI entry point: `duck-system`
- Runtime applet links: `/usr/local/bin/<applet>`

## Execution model

Each catalogue name enters the same validated dispatch path. The broker resolves it to one of three backends:

1. **Native Reaper applets:** `true`, `false`, `help`, and `version`.
2. **Host utility/service providers:** installed Linux executables such as coreutils, procps, iproute2, systemd, apt/dpkg, storage, network, diagnostics, container and virtualization tools. A small explicit adapter table translates Duck aliases such as `svc-start`, `pkg-add`, `ip-neigh`, and `ping6` to the corresponding native tool and fixed subcommand.
3. **Small in-process host adapters:** `meminfo`, `memory-pressure`, `oomscore`, `healthctl`, `statusctl`, `reportctl`, `sysinfo-snapshot`, `metrics`, `metricctl`, and safe archive-based `backup`/`snapshot`/`checkpoint`. Snapshot archives are written to a same-directory temporary file, flushed and fsynced, then published with an atomic no-overwrite link.

Commands are started with a validated argument vector and `shell=False`; no shell interpolation occurs. Child processes run with the invoking user's UID and a reduced environment. Command count, argument count, argument size, and execution time are bounded. If an external provider is not installed, the broker returns exit status 127 with a provider-unavailable diagnostic rather than claiming the operation succeeded.

## Privilege policy

The image installs a default-deny policy at `/etc/dak/system-programs-policy.json`. Ordinary commands use the invoking user's Linux permissions. System-level operations (for example package mutation, account administration, mounting, device configuration, boot changes and power control) are additionally gated by all of the following:

- the catalogue marks the applet as privileged;
- the caller is root;
- `allow_privileged` is explicitly enabled by an administrator;
- the command name is in `privileged_commands`;
- its capability is in `allowed_capabilities`.

The shipped image leaves `allow_privileged=false` and `privileged_commands=[]`. This is intentional: the broker is not a setuid helper and does not silently elevate an ordinary session.

## Usage

```sh
duck-system --list
duck-system info ls
duck-system ls -la
duck-system healthctl
duck-system meminfo
duck-system snapshot /home/user/Documents /home/user/Documents.tar.gz

# Direct multicall links are also installed:
ls -la
ps -ef
ip-neigh show
svc-status NetworkManager
```

Some names are shell builtins or shell control words (`alias`, `jobs`, `exec`, `bg`, `fg`, `disown`, `logout`). The broker identifies these as shell-context operations rather than pretending they can manipulate another process's shell job table.

## Live image integration

`tools/build-live-image.sh` now uses the repository's existing DAK package list and chroot hook. The hook installs the Python project, catalogue, Reaper source, default policy and 563 multicall links into the live root filesystem. The package list provides common Linux command providers; optional specialist tools not present in the selected distribution remain explicitly unavailable until their provider package is added.

## Verification

```sh
python tools/validate_system_program_catalog.py
python -m compileall -q dak/system_programs
python -m unittest discover -s tests -p "test_system_program_broker.py" -v
PYTHONPATH=projects/reaper python -m reaper --check DAK/userland/system_programs.rpr
PYTHONPATH=projects/reaper python -m reaper tests/reaper/system_program_catalog_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm tests/reaper/system_program_catalog_tests.rpr
sh -n tools/build-live-image.sh
sh -n packaging/live-build/0500-install-dak.hook.chroot
```
