# QCS contour syntax v2

**Schema:** `oplage.qcs-contour.v2`  
**Status:** bounded metadata validation; no compiler, firmware or hardware control

## Mobile-keyboard source contract

QCS headers and transfer tokens use lower-case ASCII words, ASCII identifiers and ordinary keyboard punctuation. A frame begins with `frame` and closes with `end`. Header attributes use `key = value`. The canonical source does not require `|~`, `->>`, `<-~`, Unicode unit suffixes or punctuation-only delimiters.

UTF-8 is permitted inside quoted strings and comments in opaque source bodies. Non-ASCII characters in syntax positions are rejected.

## Canonical frame

```qcs
frame domain = mmio(addr = 0x40021000), invariant = bang, arch = arm64, budget = 120ns
func toggle_pin(register: UInt32, bit: UInt8) {
    register ^= 1 << bit
    handoff(register, write_mmio(register))
}
end
```

## Header grammar

```ebnf
document = { frame | comment | blank_line } ;
frame = "frame", whitespace, attributes, newline,
        body_text,
        "end", newline ;
attributes = attribute, { ",", attribute } ;
attribute = identifier, whitespace, "=", whitespace, value ;
identifier = [A-Za-z][A-Za-z0-9_-]* ;
```

The required `domain` attribute must name one of the 66 registered QCS domains. Optional `invariant` values are `question`, `bang` or `tilde`; these are word spellings preserving the v1 enum labels, not new logical assertions. A budget uses ASCII unit suffixes such as `ns`, `us`, `ms`, `s` or `cycles`. The non-ASCII micro sign is not accepted.

## Transfer markers

The opaque embedded body may contain `handoff(...)` and `borrow_release(...)`. These word tokens are recorded with line and column positions in the AST. They are metadata only: the parser does not compile or execute them.

## AST and safety

The parser emits `oplage.qcs-contour.v2`. The 66 dialect records, domain IDs, contour ordering, transfer count and source locations remain stable. Swift-like bodies are preserved as text and are not compiled or executed.

A domain profile is a metadata label, not a detected device or permission. Syntax validation does not prove a driver safe, grant a capability, access MMIO/DMA or configure hardware.

## CLI

```sh
python -m tools.qcs dialects
python -m tools.qcs validate file.qcs
python -m tools.qcs validate file.qcs --json
```
