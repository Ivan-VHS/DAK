"""Legacy import compatibility. New applications should import dak_services."""

from pathlib import Path

from dak_services import __version__

__path__ = [str(Path(__file__).resolve().parent.parent / "dak_services")]
