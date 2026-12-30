# DAK Native Hardware Discovery and Driver Framework

This directory contains the C11 kernel-side device registry, PCI/PCIe and
firmware inventory parsers, hardware-resource ownership services, device-class
parsers and driver-package transaction policy.

## Implemented and wired

### Discovery and firmware inventory

- PCI BDF enumeration across 256 bus numbers, device/function discovery and
  multifunction handling; vendor/device/class/subsystem IDs, bridge topology,
  interrupt pin/line and BAR base/type metadata are read without PCI config
  writes.
- PCIe standard capabilities and bounded Extended Capability enumeration.
- ACPI RSDP → XSDT/RSDT → MCFG parser, including checksums, bounds, alignment,
  overflow, reserved fields and overlapping ECAM bus-range validation.
- x86-64 ECAM-first config backend for segment 0, with a one-bus mapping
  window, uncached/non-executable attributes and HHDM alias reuse; legacy
  CF8/CFC mechanism #1 is the compatibility fallback.
- ACPI MADT inventory for Local APIC, x2APIC, IOAPIC and interrupt-source
  overrides. It describes routing data; it does not program APIC/IOAPIC.
- SMBIOS 2.x/3.x entry-point validation and bounded table inventory, including
  system identity and processor/memory-device structure counts.
- Flattened Device Tree parser for enabled compatible nodes and the first
  parent-cell-decoded `reg` tuple. Address translation through `ranges` is
  not yet performed.
- Limine Stage 1 requests ACPI RSDP, SMBIOS and DTB where supplied, and logs
  bounded firmware inventory alongside the PCI/PCIe scan.

### Resource ownership APIs

- Exclusive MMIO leases with aligned, overflow-checked ranges, cache-policy
  validation, overlap rejection and owner-only unmap.
- DMA buffer allocation with address-mask/alignment validation, zeroing,
  explicit IOMMU mapping/unmapping and owner-only release. DMA is denied unless
  an IOMMU backend is ready or identity DMA has been explicitly authorized.
- IRQ route lifecycle with mask/unmask, handler dispatch and EOI callbacks.
  The route backend must keep a newly allocated route masked until the owner
  explicitly enables it.
- Backends are injected. These APIs do not by themselves implement an x86
  APIC/IOMMU driver or a physical MMIO mapping service.

### Device classes and bus descriptors

- PCI class recognition for xHCI/EHCI, NVMe, AHCI/SATA, network, display,
  HDA/other audio and PCI bridges.
- Bounded USB configuration/interface descriptor validation with unique
  interface/alternate-setting tracking, endpoint-count reconciliation,
  per-alternate endpoint-address uniqueness, and endpoint address/type/packet
  field checks. Audio, HID, network, mass-storage and hub class inventory is
  counted from each interface's default alternate setting.
- Root CMake target `dak_kernel_device_classes` and CTest regression
  `dak-kernel-device-classes` exercise the PCI class catalogue, USB descriptor
  parser, HID report parser and xHCI capability snapshot validator.
- xHCI capability-register snapshot validation: interface version, slot,
  interrupter and port counts, context size, doorbell and runtime offsets.
- HID report descriptor parser for bounded collections, usage metadata,
  report IDs and input/output/feature report bit totals.
- The class catalogue reports a candidate protocol; it does not claim that a
  corresponding endpoint controller is started or operational.

### xHCI ring primitives (host-tested)

- `kernel/drivers/xhci_ring.c` supplies the fixed 16-byte TRB layout, a
  bounded single-segment command/transfer producer ring with a reserved Link
  TRB and Toggle Cycle handling, and an event-ring consumer with Cycle-phase
  tracking and dequeue-address reporting.
- Ring size, power-of-two capacity, CPU/DMA alignment, DMA-address arithmetic,
  producer capacity, reclaim counts, empty-event detection and phase wrap are
  covered by `dak-xhci-ring` host tests.
- The ring helper does not allocate or map DMA memory, synchronize non-coherent
  caches, map MMIO, reset/run a controller, configure interrupters, ring
  doorbells, manage slot/endpoint contexts, enumerate USB devices, schedule
  endpoint transfers, correlate completions to requests, or recover a device.
  It is a tested data-structure primitive, not an operational xHCI driver.


### Input protocol core (host-tested)

- The root CMake target `dak_input_stack` composes the bounded desktop event
  queue with USB HID boot-keyboard and boot-mouse report decoders, a bounded
  Generic Desktop gamepad/joystick descriptor parser and button/axis decoder.
- The event contract now carries gamepad button and normalized signed Q15 axis
  changes alongside key, pointer, scroll and touch events. Decoder updates are
  batch-preflighted so queue pressure does not partially update device state.
- Bluetooth protocol helpers validate HCI event and ACL/L2CAP framing, identify
  classic HID control/interrupt PSM requests, classify fixed ATT/SMP channels,
  and expose ATT Handle Value Notification payloads to the HID report layer.
- These are protocol and event-delivery primitives. They do **not** start an
  xHCI controller, enumerate USB endpoints, fetch descriptors, schedule HID
  interrupt transfers, initialize a Bluetooth controller, pair devices or
  discover BLE HID-over-GATT services. No physical keyboard, mouse, gamepad or
  Bluetooth adapter qualification is claimed.

### Native network policy

- `kernel/net/firewall.c` provides a fixed-capacity IPv4 policy table with explicit ingress/egress direction, remote IPv4, IP protocol and TCP/UDP destination-port matches.
- `dak_net_firewall_filter_frame` parses and evaluates Ethernet/IPv4 frames; malformed, fragmented or unsupported frames return an invalid decision for the caller to drop.
- `kernel/net/udp_sockets.c` evaluates an attached firewall before UDP transmit callbacks and before enqueueing received datagrams. A denied or invalid decision prevents that UDP operation.
- The Stage 1 freestanding source graph compiles the parser, UDP table and firewall policy core; boot initializes a static policy table.
- This does **not** establish an operational NIC driver or complete RX/TX path. TCP has a parser/evaluator but no wired TCP socket enforcement; IPv6, per-process network attribution and the BAV policy broker remain unimplemented.

### Driver selection, architecture and package recovery

- Bounded, versioned C11 driver registry with specificity-based ID matching,
  capability gates, ambiguous-match rejection and probe/remove lifecycle.
- Built-in PCI-to-PCI bridge topology driver is selected and probed in Stage 1.
- Architecture profile catalogue identifies x86-64's implemented discovery
  components and marks ARM64 and Elbrus E2K as contract-only until native
  architecture backends are implemented.
- Signed driver-package policy checks signature algorithm/provider, package
  digest through an injected verifier, architecture, kernel ABI and device-ID
  compatibility; then performs stage → activate → self-test → commit.
- Every post-verification failure invokes rollback. Storage, Ed25519 crypto,
  dynamic module activation and persistence are backend callbacks, not hidden
  implementations in this policy core.


### NVMe controller register bring-up (host-tested)

- `kernel/drivers/nvme/` provides a bounded C11 register-sequencing contract with injected MMIO/time callbacks.
- It decodes `CAP`/`VS`, validates `MQES + 1`, page-size limits, queue depth, queue DMA/IOVA address ranges, alignment and overlap, then configures `AQA`, `ASQ`, `ACQ` and the 64-byte SQ / 16-byte CQ entry sizes in `CC`.
- Legacy `CRMS == 0` controllers use `CAP.TO`. Controllers advertising `CRMS` must support Controller Ready With Media; the contract reads `CRTO.CRWMT` and intentionally leaves `CC.CRIME` clear. It rejects a controller that advertises only Controller Ready Independent of Media.
- Ready transitions are bounded by a monotonic timeout and a hard poll limit. Doorbell offset calculation accounts for `DSTRD` and validates the MMIO window.
- The host tests use an injected register model. This is not yet a PCI-bound NVMe endpoint driver: there is no Admin command submission/completion, Identify, namespace enumeration, I/O queue, PRP/SGL, block I/O, interrupt backend or real DMA/MMIO adapter.

The exact supported subset, build commands and test evidence are recorded in [Duck NVMe Controller Bring-up v1](../docs/DUCK_NVME_CONTROLLER_BRINGUP_V1.md).

## Explicit implementation boundary

The current branch does **not** contain operational endpoint drivers for
Intel/AMD GPU acceleration, Intel/AMD network adapters, NVMe/AHCI data paths,
an end-to-end xHCI controller startup and endpoint transfer path, HDA codec transport, USB Audio streaming or
HID input event delivery. It does not enable bus mastering or start device DMA
during discovery.

Likewise, the branch does not yet include:
- An x86 APIC/IOAPIC IRQ programming backend or IOMMU/VT-d/AMD-Vi driver.
- General-purpose endpoint BAR sizing, ownership and mapping for arbitrary
  devices (the ECAM config window is a separate, implemented MMIO path).
- A complete ACPI AML interpreter, power/thermal management or `_PRT` routing.
- A dynamic ELF kernel-module loader, remote driver catalogue/download client,
  trusted-key store or persistent rollback database.
- Native ARM64 GIC/PCIe host-controller/resource backends or Elbrus E2K
  architecture-specific interrupt, DMA, MMIO and PCIe implementations.

The generic resource APIs require a platform backend before hardware drivers
may consume them. Unknown or unsupported devices stay enumerated but unbound.

## Verification policy

Host CTest targets exercise driver matching, PCI/PCIe metadata, ACPI MCFG and
MADT parsers, SMBIOS/DTB parsing, resource ownership, USB/xHCI/HID validation,
architecture profiles and package rollback. The freestanding boot graph
includes the kernel modules. QEMU BIOS/UEFI inventory and all current GitHub
Actions checks must pass before emulator verification is claimed. No physical
hardware qualification is claimed by this source change.
