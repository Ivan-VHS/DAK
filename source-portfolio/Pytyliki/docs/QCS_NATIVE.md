# QCS native frontend

Pipeline: ASCII source tokens and source positions -> lexer -> frame-aware parser -> compact AST -> bounded diagnostics.

| Included | Excluded |
|---|---|
| ASCII keyword/identifier tokenization | compilation |
| `frame ...` / `end` nesting | execution |
| source locations and diagnostics | hardware control |
| UTF-8 in comments and quoted strings | non-ASCII identifiers |

Malformed input returns a bounded diagnostic with no external effects.

The canonical frame shape is:

```qcs
frame domain = irq state = active budget = 120ns
func timer_tick(counter: UInt64) {
    let next = counter + 1
    next send IRQQueue.enqueue()
}
end
```

Frame attributes use ordinary `key = value` pairs on the `frame` line. Nested frames use a matching `end` for each frame. The parser rejects the legacy `[@ ... @]` delimiters and non-ASCII syntax. UTF-8 text remains valid only in comments and quoted strings.
