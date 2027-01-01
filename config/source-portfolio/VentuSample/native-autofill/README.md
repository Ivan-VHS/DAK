# VentuSample native auto-fill planner

Swift 6 interface backed by a bounded C11 planner. It proposes a deterministic plugin chain for requested signal capabilities, subject to plugin availability, explicit user approval, declared dependencies and an integer cost budget.

This module is proposal-only: it never loads a binary, instantiates DSP, mutates a session or touches an audio device. The existing VentuSample plugin host remains the sole owner of plugin lifecycle and execution. Incomplete plans preserve their missing-capability mask for the UI instead of pretending every request can be satisfied.

Run `swift test --package-path native-autofill` from the repository root. The planner is limited to 64 candidates and 16 proposed plugins.