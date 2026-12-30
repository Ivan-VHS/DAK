"""Compatibility entry point for the correctly named OPlague application."""

import sys

from oplague import inspect_package, parse_inf_text
from oplage_app import list_pnp_devices, main


def package_smoke_test() -> int:
    """Check that the frozen workbench imports its canonical inspection surface."""
    from oplage_app import bounded_text_size

    if bounded_text_size(12, 10) != 18:
        print("OPLAGUE_DESKTOP_PACKAGE_SMOKE: bounded UI utility failed", file=sys.stderr)
        return 1
    if not callable(inspect_package) or not callable(parse_inf_text) or not callable(list_pnp_devices):
        print("OPLAGUE_DESKTOP_PACKAGE_SMOKE: required inspection entry points are missing", file=sys.stderr)
        return 1
    print("OPLAGUE_DESKTOP_PACKAGE_SMOKE:PASS")
    return 0


if __name__ == "__main__":
    if "--smoke-test" in sys.argv:
        raise SystemExit(package_smoke_test())
    raise SystemExit(main())
