# QCS Source Syntax v2

**Owner:** Pytyliki  
**Version:** 2.0  
**Status:** bounded source inspection and frame structure validation; no execution or hardware access

## Keyboard-first rules

QCS source uses lower-case ASCII keywords, ASCII identifiers and ordinary keyboard punctuation. Identifiers follow `[A-Za-z_][A-Za-z0-9_]*`. UTF-8 is accepted inside comments and quoted strings only. Unicode identifiers, glyph operators, decorative wrappers and special frame delimiters are rejected.

## Frame grammar

```ebnf
document = { statement | frame } ;
frame = "frame", frame_header, newline,
        { statement | frame },
        "end" ;
frame_header = "domain", "=", identifier,
               { attribute } ;
attribute = identifier, "=", value ;
statement = function | binding | flow | expression ;
function = "func", identifier, "(", [ parameters ], ")", block ;
```

The `frame` keyword opens a frame header that occupies one line. A matching `end` closes that frame. Nested frames are explicit and must close in last-in-first-out order.

The required `domain` attribute must name a registered hardware domain. Optional attributes such as `state` use words: `active`, `optional` or `deferred`. Numeric budgets use an integer with an ASCII unit suffix, for example `120ns`.

## Canonical example

```qcs
frame domain = irq state = active budget = 120ns
func timer_tick(counter: UInt64) {
    let next = counter + 1
    next send IRQQueue.enqueue()
}
end
```

## Removed source forms

Version 2 rejects `[@ ... @]` and `[@ end @]` frame delimiters, colon-based header markers, state sigils `!` and `?`, and the `&+` arithmetic spelling. Use `frame`, `end`, `key = value`, word-valued states and `+` instead.

## Semantics and safety boundary

Parsing builds a bounded structural AST and diagnostics only. It does not execute the function, dispatch an interrupt, access MMIO, configure a device, elevate privileges or authorize hardware operations. Any later implementation of these effects requires a separately versioned capability and native execution contract.
