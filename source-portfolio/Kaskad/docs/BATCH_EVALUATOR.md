K3 batch evaluator
==================

The package exports evaluate_batch(operations) as one high-level entry point
for a sequence of exact K3 operations. Every entry has exactly two keys:
op (a supported operation name) and args (its positional argument list).

The batch is capped at 4096 operations, preserves order and exact return types
including Fraction, and raises K3BatchError with the failed operation index
and name. A failing batch returns no partial result tuple.

Example:

    from kaskad_k3 import evaluate_batch

    results = evaluate_batch([
        {"op": "add", "args": ["1k", "2"]},
        {"op": "distance", "args": [1000, 0]},
        {"op": "residue", "args": [1002003, 2]},
    ])

The original single-operation functions remain public and unchanged. The batch
API composes them; it does not approximate arithmetic, coerce exact values to
floating point, or turn mathematically distinct operations into aliases.
