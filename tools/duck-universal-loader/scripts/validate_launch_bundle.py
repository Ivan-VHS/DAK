#!/usr/bin/env python3
"""Convenience entry point for the loader's offline verification command."""
from __future__ import annotations

import sys

from duck_loader import main


if __name__ == "__main__":
    raise SystemExit(main(["verify", *sys.argv[1:]]))
