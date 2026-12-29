## Native Workbench Studio UI

The desktop entry point `desktop/kaskad_desktop.py` launches the native Tk
Workbench in a 16:9-first, display-aware window. The three-pane composition
uses the existing Noir / Chalk / Signal Yellow token contract and the flat
Chronos component-geometry adapter: operation inputs on the left, an exact
result and positional coefficient laboratory in the center, and K3 metadata
plus local session history on the right.

The coefficient chart is generated only from `kaskad_k3.to_groups`. Groups
are shown least-significant-first; each plotted coefficient is the actual
canonical radix-1000 group in the range 0–999. The inspector reports
`kaskad_k3.k3_depth` and `valuation_1000` without conflating positional
depth with trailing-zero valuation. Compare mode plots the exact difference
while displaying the integer-order relation separately.

The workbench intentionally does not claim general PDE, quantum-mechanical,
or arbitrary symbolic-solving support. It visualizes operations provided by
the current K3 package. The operation model is separated from Tk widgets and
covered by `tests/test_workbench_studio.py`. The native layout is vector
based, DPI aware on Windows, and has no 1440-pixel width ceiling, allowing
large 16:9 and 8K displays to use the available workspace.
