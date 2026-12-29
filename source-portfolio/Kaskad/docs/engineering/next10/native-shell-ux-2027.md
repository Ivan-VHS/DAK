# Native Shell UX 2027 — NEXT-10

## Outcome
Improve the existing Tk K3 arithmetic workbench and the separate native Win32 Research Workbench / Function Access utilities with larger targets, visible focus, keyboard-first navigation and clear section hierarchy. Preserve exact arithmetic bounds, selected-file read-only research and connected-handler capability gates.

## Known / Inferred / Unknown
- **Known:** Kaskad has an active Windows-only C11 Research Workbench, a separate Function Access GUI, and portable catalog/registry/search tests. Research files and proof records remain authoritative.
- **Inferred:** Keyboard shortcuts and better target sizing improve navigation without requiring a new UI framework or changing mathematical source material.
- **Unknown:** Actual Windows DPI, RichEdit fallback and keyboard focus require Windows CI and desktop verification.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inventory Tk K3 and Win32 workbenches | Establish active UI surfaces and no-mutation rules | Tk arithmetic app, CMake, docs and Win32 sources inspected | Do not edit axioms/proofs/claim status | High | Complete |
| 2 | Improve Research Workbench search/action target sizes | Search and file actions are the frequent path | DPI-scaled 44px controls and taller Library rows | Preserve adaptive Inspector hiding | High | Implemented |
| 3 | Add Research Workbench keyboard accelerators | Improve navigation without new commands | F5, Ctrl+F, Ctrl+O and Escape routes | Search remains selected-file-only | High | Implemented |
| 4 | Improve Function Access zone hierarchy | Make registry purpose and capability boundary scannable | Search, Matches and route/maturity/boundary labels | Never enable unconnected actions | High | Implemented |
| 5 | Add Function Access keyboard paths | Reuse existing action dispatch | F5 and Ctrl+Enter invoke selected connected C handler; Ctrl+F/Escape operate search | Preserve registry gate | High | Implemented |
| 6 | Harden Win32 input lifecycle and improve Tk K3 navigation | Avoid message-loop errors and shorten common arithmetic workflow | HACCEL released / GetMessage errors handled; Tk focus, F5/Ctrl+Enter and operand shortcuts wired | Verify Windows message pump and Tk focus on supported hosts | High | Implemented |
| 7 | Update workbench and Function Access documentation | Keep operational contracts accurate | Docs explain shortcuts, target sizing and limits | No claim that computation is proof | High | Implemented |
| 8 | Run portable C11 and Python/Tk tests | Verify registry and calculator paths | CMake/CTest and Tk smoke/tests | Not run in this environment | Medium | Ready for CI |
| 9 | Build and smoke-test Windows Win32 and Tk desktop targets | Win32 input routes and desktop focus need host verification | Windows CI build plus K3 calculation/keyboard smoke | Needs Windows runner and interactive Tk host | High | Pending |
| 10 | Resolve CI/review findings | Delivery gate | Green CI, resolved reviews and preserved provenance | Keep changes narrow | Medium | Pending |
