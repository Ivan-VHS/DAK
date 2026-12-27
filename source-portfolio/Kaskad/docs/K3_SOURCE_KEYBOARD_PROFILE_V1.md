# K3 Keyboard-First Source Profile v1

**Scope:** manually entered K3 source expressions and first-party Kaskad DSLs  
**Status:** source-authoring profile; does not claim that a general expression parser is implemented

## Required character set

- ASCII letters A-Z and a-z.
- ASCII digits 0-9.
- Space and ordinary punctuation.
- Identifiers use [A-Za-z_][A-Za-z0-9_]*; compact forms such as x0 are preferred to avoid repeated underscore entry.
- Keywords use lower-case English words.

No source expression requires a Greek character, Cyrillic identifier, Unicode operator, typographic arrow, combining mark, mathematical subscript/superscript, ASCII arrow token or decorative sigil. Prefer named calls over operator spellings when they are easier to enter on a phone keyboard.

## Canonical forms

| Meaning | Source form |
|---|---|
| Summation | sum(values) |
| Product | product(values) |
| Power | pow(base, exponent) |
| Function map | maps_to(x, f) |
| Composition | compose(a, b) |
| Tensor product | tensor_product(a, b) |
| Direct sum | direct_sum(a, b) |
| Equality / inequality | == / != |
| Ordered comparison | <= / >= |
| K3 positional word | 50k0k |
| Import constructor in a future source DSL | k3_pad("5k0") |

The future-source constructor spelling is a proposed authoring form only. The existing strict K3 codec and its explicit K3-PAD semantics remain unchanged until an expression parser and its conformance tests are implemented.

## Display notation versus source

LaTeX, Greek letters, mathematical operators and visual subscripts remain valid in scientific papers, formula rendering, theorem statements, citations and explanatory documentation. They are display notation, not required source tokens.

## Conformance criteria for future parsers

A source-language implementation must:

1. Accept all declared ASCII source forms on desktop and phone keyboards.
2. Reject Unicode syntax tokens outside strings/comments rather than silently normalize them.
3. Preserve UTF-8 inside quoted strings and comments.
4. Keep source spans stable.
5. Produce equivalent semantic structures for all supported ASCII spellings.
6. Keep mathematical display and source tokenization separate.
7. Use one canonical mobile-friendly spelling for each operation; do not require ASCII arrow tokens such as `->`.
