"""DAK's declarative component catalogue and dependency planner."""

from .registry import (
    DEFAULT_REGISTRY,
    ComponentFabric,
    ComponentFabricError,
    load_registry,
    validate_registry,
)

__all__ = [
    "DEFAULT_REGISTRY",
    "ComponentFabric",
    "ComponentFabricError",
    "load_registry",
    "validate_registry",
]
