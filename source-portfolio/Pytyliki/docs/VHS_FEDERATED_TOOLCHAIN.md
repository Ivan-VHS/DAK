# VHS Federated Toolchain

Pytyliki now exposes its native verification stages through the component contract at .vhs/toolchain.json. The contract is consumed by the federation runner in the Reaper repository; it does not copy or replace Pytyliki's C11 processor implementation.

From a local Reaper checkout with this repository available as a sibling, run:

    python tools/federated_toolchain.py --project pytyliki

For a complete three-project run:

    python tools/federated_toolchain.py --reaper /path/Reaper --pytyliki /path/Pytyliki --oplague /path/OPlague

The Pytyliki stages retain this repository's own checks: README-link validation, Markdown inventory, ecosystem cloud contract tests, architecture contract, CMake configure/build and CTest. Native builds are bounded to two workers.

The shared manifest format uses versioned stage IDs and argv arrays. It does not invoke shell pipelines or alter CPU clocks, voltage, affinity, firmware, registers, or attached devices. The measurement CLI is intentionally not run as part of the default verification matrix; performance measurements remain an explicit user action.

See the federation contract and runner documentation in the Reaper repository:
https://github.com/Ivan-VHS/Reaper/blob/main/docs/FEDERATED_TOOLCHAIN_V1.md
