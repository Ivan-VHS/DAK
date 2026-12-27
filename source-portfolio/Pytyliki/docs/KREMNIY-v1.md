# KREMNIY v1 — Pytyliki hardware profile

KREMNIY is the hardware-first declarative profile of Pytyliki Lang. It names target and address-domain requirements and maps them onto Pytyliki's checked C11 contracts. It is not a separate general-purpose language, compiler or runtime.

The v1 profile uses the `pytyliki.abi-layout/v1` layout contract and the `x86_64-sysv64-freestanding-noalloc` target profile. It names `phys`, `virt`, `mmio`, `port` and `dma` as non-interchangeable address domains. A conversion is an explicit privileged adapter operation; source-level casts do not create mappings or grant access.

KREMNIY v1 stabilizes scalar/array/struct/union layouts, explicit offsets, packing, alignment and deterministic diagnostics. Bit-fields, source-level `.ptl` parser productions, native ELF writer/linker, and physical device execution remain experimental or unimplemented. The conformance suite therefore validates the C layout core and the external x86_64 ELF64 reference ABI without claiming a complete KREMNIY frontend or Pytyliki object emitter.
