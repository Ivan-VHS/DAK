"""Kaskad Workbench desktop entry point."""
from __future__ import annotations

from pathlib import Path
import sys

_SOURCE_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(_SOURCE_ROOT / "src"))
sys.path.insert(0, str(_SOURCE_ROOT / "design-system"))

from workbench_studio import KaskadWorkbench  # noqa: E402


if __name__ == "__main__":
    KaskadWorkbench().mainloop()
