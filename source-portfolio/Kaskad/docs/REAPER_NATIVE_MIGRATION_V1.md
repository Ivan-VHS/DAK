# Reaper-native migration contract

**Status:** planning contract; Python cutover is not complete.  
**Target:** Reaper language for canonical K3 behavior, native C11 for bounded arithmetic primitives where performance or exact-width operations require it.

## What must move

Migrate the Python K3 package and all Python-driven tests, examples, release packaging and desktop launch paths. Preserve the published finite K3 representation exactly: radix 1000, canonical coefficients 0–999, positional group ordering, zero-padding rules and the existing k separator semantics. Preserve exact integer and rational arithmetic; do not replace exact values with floating-point approximations.

## Target architecture

- Reaper defines parsing, formatting, normalization, comparison, finite arithmetic, serialization and the public command contracts.
- Native C11 owns checked limb/group arithmetic and any platform-specific desktop bridge. Its API is versioned, allocation-bounded and independently testable.
- Reaper and native C11 share the same golden vectors and canonical JSON schema. One source of truth governs semantics.
- The research website remains a static presentation surface and does not become the computational authority.

## Required migration gates

1. Freeze canonical positive/negative vectors for parse, normalize, add, subtract, multiply, divide/modulo, compare, formatting and serialization.
2. Add adversarial cases for empty groups, leading/trailing zero groups, maximum coefficients, very long inputs, overflow and malformed separators.
3. Implement the canonical Reaper module and C11 arithmetic API against the same vectors.
4. Differentially compare every result with the current exact implementation; compare exact rational numerator/denominator pairs.
5. Port CLI, Workbench entry points and release packaging away from Python. The native application must operate without a Python interpreter or Python wheel.
6. Delete the Python package only after native/Reaper parity, documentation and published release workflows pass.

## Definition of done

A Python-absent clean build runs all tests and finite K3 workflows, produces identical canonical output, and builds the Workbench package without Python tooling. No floating-point fallback may silently replace exact arithmetic.
