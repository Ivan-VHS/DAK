# OPlague — Getting Started

A beginner's guide to Windows device and driver management, with bounded inspection and evidence workflows.

## 1. What OPlague does

OPlague inventories Windows Plug-and-Play devices, inspects driver packages, compares hardware identifiers, and produces source-attributed evidence. Its desktop also provides a separate management tab for selected device and Driver Store operations.

Inspection itself does not change the system. Management actions are explicit Windows transactions: exact target, expiring plan, typed confirmation, an already elevated Windows session, package/signature checks, before/after verification and a local audit record. OPlague does not elevate itself.

The current management backend is Windows-specific. Offline package and saved-report workflows are available on supported hosts.

## 2. Requirements

- Python 3.10+ for the Python Workbench and tools.
- Rust 1.85+ and Cargo for the Rust workspace.
- Windows for live Plug-and-Play inventory and device/driver management.

## 3. Start the Python Workbench

From the repository root:

~~~sh
python oplague_app.py
~~~

The dedicated management tab supports:
- enable, disable or restart one selected PnP device;
- stage a signed INF package in Driver Store;
- install/update a signed package for one evidence-matched device;
- remove an unused, non-boot-critical OEM Driver Store package;
- review the last transaction and invoke a supported rollback.

Before changing system state, close OPlague and launch it explicitly with Run as administrator. The app does not silently request or obtain elevation. Every action shows the target and warnings, then requires a typed confirmation. Display, network and input devices may become unavailable during a change.

Driver install/update follows Windows driver ranking and may affect other devices that the selected package matches. OPlague warns about this and does not claim its hardware-ID candidate list reproduces the complete Windows ranking engine.

## 4. Inspect a package

For a UDRV package, run:

~~~sh
python tools/udrv_inspector.py path/to/package.udrv --json
~~~

Review the input path, parser warnings, signature metadata, hashes, and unknown fields. A matching hardware ID is a candidate for manual review—not a complete compatibility decision. A hash identifies bytes but is not a publisher signature.

## 5. Try the OPL example

Check an inspection plan before running it:

~~~sh
python -m oplague.lang check examples/config-audit.opl
python -m oplague.lang run examples/config-audit.opl
~~~

OPL plans are typed, bounded, and workspace-confined. They are not general-purpose host-code execution and cannot invoke device writes.

## 6. Run tests and build the Rust workspace

~~~sh
python -m unittest discover -s tests -v
cargo build --workspace
cargo test --workspace
cargo run -p oplague-desktop
~~~

The Slint desktop is a separate Rust application surface; do not assume that every Python management and inspection path is already exposed there.

## 7. Read next

Start with the [Documentation index](docs/README.md), [Architecture](docs/ARCHITECTURE.md), [Feature matrix](docs/FEATURES.md), [Device and driver transaction architecture](docs/DRIVER_TRANSACTION_ARCHITECTURE_V1.md), and [OPL language](docs/OPL_LANGUAGE_V1.md).

## First contribution checklist

Keep package parsing bounded, preserve provenance in reports, add tests for malformed inputs, and route every system change through the transaction service. Never turn an inspection workflow or an OPL plan into an implicit driver installation or execution path.
