# Pytyliki — FAQ

## Is Pytyliki a hardware tuning utility?
No. Its supported inspection and measurement paths are read-only. They do not change clock rates, voltage, firmware, affinity, scheduling, or device state.

## Does a processor profile prove that an instruction was executed?
No. It reports capabilities exposed by the host. Measurements and execution evidence must be interpreted separately.

## Why do benchmark results differ between runs?
Host load, power management, thermal state, compiler/build settings, and workload conditions can affect measurements. Record the host, build, repeat count, and report with every comparison.

## Which CLI should I use?
Use the supported `pytyliki-workbench-cli` backend described in the README and this guide. The historical multi-command CLI source is not the supported Workbench backend.

## Can I use the desktop Workbench on Linux?
The source UI and native build are documented, but the currently published standalone desktop package target is Windows x64.

## Does a successful build mean all historical utilities are supported?
No. The supported Workbench scope is documented in the README and feature matrix. Do not infer support from retained source files.

## Where should I report a bug?
Open a GitHub issue with the command, compiler, operating system, relevant JSON output, and reproducible steps. Remove private machine identifiers before posting public logs.
