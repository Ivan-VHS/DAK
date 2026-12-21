# DAK Boot Atlas v1 — static boot dependency notation

**Owner:** DAK  
**Extension:** `.dakboot`  
**Domain:** boot-stage ordering, resource declarations and handoff evidence  
**Status:** descriptor proposal only; no parser, bootloader consumer or runtime behavior is implemented by this document.

## 1. Boundary

DAK remains Reaper-first for general source-language semantics and system policy. Boot Atlas is not a competing general-purpose language and does not replace Reaper modules, the kernel C boundary, Limine handoff code or current boot contracts.

The descriptor records a static boot plan so that stage order, required inputs, provided outputs, memory budgets and evidence maturity can be inspected before a future native consumer exists.

## 2. Example

~~~dakboot
DAKBOOT/1
TARGET x86_64
FIRMWARE LIMINE
PROFILE stage1-preview

STAGE 00 reset       STATUS specified  PROVIDES cpu-reset
STAGE 10 firmware    STATUS partial    REQUIRES cpu-reset       PROVIDES boot-info
STAGE 20 memory      STATUS partial    REQUIRES boot-info       RESERVE 64KiB ALIGN 4096 PROVIDES frames
STAGE 30 interrupts  STATUS partial    REQUIRES frames          INSTALL vectors[0..31] MASK external
STAGE 40 scheduler   STATUS specified  REQUIRES interrupts      PROVIDES dispatch-contract
STAGE 50 ipc         STATUS specified  REQUIRES dispatch-contract PROVIDES message-contract
STAGE 60 drivers     STATUS specified  REQUIRES message-contract PROVIDES device-contract
STAGE 70 services    STATUS specified  REQUIRES device-contract PROVIDES service-contract
STAGE 80 desktop     STATUS specified  REQUIRES service-contract PROVIDES shell-contract

ORDER 00 < 10 < 20 < 30 < 40 < 50 < 60 < 70 < 80
BUDGET bootstrap_stack 16KiB
BUDGET early_heap 64KiB
HANDOFF kernel.entry FROM firmware WITH boot-info
SEAL stage1-preview
~~~

The statuses describe contract maturity, not proof that the full sequence currently executes. The actual experimental boot path remains more limited than the complete planned startup sequence.

## 3. Record grammar

~~~ebnf
descriptor = header, target, firmware, profile, { stage | order | budget | handoff }, seal ;
header     = "DAKBOOT", "/", "1" ;
target     = "TARGET", architecture ;
firmware   = "FIRMWARE", identifier ;
profile    = "PROFILE", identifier ;
stage      = "STAGE", integer, identifier, "STATUS", maturity,
             [ "REQUIRES", identifier_list ],
             [ "PROVIDES", identifier_list ],
             [ "RESERVE", size, "ALIGN", integer ],
             [ "INSTALL", vector_range, "MASK", identifier ] ;
order      = "ORDER", stage_id, { "<", stage_id } ;
budget     = "BUDGET", identifier, size ;
handoff    = "HANDOFF", qualified_name, "FROM", identifier, "WITH", identifier_list ;
seal       = "SEAL", identifier ;
~~~

The full grammar must define list separators, duplicate stage IDs, arithmetic-free sizes, vector ranges, alignment constraints and source spans.

## 4. Semantics

- Stage identifiers are unique and numerically ordered. ORDER must be a complete topological ordering of the declared stage dependency graph.
- REQUIRES names facts that must be provided by earlier stages. A missing producer or dependency cycle is an error.
- PROVIDES declares a named handoff fact; it does not perform an operation.
- RESERVE and BUDGET describe bounded memory claims. They do not allocate physical memory.
- INSTALL describes a desired descriptor set only. It does not program an interrupt controller or enable an interrupt.
- STATUS is an evidence-maturity label: implemented, partial, specified or planned. It cannot be inferred from a successful parser run.
- HANDOFF binds a named entry contract to declared facts; it does not jump to an address.
- SEAL makes the static plan immutable for validation and reporting.

## 5. Type and effect boundary

Types are architecture, stage ID, maturity, capability name, byte size, alignment, vector range and entry-contract reference. There is no executable statement, expression evaluator, syscall, pointer, memory write, I/O, device access or privileged effect.

A future host consumer may validate this descriptor against actual boot evidence. It must never treat a declared requirement as proof that the kernel satisfied it.

## 6. Distinctiveness rules

Boot Atlas is a numbered stage table with dependency and resource facts. It is not the repository graph of YNI, measurement graph of PFL, event tape of RIFT or general system policy language. Reaper remains the owner of general DAK policy and source semantics.

## 7. Implementation gate

A parser must be standalone and read-only. Acceptance requires cycle and ordering tests, missing-producer tests, budget/alignment tests, duplicate-ID tests, maturity-propagation tests and a comparison against captured boot evidence. No existing Reaper file or contract may be edited as part of that work.
