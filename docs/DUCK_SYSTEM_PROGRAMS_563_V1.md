# Pytyliki integration for Duck's 563 system-program catalogue

Duck already owns the canonical policy catalogue:
`catalogs/duck-system-programs-563.v1.json`, with stable IDs
`DKSYS-0001` through `DKSYS-0563` across 23 domains. This change does not
replace that catalogue or create a second ID namespace.

## Provider slice

Three existing Pytyliki host utilities are mapped to their canonical DAK
contracts:

| DAK ID | Host command | Capability | State |
|---|---|---|---|
| DKSYS-0065 | pytyliki-workbench-cli --profile --json | system.scheduler.read | Existing CLI; provider admission added |
| DKSYS-0063 | pytyliki-topology --json | system.scheduler.read | Source existed; CMake executable target added |
| DKSYS-0389 | pytyliki-benchstats samples_csv | system.diagnostics.read | Existing CLI; provider admission added |

The mapping and exact command vectors are recorded in
`integrations/pytyliki/duck-system-tools.v1.json`. The Pytyliki branch and
provider commit are pinned there.

## What is not yet delivered

The DAK catalogue remains `policy-catalogued`; each entry still requires its
native adapter. The three Pytyliki host tools are not connected to Duck's
service runtime. The Reaper module only validates a request and returns
`admit-to-duck-supervisor-only`; it does not start a process.

The Duck supervisor still needs to implement exact argv process creation,
sandboxing, deadlines, cancellation, output capture, exit-status handling and
audit logging. The other 560 catalogue entries do not become working binaries
merely because they are in the catalogue.

Pytyliki's current Core frontend is a bounded parser and type/effect checker,
not a complete compiler or runtime. The provider uses the C11 compatibility
core; the manifest documents the language migration gate rather than claiming
that the new C code was compiled from Pytyliki source.

## Verification

Run the catalogue validator and negative-case tests:

    python tools/validate_duck_system_programs.py --self-test
    python -m unittest discover -s tests -p test_duck_system_programs.py -v

Run the Reaper platform contract suite with the repository's Reaper test
runner. These checks validate metadata and admission policy; they are not
evidence of process execution or installation into a running Duck image.
