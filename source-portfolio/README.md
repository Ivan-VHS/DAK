# Source portfolio — archived repository snapshots

This directory contains imported snapshots of other Ivan-VHS repositories. It is a reference/archive surface, not an additional source of truth and not a place to maintain independent checklists or duplicated implementation roadmaps.

The canonical source for each project is its own GitHub repository. Its current subsystem ownership, integration order and active requirements are defined by that repository's `.architecture/system-core.v1.json`, with the accompanying `SYSTEM_CORE.md` and `python tools/validate_system_core.py` gate.

Do not copy old numbered registers from these snapshots back into active planning. When a mirrored snapshot differs from the owner repository, the owner repository wins. Duck OS kernel code and contracts remain owned by the DAK repository's primary source tree, not by another project's mirrored snapshot.
