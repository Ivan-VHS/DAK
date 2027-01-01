"""Legacy import compatibility. New applications should import dak_tools."""

from pathlib import Path

from dak_tools import __version__

__path__ = [str(Path(__file__).resolve().parent.parent / "dak_tools")]
