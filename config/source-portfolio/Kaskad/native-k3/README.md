# Kaskad native K3 parser

C11 parser/evaluator and Swift 6 value wrapper for bounded K3 positional words (base 1000). Strict mode enforces canonical spelling; the separately selected padded-import mode accepts one-to-three-digit groups, retains original token widths and reports a normalized canonical form.

The parser distinguishes an explicit group from the implicit low-order zero represented by a final `k`. Integer evaluation returns no value when a 64-bit result would overflow. This package verifies finite syntax and arithmetic examples; it does not claim to prove mathematical statements in the Kaskad corpus.

Run `swift test --package-path native-k3` from the repository root.