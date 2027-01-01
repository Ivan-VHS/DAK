# Syntax Stress Corpus and Grammar Boundaries

> Status: design proposal for review. This document defines a test strategy; it does not add new executable syntax or claim parser implementation.

## 1. Purpose

The supplied collection combines several different things:

- difficult but valid syntax from established programming languages;
- compact or symbolic notations from array, functional, logic and stack languages;
- intentionally malformed or Markdown-damaged fragments;
- hypothetical syntax designed only to look difficult;
- deliberately overloaded Russian prose;
- a catalogue of esoteric languages, some verified and some not yet sourced.

These are useful materials, but they must not be treated as one grammar. The corpus is split into **native conformance**, **foreign-language stress specimens**, **malformed-input cases**, **hypothetical constructions**, and **natural-language ambiguity**.

The corpus is for static inspection, parser testing and language-design research. It must never execute imported snippets, invoke external interpreters, load modules, access hardware, or infer permissions.

## 2. Existing Pytyliki boundary

Pytyliki remains a native C11 processor-systems workstation. Its documented QCS path is:

`UTF-8 source → lexer → frame-aware parser → compact AST → diagnostics`

QCS validation is static: it provides tokenization, source locations, syntax/frame validation and CLI diagnostics. It is not a compiler or execution engine.

The `system(array)` v1 frontend remains a narrow, framed directive grammar. It recognizes the documented canonical spelling and aliases, preserves the original spelling and marker metadata, and normalizes the semantic kind to `system.array`. Its existing 512-byte input bound applies to that directive contract only; it must not silently become a global QCS limit.

**Do not broaden either frontend merely because a foreign specimen appears in this corpus.** A C++ template, Rust type, JavaScript coercion expression, APL glyph sequence or Brainfuck program is not automatically Pytyliki syntax.

## 3. Corpus partitions

Each specimen must be assigned exactly one primary disposition:

| Disposition | Meaning | Parser expectation |
|---|---|---|
| `NATIVE_ACCEPT` | Covered by a versioned Pytyliki grammar | Accept and emit the documented AST |
| `FOREIGN_VALID` | Valid or plausibly valid in a named external language | Do not reinterpret as Pytyliki; report out-of-grammar if passed to a native parser |
| `MALFORMED` | Truncated, corrupted, unbalanced or invalid even for its claimed source language | Reject deterministically with a bounded diagnostic |
| `HYPOTHETICAL` | Invented syntax with no authoritative grammar | Keep as a design specimen; never claim language compatibility |
| `NATURAL_LANGUAGE` | Deliberately tangled Russian prose | Keep outside the code grammar; use only in text-processing research |

A specimen may also carry secondary tags such as `deep-nesting`, `operator-precedence`, `delimiter-balance`, `unicode-glyphs`, `coercion`, `macro-like`, `layout-sensitive`, `source-map`, or `resource-limit`.

### 3.1 Programming-language families represented

The original examples can be grouped without forcing them into a shared syntax:

- **C and C++ declarators / templates:** nested pointer declarators, function-pointer types, `decltype`, `enable_if`, dependent names, nested templates and conditional types.
- **Rust type composition:** nested `Box`, `dyn Fn`, `Rc`, `RefCell`, `Pin`, `Future` and `Result` shapes.
- **Functional forms:** lambda nesting, folds, higher-order application, monadic operators, fixed points and prefix application.
- **Array and symbolic languages:** APL/J-style glyph composition, compact rank/shape notation and operator trains.
- **Logic and rule languages:** Prolog clauses, nested receive/select forms and rule recursion.
- **Dynamic-language edge cases:** JavaScript coercion, chained property access, reflection, Ruby metaprogramming and Perl substitution syntax.
- **Expression composition:** pipes, placeholder operators, chained calls, overloaded operators, assignment chains and equality chains.
- **Other grammar families:** regular expressions, nested SQL, template delimiters, COBOL-like control forms, BASIC-like line labels and Brainfuck-style command streams.

The examples are not all equally well-formed. Several contain escaped angle brackets, stray asterisks, broken Markdown, missing tokens or incomplete delimiters. Preserve the raw specimen and record a corrected form separately; never silently repair the source specimen.

### 3.2 Esoteric-language catalogue

Keep the language catalogue in a separate metadata file or section. Record a language as verified only when it has a credible specification, reference implementation or stable primary project page.

The following names are well-established examples in esoteric-language references: Brainfuck, Ook!, Piet, Whitespace, Befunge, INTERCAL, Malbolge, Chicken, Chef, Shakespeare, LOLCODE, Unlambda, Thue, Iota, Jot and Aheui. Jot is documented as a binary-string language; Iota uses a two-symbol representation. ZOMBIE also has a published language description.

Other names in the supplied list are conventional programming languages, variants, ambiguous names or unsourced concepts. In particular, labels such as `AlphaBeta`, `Philosophy`, `Zen`, `Tao`, `Karma`, `Nirvana`, `Void`, `Nothing`, `Silence`, `Echo`, `Mirror`, `Glitch`, `Entropy`, `Noise` and `Static` must remain `UNVERIFIED` until a primary source is attached. Do not delete them; retain them as candidate or hypothetical entries.

References for catalogue verification:
- https://esolangs.org/wiki/Esolang
- https://esolangs.org/wiki/Language_list
- https://esolangs.org/wiki/Jot
- https://esolangs.org/wiki/Iota
- https://www.dangermouse.net/esoteric/zombie.html

## 4. Case record schema

Every stored test case should carry enough metadata to make its expected outcome explicit:

| Field | Requirement |
|---|---|
| `case_id` | Stable identifier; never derive identity from row order |
| `source_text` | Exact original bytes/text for the specimen |
| `origin` | Supplied corpus, authored test, cited language source or generated case |
| `language_or_profile` | Claimed source language or Pytyliki grammar version |
| `disposition` | One primary disposition from Section 3 |
| `tags` | Zero or more structural stress tags |
| `lexical_expectation` | Tokenizable, invalid encoding, unknown glyph, or not applicable |
| `grammar_expectation` | Accept, reject, or out of grammar |
| `semantic_expectation` | Defined, undefined, intentionally not evaluated, or not applicable |
| `diagnostic_expectation` | Required source location and explanation category |
| `resource_profile` | Explicit byte, token and nesting bounds for this fixture |
| `provenance_note` | What is verified, corrected, damaged or hypothetical |

A case must never use a missing expectation as permission for the parser to guess.

## 5. Pytyliki test strategy

### 5.1 Native positive tests

Positive tests must be derived only from the versioned QCS grammar and the documented `system(array)` v1 grammar.

For `system(array)`, retain tests for:

- canonical spelling and documented case-insensitive spellings;
- every documented alias, including its original alias family in metadata;
- each documented prefix and suffix marker in allowed positions;
- framed legacy `system` shorthand;
- optional semicolon and documented whitespace positions;
- exact normalized AST identity `system.array`;
- preservation of original spelling and marker metadata.

### 5.2 Native negative tests

Add deterministic rejection cases for:

- unknown aliases and unknown framing markers;
- an unframed bare `system`;
- missing name or incomplete marker;
- mismatched, duplicated or misplaced markers;
- trailing tokens after the directive;
- an unterminated or extra delimiter;
- invalid UTF-8 or unsupported byte sequences, where applicable to the frontend contract;
- inputs beyond the documented per-frontend size bound;
- deeply nested or repeated delimiters that exceed an explicit parser depth budget.

Do not invent a universal nesting depth or byte limit. Each frontend must publish its own bound and test exactly at, below and above that boundary.

### 5.3 Foreign specimens as parser rejection tests

Foreign snippets are not positive Pytyliki fixtures. Use representative cases to verify that:

- a native parser does not accidentally accept a foreign grammar by permissive token skipping;
- unsupported syntax is distinguished from malformed native syntax where the diagnostic model allows it;
- Unicode mathematical symbols and punctuation are not silently rewritten;
- angle brackets, asterisks, pipes, question marks, backslashes and brackets retain their literal token identity;
- parser recovery never fabricates a successful AST for an unsupported source.

Representative families include a C function-pointer declarator, a deeply nested C++ template, a Rust nested generic type, a Haskell fold, a Lisp prefix expression, an APL glyph train, a Prolog clause, an Erlang receive block, a JavaScript coercion expression, a regular expression with nested quantifiers, a nested SQL query, and a multi-stage pipe chain.

### 5.4 Diagnostics and safety invariants

For all native input paths:

1. Parsing is deterministic for the same bytes and grammar version.
2. Diagnostics are bounded and carry source locations when the grammar supports them.
3. Malformed input cannot trigger execution, compilation, dynamic loading, network access or hardware access.
4. The parser does not repair, normalize or discard unknown punctuation unless the active grammar explicitly defines that operation.
5. Original source text remains available to diagnostics and tooling.
6. Resource limits are checked before unbounded allocation or recursion.
7. Failure leaves no partially trusted AST exposed as a successful parse.

### 5.5 Test execution

Use the repository's native C11/CTest test path for parser conformance. Keep fixtures deterministic and local. Do not add a Python test runner, external language runtimes or downloaded interpreters as a requirement for this corpus. If a future test needs a reference interpreter, make it optional, pinned, isolated and unrelated to the default Pytyliki build.

## 6. GORN: mathematical syntax architecture

GORN is a different design problem. Its goal is not a single universal grammar but a **heterogeneous family of mathematical languages**. The examples should inform syntax diversity, not impose programming-language punctuation on mathematics.

### 6.1 Local grammars, shared semantics

Each mathematical domain may define its own:

- alphabet and glyph inventory;
- operator vocabulary, precedence and associativity;
- binding and scope rules;
- notation for indices, tensors, limits, sums, products and compositions;
- implicit multiplication and juxtaposition rules;
- proof, inference and transformation syntax;
- layout-sensitive or diagrammatic forms.

Candidate grammar profiles include algebra, arithmetic, logic, set theory, geometry, topology, analysis, calculus, combinatorics, probability, information theory, category theory, linear algebra, tensor calculus and proof languages. This is a candidate map, not a requirement that every domain use every notation.

A local grammar must declare its profile and imports. Two profiles may assign different meanings or precedence to the same glyph. GORN must not resolve such collisions using one hidden global precedence table.

### 6.2 Surface form and semantic core

Keep at least two representations:

- **Surface representation:** exact source notation, glyph choice, spacing, grouping, indices, local grammar profile and source map.
- **Semantic representation:** typed, domain-aware mathematical objects and relations in a shared core IR.

A third proof/evidence layer may attach derivations, assumptions, proof obligations and provenance without erasing the surface form.

Equivalent expressions may map to a common semantic object while retaining their original notation. For example, a finite sum may be written in sigma notation, as a function call, or as a fold. Those forms may share a semantic node, but GORN must preserve which grammar produced each expression.

### 6.3 Ambiguity policy

When more than one parse is valid:

1. use the explicitly selected local grammar profile;
2. use declared imports and local bindings;
3. preserve ambiguity as a parse forest when the grammar permits multiple readings;
4. request an explicit disambiguator when semantics cannot safely select one reading.

Never silently rewrite an expression merely to make it fit a uniform grammar.

### 6.4 Mathematical correctness gates

A syntax profile is not complete merely because it parses. It must define:

- well-formedness and binding rules;
- type/domain conditions for every operator;
- dimensional or unit constraints when relevant;
- equivalence and normalization rules;
- source-preserving pretty-printing;
- proof obligations for transformations;
- counterexamples and negative fixtures;
- cross-profile interoperability rules that do not collapse independent axiomatic systems.

## 7. Russian overloaded prose: separate corpus

The 66 Russian sentences are not programming-language samples. Keep them in a separate natural-language corpus for studying syntactic ambiguity, repetition, self-reference, contradiction, nominalization and semantic circularity.

Do not feed them to QCS as code. For GORN they may be useful only as metalinguistic examples: they can test explanations, definitions and ambiguity reports, but they do not define mathematical objects or axioms by themselves.

## 8. Suggested acceptance checklist

- [ ] Every source specimen has a stable ID and provenance.
- [ ] Valid external syntax is not confused with valid Pytyliki syntax.
- [ ] Malformed Markdown-corrupted specimens are preserved separately from corrected variants.
- [ ] Hypothetical language names remain clearly marked as unverified.
- [ ] Pytyliki's current QCS and `system(array)` boundaries remain unchanged unless separately versioned.
- [ ] Positive and negative native fixtures cover exact boundary conditions.
- [ ] Parser diagnostics are deterministic, bounded and source-aware.
- [ ] No fixture is executed or allowed to access external resources.
- [ ] GORN profiles retain local grammar diversity and share semantics only through explicit mappings.
- [ ] Source notation, assumptions and proof provenance survive semantic normalization.

**Maturity note:** this document is a test-design proposal. It does not assert that the listed corpus, a universal syntax engine, a GORN parser, or additional Pytyliki grammar support has already been implemented.
