# Duck language adapter boundaries

This folder records the intended adapter ownership for the complete language matrix.

| Language/surface | Current boundary in this increment | Not implied |
|---|---|---|
| C11 | Canonical native ABI v2 | Full kernel implementation |
| C++17 | Header-only wrapper over the C ABI | Exceptions/STL objects crossing ABI |
| Rust | repr(C) descriptor and explicit FFI calls | no_std kernel readiness or driver qualification |
| C#/.NET 8 | P/Invoke smoke binding | Kernel-managed runtime or NativeAOT qualification |
| Python | ctypes host-side adapter | Privileged execution |
| TypeScript | Wire-level types and validators | Browser access to kernel memory or capabilities |
| Lua | Wire-level manifest validation | Native module loading |
| Reaper | Reaper remains Duck's system-policy language | Native ABI calls until compiler/DABI64 target evidence exists |
| Pytyliki | Build, validation and hardware-evidence tooling | Kernel execution |
| Assembly | Architecture-specific boot/CPU entry glue | Portable cross-architecture support |
| Zig/Odin/Dart/QML/GLSL | Reserved ownership in the language matrix | Implemented adapters or production backends |

All future adapters must use fixed-width, versioned structs, explicit lengths, bounded payloads, caller-owned allocation rules and capability checks at the trusted service/kernel boundary. Unknown features fail closed. Hosted runtimes are not linked into the freestanding kernel.
