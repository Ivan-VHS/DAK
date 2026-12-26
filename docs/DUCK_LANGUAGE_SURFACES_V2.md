# Duck language surfaces v2

**Status:** canonical source-ownership and qualification matrix. Compiler/runtime coverage remains target-specific.

The catalogue normalizes both supplied architecture tables into 19 Duck OS layers, 25 Mora graphics/desktop subsystems and 15 canonical language identifiers. The ABI also preserves the two experimental Ada/SPARK metadata IDs already present in this branch; these are not rows in the supplied tables.

- Matrix: `polyglot/language-surfaces.v2.json`
- JSON Schema: `polyglot/language-surfaces.v2.schema.json`
- Validator: `polyglot/tools/validate_language_surfaces.py`

A positive language-ID lookup is metadata admission only. It does not install or prove a compiler, VM, runtime, driver, GPU backend or native OS subsystem. Reaper expresses policy; native enforcement is separate. Pytyliki mechanisms need explicit kernel capabilities. Rust, Zig and Odin adapters require target-specific ABI/compiler/runtime evidence. Python and C# remain host-side tooling/interop. QML and TypeScript are UI layers; Lua is sandboxed scripting; GLSL is a compiled shader artifact. `x86_64-asm` is architecture-specific.

DABI64 remains the separate Duck process/syscall ABI. Language identity never grants kernel privilege.

## Validation

```sh
python polyglot/tools/validate_language_surfaces.py --check
python polyglot/tools/validate_language_surfaces.py --self-test
```

Passing this validator confirms consistency of the 44-row matrix, C identifier registry, profile and Reaper routing. It does not prove hardware operation or a boot-to-Mora desktop session.
