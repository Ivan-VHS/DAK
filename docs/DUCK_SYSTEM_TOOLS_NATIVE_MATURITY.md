# Duck System Tools 563 — native maturity evidence

## Current state

The Reaper catalogue contains 563 unique policy entrypoints, not 563 executable kernel tools. Every entry remains `policy-catalogued` and declares `native-adapter-required`.

The DKSYS-to-DABI64 dispatcher is **not connected**: 0 of 563 entries are callable as live system tools from Mora. The Mora panel exposes all 563 records and source/test evidence without executing privileged commands.

## Native evidence inventory

The machine-readable registry records exact paths, test hooks, mapped IDs and limitations.

| Foundation | Evidence recorded | Limitation |
|---|---|---|
| Physical frame allocator | C11 implementation; `dakos-frame-allocator` CTest target | Not a DABI64 handler; passing CI still required |
| IPv4 / UDP / firewall | `dak-kernel-net-firewall` CTest target | UDP test uses injected transport; no live NIC |
| Initramfs CPIO validator | Linked into `native/kernel`; native workflow test | Not block I/O or writable filesystem |
| PCI enumerator | Native source + related test source | Test not registered as root CTest target |
| Device registry | Bounded native registry + test source | Not linked into current freestanding image |
| x86-64 page tables | Address-space sources + related test sources | Not CI-qualified or DKSYS-connected |

## Maturity gates

- `source-test-unwired`: implementation and related test source exist; no reproducible CI target.
- `ctest-target-configured`: C11 build/test target declared; successful execution still needs CI evidence.
- `native-workflow-test-configured`: native CI compile/run step exists; not proof of DABI64 invocation.
- `kernel-linked`, `qemu-qualified`, `hardware-qualified`: require explicit build/run evidence.

## Hard boundaries

- Storage: no native block-device I/O provider is registered.
- Network: packet parser, firewall and callback-driven UDP exist, but no NIC transport provider is bound.
- Process: a single-shot Ring 3 smoke path is not a full process manager with PID lifecycle, wait/signal and scheduler integration.
- Filesystem: CPIO validation is not a writable VFS or filesystem driver.
- Mora: this view is an observability surface, not a kernel-launched shell or host command runner.

An entry can leave `policy-catalogued` only after a concrete provider function, owning kernel/service module, kernel-derived caller identity and capability checks, bounded arguments, registered DABI64 operation ID, positive/negative/resource-limit tests and CI evidence. Device operations additionally require QEMU and hardware qualification.
