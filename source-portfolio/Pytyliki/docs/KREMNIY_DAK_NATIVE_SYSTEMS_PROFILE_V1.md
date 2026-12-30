# Pytyliki KREMNIY DAK Native Systems Profile v1

**Contract:** `pytyliki.kremniy.dak-native-profile/v1`  
**Status:** proposed target profile; .ptl target compiler and privileged DAK backend are not claimed shipped  
**Owner:** Pytyliki native platform layer  
**Implementation substrate:** C11, fixed-width data, explicit ownership and statically bounded resources  
**Consumer:** DAK kernel and trusted native services  
**Language authority:** Reaper owns source-language semantics; Pytyliki owns native mechanisms

## 1. Purpose

Pytyliki is the native mechanism layer for DAK. It owns the code that must interact with processor state, boot protocols, physical memory, page tables, interrupts, schedulers, DMA, device registers, syscall entry, IPC storage and native services.

This profile deepens the existing Pytyliki architecture without turning Pytyliki into a competing general-purpose language or duplicating the Reaper frontend. The existing Pytyliki product remains a native C11 workstation. KREMNIY is the stricter DAK-oriented native systems profile for the platform and kernel boundary.

A future .ptl target-description surface may describe target constraints declaratively. It is not a source compiler today and must not be advertised as an executable language until its grammar, parser, validator, lowering and conformance suite exist.

## 2. Non-negotiable ownership rules

1. Reaper owns .rpr grammar, type meaning, policy, effects, canonical IR and user-visible orchestration.
2. Pytyliki owns native code, privileged mechanisms, target-specific layouts, low-level synchronization and hardware-facing APIs.
3. Pytyliki must not parse .rpr, reproduce Reaper semantics or accept unchecked source text as a privileged request.
4. Reaper cannot bypass native validation by submitting an allow decision or a descriptive hardware record.
5. DAK kernel mechanisms must revalidate every untrusted address, length, identifier, permission and capability at the native boundary.
6. Existing pytyliki.c-abi.v1 metric operations and diagnostics remain unchanged.
7. No C structure layout is assumed to be a stable cross-process wire format.
8. No native operation is enabled solely because a profile document or fake backend declares it.

## 3. KREMNIY target identity

The first-class target is x86_64 on Intel and AMD processors. Architecture selection is explicit and vendor-neutral unless a named vendor extension is required. Elbrus remains a separate compatibility target; it must not inherit x86-64 ABI or instruction assumptions.

A target descriptor records:

- architecture and ABI profile;
- pointer width, endianness and alignment rules;
- page sizes and canonical virtual-address constraints;
- physical-address width when reliably discovered;
- firmware and boot protocol version;
- interrupt controller family and available timer source;
- CPU feature bits and OS-enabled extended state;
- cache and DMA coherence assumptions;
- supported atomics and memory-order guarantees;
- target-specific unsupported features and required fallbacks.

Unknown hardware fields remain unknown. Pytyliki must not substitute a guessed value.

## 4. Fundamental native types

The native profile uses nominal, fixed-width types. The following are semantic categories, not aliases that may be freely cast:

| Type | Meaning | Required validation |
|---|---|---|
| PhysAddr | Physical address | Width, alignment and range |
| KernelVirtAddr | Kernel virtual address | Canonical form and kernel range |
| UserVirtAddr | User virtual address | User range, canonical form and permissions |
| ByteLen | Byte count | Checked addition and maximum |
| PageCount | Number of pages | Multiplication overflow and page size |
| FrameId | Allocator-owned physical frame | Live allocation generation |
| CpuId | Logical processor identity | Present and online state |
| NumaNodeId | NUMA node identity | Topology membership |
| IrqVector | Interrupt vector | Architecture and reserved-range rules |
| DeviceId | Discovered device identity | Snapshot generation and bus provenance |
| DmaAddr | Device-visible DMA address | IOMMU/device mapping and lifetime |
| Deadline | Monotonic deadline | Clock-domain identity |
| ResourceToken | Native ownership/permission token | Issuer, scope, generation and rights |

A plain integer cannot be passed where one of these types is required without a checked constructor. Constructors reject overflow, invalid ranges, non-canonical addresses and unsupported alignment.

## 5. Memory model

### 5.1 Bootstrap memory

Boot code uses named static arenas with compile-time capacities. Each arena has a start, size, alignment, lifetime phase and owner. Bootstrap allocation is monotonic unless a separate verified free operation is introduced. The boot path must not depend on a general heap before the allocator is initialized.

### 5.2 Physical frames

The frame allocator owns frame state transitions:

~~~text
unmanaged -> free -> reserved -> allocated -> released -> free
                         -> pinned -> completed -> released
~~~

Every transition checks the current state and allocation generation. Double-free, stale frame IDs, freeing reserved ranges and freeing pinned DMA frames are hard failures.

Allocation requests define count, alignment, boundary constraints, permitted zones, cache policy and maximum search effort. The allocator must return a typed failure instead of looping indefinitely.

### 5.3 Virtual memory and page tables

Page-table operations validate:

- canonical virtual address and address-space ownership;
- physical frame ownership and page alignment;
- legal permission combinations;
- user/kernel separation;
- writable/executable policy;
- reserved and device memory attributes;
- table-page lifetime;
- TLB invalidation and remote shootdown obligations.

Mapping a page is transactional: validate all inputs, allocate required table pages, build entries, publish the mapping, perform required invalidation and either commit or roll back. A partially installed mapping must never be reported as success.

### 5.4 Typed spans

Every memory span is represented as base + length + permissions + owner/generation. The range check uses subtraction-based bounds or checked addition. It must reject wraparound and zero-length edge cases according to the operation's documented contract.

## 6. MMIO, ports and device access

Physical I/O is an explicit trusted backend operation. A normal module cannot construct an MMIO capability from an integer or a device name.

A device mapping carries:

- discovered device identity and topology generation;
- physical resource range and length;
- permitted access width;
- read/write permissions;
- cache/memory type;
- register window identity;
- teardown and revocation state.

MMIO reads and writes require an active capability and width/alignment validation. Volatile access semantics and required ordering barriers are explicit. Read-modify-write is not automatically atomic and must not be used on registers with side-effect or write-one-to-clear behavior unless the device contract allows it.

Port I/O is a separate capability and target operation. It must not be implemented as an alias for MMIO.

A fake register bank proves state-machine behavior only; it does not prove physical device access or hardware qualification.

## 7. DMA ownership protocol

DMA buffers are not ordinary heap buffers. The native API models ownership and synchronization explicitly:

~~~text
cpu_owned
  -> prepared_for_device
  -> device_owned
  -> completion_observed
  -> synchronized_for_cpu
  -> cpu_owned
  -> released
~~~

For a streaming mapping, cache maintenance is performed at the documented ownership transitions. For a coherent mapping, the platform still validates device reachability, alignment, IOMMU permissions and lifetime.

A DMA handle includes the CPU virtual span, device-visible address, byte length, direction, cache policy, device identity, mapping generation and ownership state. The device-visible address is not assumed to equal the physical address.

The buffer cannot be freed, resized, remapped or reused until completion is observed and synchronization is complete. Timeout and device removal must enter a documented revocation/recovery path.

## 8. Interrupt context and synchronization

An interrupt handler has a restricted execution class:

- no blocking locks;
- no filesystem or network calls;
- no general heap allocation;
- no unbounded loops;
- no waiting for user-space service;
- no pageable code or data;
- no formatting or unbounded logging.

The handler acknowledges or masks the source as required, captures bounded state and schedules deferred work through a preallocated mechanism.

Per-CPU state is explicit. Shared state uses documented atomic or lock protocols. Memory ordering is selected by the algorithm and verified; sequential consistency is not a universal performance substitute.

The architecture must identify which operations are safe at interrupt level, process level and boot level.

## 9. CPU and extended-state model

Capability discovery separates:

1. hardware-reported support;
2. OS/firmware-enabled state;
3. per-core usable state;
4. instruction backend compiled into the binary;
5. feature policy approved for a workload.

SIMD support is not usable merely because CPUID exposes a feature bit. OS-managed XSTATE configuration and per-core compatibility must also be checked. Heterogeneous P/E cores may expose different capabilities. AVX10, APX and other future features are represented as versioned capability records, not hard-coded assumptions in generic code.

Dispatch has a scalar baseline and explicit qualified paths. A failed capability check always selects a supported fallback or returns unsupported; it never executes an unqualified instruction.

## 10. Scheduler and timing primitives

Pytyliki implements scheduling mechanisms; Reaper supplies policy decisions. Native run queues, timers, context switching and CPU affinity operations remain independently verified.

Required properties:

- monotonic clock source with explicit width and frequency;
- wrap-safe delta arithmetic with a maximum unambiguous interval;
- per-CPU run-queue ownership;
- deterministic tie-break data where policy requires determinism;
- bounded wakeup and queue operations;
- cancellation and teardown of stale task references;
- no priority inversion hidden by an API that claims priority ordering.

A scheduler request from Reaper is untrusted input. The native layer checks task identity, allowed CPU set, quota, deadline range and current process state again.

## 11. Syscall, IPC and ABI boundaries

A syscall entry validates the number, argument count, pointer ranges, lengths, permissions, handle generations and capability rights. User addresses are copied or pinned under a defined ownership protocol. No kernel function dereferences a user pointer without a validated access operation.

IPC messages use a versioned, fixed-width, pointer-free wire representation. Each message declares:

- schema and version;
- total length and maximum length;
- request identity;
- message kind;
- bounded payload;
- sender identity and capability context;
- cancellation/deadline policy;
- error/result type.

The proposed DAK native execution bridge must be a new contract. It is distinct from pytyliki.c-abi.v1, pytyliki.diagnostics-abi.v1, Reaper DABI64 Desktop Host messages and any host workstation plugin interface.

## 12. Proposed PTL target description

A future .ptl file may describe target facts and native resource contracts. The syntax sketch below is not currently parsed by Pytyliki:

~~~text
ptl version 1

target DAK.X86_64 {
  abi sysv64
  pointer_width 64
  endian little

  memory {
    page_size 4096
    physical_frames bounded
    kernel_heap no_alloc_until allocator_ready
  }

  execution {
    profile freestanding
    interrupt_context restricted
    dynamic_loading deny
  }

  devices {
    mmio explicit_capability
    port_io explicit_capability
    dma iommu_required_when_available
  }
}
~~~

PTL must be declarative, deterministic and closed over a versioned schema. It cannot contain executable shell commands, arbitrary host paths, ambient imports or dynamic evaluation. Validation produces a normalized target record; only a trusted backend may turn that record into native operations.

## 13. C11 implementation discipline

The current implementation remains C11. The DAK profile requires:

- fixed-width public fields;
- explicit struct version and struct size for in-process extensible APIs;
- no hidden allocation in APIs that claim no_alloc;
- caller-owned output buffers or explicitly owned opaque handles;
- checked arithmetic before pointer derivation;
- no pointer retained beyond the documented call lifetime;
- no implicit global mutable state;
- explicit initialization, shutdown and failure states;
- no platform-specific instruction before capability verification;
- isolated architecture-specific code behind reviewed interfaces.

A public native interface must document thread safety, reentrancy, lifetime, ownership, failure behavior and worst-case resource bounds.

## 14. Native module decomposition

| Native module | Owns | Must not own |
|---|---|---|
| boot | Entry, handoff, bootstrap stacks and early descriptors | Reaper policy decisions |
| memory | Frame allocator, page tables, TLB and VM faults | Filesystem policy |
| cpu | CPUID/XSTATE/topology and architecture dispatch | Workload authorization |
| interrupt | IDT/GDT/TSS, interrupt routing, deferred work | Blocking service orchestration |
| scheduler | Timers, run queues and context switch | User-facing priority policy |
| process | Address spaces, process/thread objects and teardown | Application manifests |
| syscall | Validated user/kernel transition | Source-language parsing |
| ipc | Queue storage, handles, wakeups and copy rules | Business-level service policy |
| device | PCI/ACPI discovery, MMIO, DMA and teardown | Unbounded policy scripts |
| graphics/audio | Native submission and device service mechanisms | Reaper or Ventu language semantics |

Each module is a narrow library with direct tests. Compatibility aggregates may remain temporarily but may only depend on the leaves, never reverse the dependency direction.

## 15. Verification matrix

Every primitive needs tests at its real boundary:

- minimum, maximum, zero, overflow and misalignment inputs;
- stale generations and double transitions;
- malformed boot and device descriptors;
- page permission and user/kernel isolation cases;
- DMA ownership, completion, timeout and removal;
- interrupt queue overflow and bounded execution;
- CPU feature absent, present but OS-disabled, and heterogeneous-core cases;
- syscall pointer, length, rights and stale-handle failures;
- IPC size, version, cancellation and exhaustion cases;
- QEMU BIOS/UEFI boot and target-specific tests.

A fake backend validates policy and state transitions. QEMU validates emulated execution. Physical hardware testing validates only the exact board, firmware and device combination exercised.

## 16. Current status and migration

This profile is a design target. The existing C11 inventory, measurement, memory and embedded reference components are not a completed DAK kernel. The existing Reaper bridge in Pytyliki CI remains a pinned policy check; it is not a general Reaper runtime or privileged native execution ABI.

Implementation order:

1. freeze address, span, frame and capability primitives;
2. verify bootstrap and frame allocation;
3. implement page tables and TLB behavior;
4. implement interrupt-safe deferred work and timer primitives;
5. add process, syscall and IPC mechanisms;
6. integrate scheduler policy requests from Reaper;
7. add storage/network/device adapters;
8. add compositor/audio services only after memory, process and scheduler foundations are enforceable.

Do not mark any stage implemented-native until source, negative tests, CI and QEMU/target evidence support that exact claim.




## 17. PTL target-description grammar and native build contract

The grammar below defines a proposed declarative target-description profile. It does not define arbitrary imperative code and is not currently accepted by a Pytyliki parser.

~~~ebnf
PtlFile          = PtlVersion, { TargetDecl } ;
PtlVersion       = "ptl", "version", Integer ;
TargetDecl       = "target", QualifiedName, "{", { TargetItem }, "}" ;
TargetItem       = AbiDecl
                 | PointerDecl
                 | EndianDecl
                 | FeatureDecl
                 | MemoryBlock
                 | ExecutionBlock
                 | DeviceBlock
                 | InterruptBlock
                 | BuildBlock ;

AbiDecl          = "abi", Identifier ;
PointerDecl      = "pointer_width", Integer ;
EndianDecl       = "endian", ("little" | "big") ;
FeatureDecl      = "features", "{", [ Identifier, { ",", Identifier } ], "}" ;

MemoryBlock      = "memory", "{", { MemoryItem }, "}" ;
MemoryItem       = "page_size", Integer
                 | "physical_frames", Identifier
                 | "kernel_heap", Identifier, [ "until", Identifier ]
                 | "address_bits", Integer ;

ExecutionBlock   = "execution", "{", { ExecutionItem }, "}" ;
ExecutionItem    = "profile", Identifier
                 | "dynamic_loading", ("allow" | "deny")
                 | "interrupt_context", Identifier
                 | "allocation", ("bounded" | "no_alloc") ;

DeviceBlock      = "devices", "{", { DeviceItem }, "}" ;
DeviceItem       = "mmio", Identifier
                 | "port_io", Identifier
                 | "dma", Identifier
                 | "iommu", Identifier ;

InterruptBlock   = "interrupts", "{", { InterruptItem }, "}" ;
InterruptItem    = "controller", Identifier
                 | "timer", Identifier
                 | "deferred_work", Identifier ;

BuildBlock       = "build", "{", { BuildItem }, "}" ;
BuildItem        = "object_format", Identifier
                 | "code_model", Identifier
                 | "entry", QualifiedName
                 | "link_layout", QualifiedName
                 | "stack_limit", Integer
                 | "image_limit", Integer ;

QualifiedName    = Identifier, { ".", Identifier } ;
~~~

The production names are descriptive. A parser implementation must freeze whitespace, comments, string escapes, numeric literal bases, duplicate-field behavior and source diagnostics before claiming PTL conformance.

PTL constraints:

- One target declaration has one architecture and one ABI identity.
- Duplicate singleton fields are errors; they are not last-writer-wins.
- Unknown architecture, feature and device fields are rejected.
- Target profiles are immutable inputs to a build; runtime discovery is a separate evidence record.
- The target declaration cannot grant MMIO, port-I/O or DMA authority to an application.
- A schema-valid profile is not proof that the target supports or executes the feature.

### 17.1 Native build contract

A DAK target profile must describe object format, relocation model, code model, entry symbol, section layout, stack ceiling, image ceiling and required architecture features. The native backend must validate each emitted object against this declaration before link.

The linker layout is a separately versioned target artifact. Reaper may reference its identity but does not synthesize machine-specific relocation behavior. Pytyliki owns target lowering and native layout checks. The image assembly stage verifies the final entry, segment ranges, alignment, boot protocol, checksums and provenance.

Compiler execution is hermetic in release mode: pinned tools, explicit input handles, explicit output paths, no implicit network dependencies and no ambient host include/library discovery. A successful compile does not prove a successful boot; QEMU BIOS/UEFI and target-specific gates remain separate.

### 17.2 Typed native operation declaration

A native operation declaration binds a semantic request to an implementation with a fixed contract:

- input and output types;
- address-space and alignment requirements;
- ownership transfer;
- effect class and required capability;
- maximum memory, steps and duration;
- reentrancy and interrupt-safety class;
- failure, cancellation and teardown behavior;
- target feature prerequisites;
- test vectors and evidence references.

An operation cannot be marked interrupt-safe merely because it is small. It must be allocation-free, nonblocking, bounded and separately tested for its target context.
