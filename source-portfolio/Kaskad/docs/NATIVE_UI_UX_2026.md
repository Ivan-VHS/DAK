# Kaskad — Native UI/UX Standard 2026

## Product surface
Kaskad is an exact finite K3 arithmetic/research workbench. The canonical GUI is the existing Tkinter desktop calculator. The interface must emphasise exact operands, selected operation, exact result and auditable representation details; it must never imply floating-point approximation.

## Visual system — IVHS Triad 22
Use a light-first workspace: Bright Ivory (#FCFBF7), white fields/cards (#FFFFFF), Alabaster panels (#F2F2F0), Pitch Black text (#0A0A0A), Iron Fog secondary text (#4A4A4A), Silver Hairline (#D4D4D4), Solar Punch action (#FFE600), Lemon Mist selection (#FFF9B0). Yellow controls always use black text. The result/details console may remain black with white monospace text as a distinct technical surface.

## Information architecture
- Operand entry with independent left/right fields.
- Operation selector (add, subtract, multiply, compare).
- One primary “Calculate exactly” action.
- Result headline and canonical K3 representation.
- Details: integer form, groups, depth, valuation and round-trip verification.
- Accessible examples/help and input-limit/error explanation.

## Interaction contract
- Validate both operands before dispatch and preserve the 120-character limit.
- Keep exact result and derivation visibly distinct.
- Preserve copyable result details and keyboard navigation.
- Use inline validation for field-level errors where practical; reserve dialogs for blocking errors.
- Do not claim a mathematical conjecture is proven by a calculation or test.

## Native implementation
Continue with Python + Tkinter/ttk and the existing K3 core functions. Keep computation outside presentation concerns; no webview or new GUI runtime.

## Acceptance checks
Run Python syntax checks and K3 arithmetic/property tests. Verify empty, malformed, boundary, long-input and exact round-trip cases; check contrast, keyboard operation and high-DPI sizing.
