# Programming Mechanisms Vocabulary v1

**Version:** 1.0.0 · **Status:** specified metadata mirror; not an executable language feature.

## Purpose

Pytyliki carries the controlled programming/code-authoring terminology used across the Reaper toolchain. The registry is mirrored from Reaper, its canonical owner, so native inspection reports and documentation can use stable concept IDs instead of inventing local synonyms.

- Registry: [`contracts/programming_mechanisms.v1.json`](../contracts/programming_mechanisms.v1.json)
- Schema: [`schemas/programming-mechanisms.v1.schema.json`](../schemas/programming-mechanisms.v1.schema.json)
- Canonical owner: [Reaper vocabulary contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PROGRAMMING_MECHANISMS_V1.md)

## Vocabulary

| ID | Label | Role |
|---|---|---|
| pm-001 | Programming Source Code Device | `source_authoring` |
| pm-002 | Software Development Program Code Apparatus | `software_development` |
| pm-003 | Code Writing Programming Code Mechanism | `code_authoring` |
| pm-004 | Computer Programming Computer Code Engine | `programming_engineering` |
| pm-005 | Software Engineering Software Code Equipment | `software_engineering` |
| pm-006 | Program Authoring Codebase Machinery | `program_authoring` |
| pm-007 | Code Generation Script Automaton | `code_generation` |
| pm-008 | Code Implementation Instructions Robot | `code_implementation` |
| pm-009 | Algorithm Design Commands Computer | `algorithm_design` |
| pm-010 | Scriptwriting Syntax Processor | `syntax_processing` |
| pm-011 | Source Coding Program Instructions Hardware | `source_coding` |
| pm-012 | Application Development Machine Code System | `application_development` |
| pm-013 | Program Development Assembly Code Instrument | `program_development` |
| pm-014 | Software Construction Binary Code Appliance | `software_construction` |
| pm-015 | Code Crafting Executable Code Contraption | `code_crafting` |
| pm-016 | System Programming Code Structure Construct | `system_programming` |
| pm-017 | Algorithmic Programming Code Syntax Machine Unit | `algorithmic_programming` |
| pm-018 | Code Creation Programming Script Computing Device | `code_creation` |
| pm-019 | Program Synthesis Software Instructions Processing Unit | `program_synthesis` |
| pm-020 | Software Implementation Algorithmic Instructions Mechanical System | `software_implementation` |

## Pytyliki ownership boundary

This catalog does not turn Pytyliki into a second owner of Reaper grammar or a general-purpose source compiler. QCS remains bounded static source inspection: it tokenizes and validates its documented syntax, reports diagnostics and does not compile or execute inspected input. C11 remains the shipped implementation language; hardware, ABI and compute operations retain their existing explicit contracts.

The vocabulary may label documentation, inspection categories or future read-only report metadata. It must not:
- execute source or generate machine code;
- add implicit syntax to QCS or PFL;
- trigger hardware access, driver loading, firmware writes or network activity;
- duplicate Reaper policy or language semantics.

## Acceptance checks

1. The mirror contains the same twenty IDs, labels and roles as Reaper v1.
2. The JSON mirror validates against the mirrored schema.
3. Consumers treat labels as exact metadata, not executable aliases.
4. Existing C11, QCS, PFL and Reaper integration behavior remains unchanged.
