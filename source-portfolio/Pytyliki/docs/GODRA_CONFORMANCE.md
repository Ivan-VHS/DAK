# GodRa conformance in Pytyliki

Pytyliki implements the Reaper-owned GodRa language specification in native C11. The canonical grammar and semantic boundaries are defined in the Reaper repository at [GODRA_LANGUAGE_SPEC.md](https://github.com/Ivan-VHS/Reaper/blob/main/docs/GODRA_LANGUAGE_SPEC.md). The portable exchange format is defined in [GODRA_INTEROP.md](https://github.com/Ivan-VHS/Reaper/blob/main/docs/GODRA_INTEROP.md).

## Role

- Reaper owns the canonical language design, parser contract and future lowering into Reaper IR.
- Pytyliki supplies an independently built, dependency-free C11 checker and numerical execution substrate.
- Both projects accept the same .gdr files and the same symbolic/ASCII surfaces.
- A proposition introduced with ⊢ / check is recorded syntax, not a theorem certificate.
- Pytyliki's numeric kernels may later evaluate explicitly supported finite computations; a finite result does not prove a universal geometric identity.

## Portable exchange

Pytyliki implements the same GDX/1 envelope as Reaper: a 16-byte little-endian header, UTF-8 .gdr payload, explicit version, length and CRC-32/ISO-HDLC checksum. It validates and decodes using caller-owned buffers. The format does not serialize C structs, native pointers, host-size integers or platform paths.

## Initial integration

The first stage provides:
- UTF-8 and symbolic-token validation;
- section, binding, proposition and bounded-repeat syntax;
- a deterministic CLI checker;
- C11 conformance tests for positive and negative examples.

It does not execute .gdr programs or implement a general theorem prover. No Python runtime, network access, hidden file I/O or system side effects are introduced by the GodRa component.

## Parity contract

The C11 API is godra_check(const char *source, GodRaError *error). Error codes, source positions, accepted aliases, operator precedence and parser limits must match the Reaper implementation. The conformance tests intentionally include both symbolic and ASCII spellings.
