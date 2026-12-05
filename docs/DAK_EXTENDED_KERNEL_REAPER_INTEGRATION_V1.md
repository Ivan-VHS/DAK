# DAK extended kernel Reaper integration v1

**Status:** Reaper policy modules and fixtures added on `codex/dak-reaper-extended-kernel-contracts`; native ELF loading, Ring 3, full VFS, network device path and GPU driver remain separate implementation gates.
**Input:** user-supplied monolithic VFS / ELF / userspace / network / VGA proposal.
**Target:** x86_64 DAK kernel.

## 1. Decision

The submitted monolithic source is not compilable under the currently accepted Reaper grammar. It uses `module`, `fn`, typed `struct`/`enum`, `match`, `return`, C-style pointers/casts, `for` ranges and inline `__asm`. It also contains explicit placeholders. It is treated as a subsystem proposal, not as source ready to add to a kernel build.

DAK retains ownership of all OS-specific implementation. Reaper `.rpr` files in this repository express the language-owned policy and admission layer. Physical memory operations, page-table mutation, interrupts/context transitions, device I/O, DMA and packet transmission remain in qualified native DAK/Pytyliki adapters behind versioned contracts.

The increment adds:

| File | Responsibility | Boundary |
|---|---|---|
| `policy/specs/kernel/elf64_exec.rpr` | Validate bounded x86_64 ELF64 static `ET_EXEC`, headers, load segments, file/user ranges, alignment, page overlap, W^X and entry coverage | No file I/O, allocation, mapping, relocations or control transfer |
| `policy/specs/kernel/user_exec.rpr` | Validate process-exec metadata, user ranges, stack bounds, capabilities and syscall buffer constraints | No page-table creation, Ring 3 transition, context switch or syscall entry |
| `policy/specs/kernel/extended_core.rpr` | Compose the new checks with existing VFS, IPv4, TCP, UDP, DNS, endpoint and framebuffer policies | Policy composition only |
| `policy/tests/extended_kernel_core_tests.rpr` | Positive, negative and boundary policy fixtures | Reference/VM tests only; no hardware access |

All successful results are explicitly labelled `admit-policy-only`. That label does not authorize a kernel effect by itself.

## 2. Mapping of the submitted subsystems

### VFS

`kernel/src/vfs.c` contains a bounded RAM-backed filesystem with fixed node and descriptor arrays, path checks and basic open/read/write/close. `policy/specs/storage/vfs.rpr` separately provides path-component and mount/access admission rules. The new facade reuses those policy functions instead of defining a duplicate namespace.

The current RAM VFS is not a general block-device VFS. Inode/dentry reference lifetimes, mount-tree traversal, filesystem operation tables, block cache, asynchronous block queues, filesystem drivers, journaled writes, persistence, credential enforcement and concurrent descriptor-offset protection remain missing.

### ELF64 loader

The DAK boot path has a kernel ELF image and bootloader validation; this is not a user-process ELF loader. The new Reaper policy accepts only little-endian ELF64 for `EM_X86_64`, `ET_EXEC`, current ELF version, 64-byte ELF headers and 56-byte program headers. It bounds program-header count and file size, validates the program-header table range, PT_LOAD ranges and file/memory lengths, requires readable segments, rejects W+X, checks alignment congruence, rejects page-granularity overlap and requires the entry point to lie inside an executable load segment.

The first profile deliberately rejects `ET_DYN`, `PT_INTERP`, `PT_DYNAMIC`, `PT_TLS` and unsupported program-header extensions. Dynamic loading is not enabled until load-bias, relocation, symbol-resolution and interpreter contracts exist.

Still missing: safe file reads, immutable image staging, transactional frame allocation, page mapping, BSS zero-fill, rollback on failure, stack/argument materialization, relocation handling, executable-page permission/cache maintenance and transfer to a user entry point. The policy module does none of these.

### Userspace and privilege isolation

DAK has process records and cooperative context switching, but its architecture maturity register marks Ring 3 isolation and user-process execution as missing. Current syscall code is a narrow dispatch surface, not a complete fault-safe DABI64 boundary.

The new `user_exec.rpr` validates process identity/generation fields, entry range, stack bounds/alignment, argument metadata, `process.exec` capability and syscall buffer range/direction/alignment/size.

Still missing: per-process address spaces, U/S and NX/W^X page-table enforcement, TLB invalidation, kernel-entry stacks/TSS, Ring 3 entry/return, syscall entry ABI, exception recovery, generation-bound handle tables connected to syscalls, user-copy routines that validate mapped pages, process teardown and QEMU isolation tests.

The policy does not switch privilege rings. A successful descriptor decision is not a Ring 3 process.

### Network

DAK already has Reaper policies for endpoint admission, IPv4 validation, TCP state/segment metadata, UDP datagrams and DNS questions. The stack policy explicitly describes validation and firewall policy, not a TCP/IP implementation. The new facade composes these existing modules.

Still missing: NIC discovery/driver, PCI BAR mapping, DMA rings and buffer ownership, IRQ/MSI routing, ARP/neighbor discovery, Ethernet framing, IP queues/reassembly, native checksums, TCP wrap-aware sequence arithmetic, retransmission/timers/congestion, UDP socket queues, listen/accept/connect lifecycle, routing, backpressure and hardware/emulator transport tests.

The submitted `net_send_packet` body is empty; setting a socket state to `Listening` does not implement TCP. The new policy does not transmit packets or open sockets.

### Framebuffer / graphics

DAK has boot-time framebuffer validation/output and a bounded CPU compositor core. The compositor contract requires mapped 32-bpp output memory and caller-owned/pinned surfaces; kernel wiring, user-surface ownership, input routing and GPU acceleration remain separate gates. The new facade reuses the existing framebuffer descriptor validator.

Still missing: trusted physical-to-virtual mapping, device memory attributes, display capability lease, user surface handles, input routing, vblank/present scheduling, page ownership for double buffering, GPU command queues/fences, hotplug and hardware qualification.

The proposed physical-address-to-pointer cast does not map or authorize framebuffer memory. A CPU framebuffer renderer is not a GPU driver. The sample glyph routine draws placeholder boxes, not text.

## 3. Important defects in the supplied sketch

- VFS path resolution returns an explicit not-implemented error, so the shown open path has no working lookup.
- The VFS read path delegates to an inode callback but does not advance the descriptor offset; callback pointers are not null-checked; access permissions and object lifetime rules are absent.
- The ELF code does not fully validate header/table fields and arithmetic before using offsets and sizes. It lacks complete file-range, alignment, overlap, W^X and rollback checks, and assumes a safe kernel alias exists.
- The Ring 3 code uses hard-coded selectors and CR3/IRET state without demonstrating a validated GDT/TSS, kernel-entry stack, syscall return or fully mapped user stack. A numeric user-range check does not prove pages are mapped with the required permissions.
- The network layer lacks NIC, packet construction and DMA submission. Socket records and TCP state names are not a working transport implementation.
- The framebuffer path assumes a 32-bit pixel pointer derived from an address without establishing a mapping or memory attributes. It also needs checked arithmetic, bounded ownership and synchronization.

These are missing execution and safety contracts, not minor TODOs.

## 4. Native implementation order

1. **Process and memory boundary:** freeze user ABI, address-space ownership, user range, kernel-entry stack, syscall ABI and fault-safe copy contract. Test Ring 3 before loading user ELF images.
2. **ELF staging service:** consume only an admitted immutable image; read and validate all bytes, allocate resources transactionally, map W^X, zero BSS, materialize stack/argv and roll back every failure path.
3. **VFS and block I/O:** define inode/dentry/handle lifetimes, mount tree, filesystem driver ABI, asynchronous block queues and journal/durability rules; preserve RAM VFS as a minimal backend.
4. **Network device path:** qualify one target NIC behind the DAK device broker, then DMA/IRQ queues, Ethernet/IP, ARP, UDP, TCP and socket lifecycle.
5. **Display service:** wire validated framebuffer under a device lease, connect process-owned surfaces and input endpoints, then add presentation and GPU backends.
6. **Integration evidence:** run strict C tests/sanitizers, boot x86_64 in QEMU, exercise malformed ELF and privilege-boundary cases, then qualify real network/display hardware on named targets.

Each native stage requires positive, negative, overflow, resource-limit, rollback and regression tests. A policy-only pass never promotes native maturity.

## 5. Verification commands

The suite is intended for the DAK `reaper-os-heritage` CI lane with the pinned Reaper checkout:

```sh
PYTHONPATH="$GITHUB_WORKSPACE/ecosystem/Reaper" python -m reaper --check policy/tests/extended_kernel_core_tests.rpr
PYTHONPATH="$GITHUB_WORKSPACE/ecosystem/Reaper" python -m reaper policy/tests/extended_kernel_core_tests.rpr
PYTHONPATH="$GITHUB_WORKSPACE/ecosystem/Reaper" python -m reaper --engine vm policy/tests/extended_kernel_core_tests.rpr
```

These are required checks, not evidence that they have already passed. Report only results actually observed in local or CI execution.

## 6. Maturity summary

| Subsystem | This increment | Native reality |
|---|---|---|
| VFS | Existing path/mount policy composed | Bounded RAM VFS; no general mounted/block filesystem |
| ELF64 | Static ET_EXEC validation | No user ELF loader, mapping or relocation |
| Userspace | Descriptor, stack and syscall-buffer admission | No demonstrated Ring 3 process isolation or complete syscall boundary |
| Network | Existing packet/endpoint policies composed | No complete native NIC/socket/TCP/IP path |
| Framebuffer | Existing descriptor policy composed | Boot framebuffer and bounded CPU compositor; no qualified GPU driver/full user display service |

**Conclusion:** this change makes DAK's Reaper policy surface more coherent and gives upcoming native work stricter admission rules. It does not turn the submitted sketch into a working monolithic kernel.