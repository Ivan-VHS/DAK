# Pytyliki Core — function-first source language v1

**Contract:** pytyliki.core.functions/v1  
**Frontend revision:** 0.1.0 (bounded bootstrap implementation)  
**Primary workstream:** Language Engineering  
**Primary language:** Pytyliki  
**Native bootstrap:** C11, no parser heap allocation  
**Target currently accepted:** x86_64

## 1. Purpose and ownership

Pytyliki Core is the ordinary source-level function language for bounded native mechanisms. Its center is a declared function with named parameters, an explicit result type, an explicit effect set, and a straight-line body. A function is not an untyped macro, a hardware declaration, or a free-form script.

The existing KREMNIY .ptl profile remains the hardware/layout declaration surface. It continues to own target layout, memory-region, IRQ and barrier declarations. This Core subset does not reinterpret those records or grant hardware authority. Reaper remains the coordinator for application policy and cross-project orchestration; Pytyliki owns the native mechanism and source-level functions that implement it.

The C11 frontend is a bootstrap implementation of this contract, not the final implementation language. It is separated as pytyliki_source_frontend; existing C11 libraries remain migration/reference mechanisms until source-level implementations pass behavior, boundary, ABI and target parity.

## 2. Implemented source shape

A translation unit begins with a qualified module name and an explicit target. Top-level declarations are functions only:

~~~pytyliki
module memory.copy;
target x86_64;

fn copy_bytes(target: mut_bytes, source: bytes, count: usize)
    -> result_void effects(memory_read, memory_write) {
    return memory.copy(target, source, count);
}
~~~

The accepted function syntax is:

~~~ebnf
translation_unit = "module", qualified_name, ";",
                   "target", "x86_64", ";", { function } ;
function = [ "comptime" ], "fn", identifier, "(", [ parameters ], ")",
           "->", type, "effects", "(", effect_set, ")",
           "{", { statement }, "}" ;
parameters = parameter, { ",", parameter } ;
parameter = identifier, ":", type ;
effect_set = "pure" | effect, { ",", effect } ;
statement = "let", identifier, ":", type, "=", call, ";"
          | call, ";"
          | "return", call, ";"
          | "return", identifier, ";"
          | "return", ";" ;
call = qualified_name, "(", [ value, { ",", value } ], ")" ;
value = integer | string | boolean | memory_order | identifier ;
~~~

All declarations and calls use ASCII identifiers and ordinary keyboard punctuation. Comments begin with #. String literals decode the supported escapes for quote, backslash, newline, carriage return and tab. A function has exactly one final return; the current subset has no branches, loops, closures, function values, overloads, imports, mutable local assignments, or inferred return types. Function bodies are straight-line and are checked before any downstream consumer may lower them.

## 3. Types and effects

The current source type registry is fixed and versioned:

| Family | Types |
|---|---|
| Scalars | unit, bool, u8, u16, u32, u64, i8, i16, i32, i64, usize |
| Text and memory views | str, bytes, mut_bytes, const_bytes |
| Shared state | atomic_u32, memory_order |
| Explicit host capabilities | io_reader, io_writer, telemetry_sink |
| Result carriers | result_void, result_u64, result_usize, result_bytes |

bytes, mut_bytes, and str are non-owning views. Their owner and lifetime are supplied by the caller/host boundary; a declaration does not allocate storage. io_reader, io_writer, and telemetry_sink are opaque handles supplied by a host adapter. They do not create ambient file, device, network, or telemetry authority.

Effects are declared by each function. Available effects are memory_read, memory_write, concurrency, io_read, io_write, telemetry, and comptime. effects(pure) is the empty runtime-effect set. The verifier checks intrinsic effects and propagates the callee's declared effects into each caller. An omitted effect is a compile-time error. comptime functions may declare only effects(comptime), may call only the bounded comptime intrinsics, and cannot call runtime functions or pure runtime intrinsics.

A result carrier represents a fallible operation. The frontend verifies its type; it does not yet define a general propagation operator or exception model. A later revision must specify error values and propagation before result carriers can be treated as an executable ABI.

## 4. Intrinsic families

The v1 intrinsic registry assigns stable numeric IDs in pytyliki_source_intrinsic_v1. It is a typed operation vocabulary, not proof that a native backend already emits machine code for every entry.

| Family | Intrinsics | Required effects / rule |
|---|---|---|
| Memory | memory.copy, memory.fill, memory.compare, memory.slice | Explicit byte views; read/write effects follow the operation; runtime bounds and aliasing rules remain backend obligations |
| Bits | bits.extract_u64, bits.insert_u64, bits.rotate_left_u64 | Fixed-width unsigned operands; constant extract/insert ranges must satisfy 1 <= width <= 64 and offset + width <= 64 |
| Safe arithmetic | checked.add_u64, checked.sub_u64, checked.mul_u64, checked.div_u64 | Return result_u64; overflow and divide-by-zero are represented by the result contract, never implicit wrapping |
| Strings | string.validate_utf8, string.byte_length | UTF-8 validation reads the byte view; byte length is not a character count |
| Concurrency | atomic.load_u32, atomic.store_u32, atomic.fetch_add_u32, atomic.compare_exchange_u32, concurrency.fence | memory_order is explicit and must be a compile-time constant in v1; load/store order subsets, read-modify-write order validity, acquire/release fence requirements and compare-exchange failure-order constraints are checked |
| I/O | io.read, io.write, io.flush | Explicit host handle and read/write effects; no implicit filesystem, socket, device, or console access |
| Telemetry | telemetry.counter, telemetry.event | Explicit sink and telemetry effect; the host owns storage, privacy, retention and delivery |
| Compile time | comptime.sizeof, comptime.alignof, comptime.repeat_u8 | Compile-time only; static layout queries and bounded repeated-byte output; maximum generated payload is 256 bytes |

The source-level memory.copy etc. signatures are checked by the frontend. This initial commit does not connect these IDs to the existing C11 memory, division, atomic, I/O or telemetry implementations, and it does not execute source functions. That bridge is the next qualification step, not an implied feature.

## 5. Safety and deterministic limits

The parser accepts at most 65,536 source bytes, 16 functions per module, 12 parameters per function, 24 locals, 32 operations per function, 5 call arguments, 31-byte identifiers, 63-byte qualified names, and 256 bytes of generated compile-time output. The caller supplies the output module and report structures. Parsing and verification allocate no heap memory, perform no I/O, and do not execute functions.

The current verifier rejects unknown types/calls, duplicate names/effects, mismatched argument/result types, missing effects, invalid atomic memory orders, out-of-range constant bit slices, recursive call graphs, unsupported targets, missing/floating returns, and compile-time/runtime effect mixing. Function calls must form an acyclic graph. This is an intentional v1 execution bound, not a claim that recursion is unsafe in every implementation.

The x86_64 usize width and sizeof/alignof table are target contracts independent of the host compiler's sizeof(size_t); the table covers the listed scalar and view types. It is not a general ABI layout engine and cannot replace the existing KREMNIY layout validator. The only generated data form is a fixed repeated-byte array; arbitrary code generation, macro expansion, reflection, and user-defined compile-time evaluation are not supported.

## 6. CLI and verification

Build and check the example with:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target pytyliki-source-check pytyliki-source-frontend-tests
ctest --test-dir build --output-on-failure -R pytyliki-core-function-frontend-v1-tests
./build/pytyliki-source-check examples/function-first/core_primitives.ptl
~~~

pytyliki-source-check reads one bounded source file, prints the verified function signatures, and exits non-zero on a diagnostic. It is a source checker only. It does not compile an object, link a program, execute code, or access hardware.

The C tests exercise accepted function programs and negative cases for effect omission/propagation, type mismatches, unsupported target, recursion, invalid constant bit ranges, atomic ordering, compile-time output limits, return rules and duplicate functions. Sanitizer and full CTest evidence must be obtained in GitHub Actions; a successful local translation-unit test alone is not release qualification.

## 7. Explicit non-goals for this frontend revision

This milestone is not a production compiler or runtime. It does not yet provide a complete lexer/grammar, Unicode normalization, general AST/source maps, user-defined types, branch/loop control flow, definite-assignment analysis, error propagation, object code, relocations, linker integration, debugger, package manager, concurrency scheduler, async I/O, cross-target backend, DABI64 calls, or physical memory/device access. It must not be described as native code generation or full Pytyliki compiler conformance.

Those capabilities are staged in docs/engineering/next10/pytyliki-function-first-language.md and promoted only with executable tests, ABI/behavior parity, deterministic output and target-specific evidence.
