"""Chirva: bounded, deterministic structural generation for Kaskad."""

from .engine import (
    ChirvaError,
    Edge,
    Node,
    Structure,
    StructureMetrics,
    StructureProfile,
    generate_structure,
    structure_metrics,
    validate_structure,
)

__all__ = [
    "ChirvaError",
    "Edge",
    "Node",
    "Structure",
    "StructureMetrics",
    "StructureProfile",
    "generate_structure",
    "structure_metrics",
    "validate_structure",
]

__version__ = "0.1.0"
