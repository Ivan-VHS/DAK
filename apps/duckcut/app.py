"""DuckCut desktop entry point for DAK's user-space application launcher."""
from __future__ import annotations

import sys
from pathlib import Path

APP_ROOT = Path(__file__).resolve().parent
REPO_ROOT = APP_ROOT.parents[1]
REAPER_ROOT = REPO_ROOT / "projects" / "reaper"
if REAPER_ROOT.is_dir() and str(REAPER_ROOT) not in sys.path:
    sys.path.insert(0, str(REAPER_ROOT))

from duckcut.ui import main


if __name__ == "__main__":
    raise SystemExit(main())
