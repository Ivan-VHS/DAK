"""Compatibility entry point for the pre-migration service command."""

from dak_services.cli import main

raise SystemExit(main())
