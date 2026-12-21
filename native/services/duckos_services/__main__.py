"""Module entry point for the DAK native user-space service CLI."""

from .cli import main

if __name__ == "__main__":
    raise SystemExit(main())
