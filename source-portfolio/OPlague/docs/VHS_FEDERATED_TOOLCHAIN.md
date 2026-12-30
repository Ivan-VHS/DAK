# VHS Federated Toolchain

OPlague publishes its project-specific verification stages in .vhs/toolchain.json. The federation runner lives in the Reaper repository and invokes this contract from a local OPlague checkout.

From a Reaper checkout:

    python tools/federated_toolchain.py --project oplague

For all three projects:

    python tools/federated_toolchain.py --reaper /path/Reaper --pytyliki /path/Pytyliki --oplague /path/OPlague

The component stages cover Python inspection tests, Rust formatting, workspace tests, Clippy, and the bounded OPL configuration-audit example. They do not install, remove, enable, disable, or load drivers, execute package payloads, flash firmware, or certify device compatibility.

The shared manifest is declarative and uses argv arrays rather than shell commands. The runner confines working directories to this repository and reports each stage separately.

See the federation contract and runner documentation in the Reaper repository:
https://github.com/Ivan-VHS/Reaper/blob/main/docs/FEDERATED_TOOLCHAIN_V1.md
