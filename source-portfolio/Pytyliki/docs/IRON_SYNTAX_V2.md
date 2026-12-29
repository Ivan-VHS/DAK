# Pytyliki Iron Syntax v2

**Canonical owner:** Pytyliki  
**Version:** 2.0.0  
**AST:** `pytyliki.iron-syntax-ast.v2`  
**Status:** exact vocabulary and line-oriented syntax validation; semantic execution is not defined

## Purpose

Iron Syntax v2 preserves the twenty record identities from v1 while removing decorative punctuation and framing markers. Every source record is composed of ordinary lower-case ASCII words separated by spaces. It is designed for standard desktop and phone keyboards.

## Canonical record catalogue

| # | Canonical source | Preserved concept | Family |
|---:|---|---|---|
| 0 | `begin iron` | iron | boundary |
| 1 | `core` | core | section |
| 2 | `system` | system | section |
| 3 | `stop option` | option | control |
| 4 | `level` | level | control |
| 5 | `selective` | selective | control |
| 6 | `operation` | operation | control |
| 7 | `massive` | massive | modifier |
| 8 | `start` | start | boundary |
| 9 | `new work` | new-work | modifier |
| 10 | `concrete` | concrete | modifier |
| 11 | `utility` | utility | directive |
| 12 | `unify` | unify | directive |
| 13 | `setup brachpass` | brachpass | directive |
| 14 | `hyper tournament` | hyper tournament | modifier |
| 15 | `based rules` | based rules | directive |
| 16 | `level jump to run` | jump to run | control |
| 17 | `true connective` | connective | operator |
| 18 | `verison` | preserved v1 metadata label | metadata |
| 19 | `verificated` | preserved v1 metadata label | metadata |

Record IDs and order are unchanged. The historical spellings `brachpass`, `verison` and `verificated` are intentionally preserved rather than silently renamed.

## Grammar

```ebnf
iron_document = { blank_line | iron_record, line_ending } ;
iron_record = "begin", ws, "iron" | "core" | "system"
            | "stop", ws, "option" | "level" | "selective"
            | "operation" | "massive" | "start"
            | "new", ws, "work" | "concrete" | "utility" | "unify"
            | "setup", ws, "brachpass"
            | "hyper", ws, "tournament"
            | "based", ws, "rules"
            | "level", ws, "jump", ws, "to", ws, "run"
            | "true", ws, "connective" | "verison" | "verificated" ;
ws = one_or_more(" " | "\t" | "\v" | "\f") ;
line_ending = "\n" | "\r\n" | "\r" ;
```

Each non-empty line is exactly one record. Horizontal spacing is flexible; all words are lower-case and exact. Blank lines are ignored. Record order and repetition are preserved. Unknown tokens, extra tokens and multiple records on one line are rejected.

## AST and limits

The parser emits `pytyliki.iron-syntax-ast.v2`. Stable record IDs, names, concepts, families and source locations are preserved. The marker field is empty in v2. Input remains limited to 64 KiB and 4,096 records. The parser uses caller-owned record storage and performs no allocation.

## Runtime and hardware boundary

This version formalizes spelling and structural recognition only. It does not define what a tournament, selective operation, level jump, system section or option does at runtime. Parsing never executes code, accesses MMIO/DMA, changes privilege, emits instructions, loads drivers or writes to devices. A parsed record is data, not authorization.

## CLI

```sh
pytyliki-iron --catalog
pytyliki-iron --check examples/iron.syntax
pytyliki-iron --ast-json examples/iron.syntax
pytyliki-iron --check - < examples/iron.syntax
```

The CLI reads a local file or standard input and validates syntax or writes a JSON AST.
