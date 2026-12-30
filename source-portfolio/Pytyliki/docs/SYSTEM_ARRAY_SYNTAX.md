# Pytyliki system_array syntax v2

**Canonical source:** `system_array`  
**AST schema:** `pytyliki.system-array-ast.v2`  
**Status:** syntax-only directive recognition; no hardware operation is performed

## Canonical spelling

```text
system_array
```

This is the only canonical source spelling. It uses a lower-case word and one underscore. Leading/trailing whitespace and one optional semicolon are accepted. Case variants, aliases, framed forms and punctuation markers are rejected.

## Grammar

```ebnf
system_array_directive = whitespace, "system_array",
                         [whitespace, ";"], whitespace, EOF ;
whitespace = { " " | "\\t" | "\\r" | "\\n" } ;
```

The parser rejects non-ASCII source characters, aliases such as `systemArray` or `system(array)`, decorative framing markers and trailing tokens.

## AST

A successful parse produces `pytyliki.system-array-ast.v2`:

```json
{
  "schema": "pytyliki.system-array-ast.v2",
  "kind": "system.array",
  "canonical": "system_array",
  "spelling": "system_array",
  "alias": "snake",
  "prefix_marker": "",
  "suffix_marker": "",
  "shorthand": false,
  "source_execution_performed": false
}
```

Version 2 retains the existing AST fields for source compatibility, but marker fields are always empty and the alias is always `snake`. Legacy enum constants remain reserved in the C header; they are not accepted as source spellings.

## Runtime and safety boundary

This parser only recognizes a directive and emits data. It does not allocate arrays, map memory, access devices, infer hardware permissions, execute code or grant capabilities. Array element types, capacities, layout, ownership, address spaces and access rights require a separate explicit typed declaration contract.

## CLI

```sh
pytyliki-system-array --check system_array
pytyliki-system-array --normalize system_array
pytyliki-system-array --json system_array
```

The input limit remains 512 bytes. `examples/system_array.syntax` is the v2 canonical fixture.
