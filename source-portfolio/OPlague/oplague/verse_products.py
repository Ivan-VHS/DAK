"""Read-only access to the verse-derived OPlague product portfolio.

The registry is planning metadata, not evidence that every described product ships.
"""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any


_REGISTRY_PATH = Path(__file__).resolve().parents[1] / "data" / "verse-product-registry.v1.json"
_SCHEMA_ID = "ivan-vhs.verse-product-registry/v1"
_EXPECTED_COUNT = 44
_ALLOWED_KINDS = {"application", "framework", "tool"}
_ALLOWED_STATUS = "specified-not-implemented"


class ProductRegistryError(ValueError):
    """Raised when the product registry violates its versioned contract."""


@dataclass(frozen=True, slots=True)
class ProductDefinition:
    product_id: str
    source_line_id: str
    slug: str
    name: str
    product_kind: str
    source_concept: str
    functional_scope: str
    native_stack: str
    implementation_status: str
    safety_boundary: str


def _required_text(record: dict[str, Any], field: str, index: int) -> str:
    value = record.get(field)
    if not isinstance(value, str) or not value.strip():
        raise ProductRegistryError(f"product[{index}].{field} must be a non-empty string")
    return value


def load_product_catalog(path: Path | None = None) -> tuple[ProductDefinition, ...]:
    """Load and validate the complete 44-entry registry without executing payloads."""
    registry_path = path or _REGISTRY_PATH
    try:
        with registry_path.open("r", encoding="utf-8") as stream:
            document = json.load(stream)
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise ProductRegistryError(f"cannot read product registry: {exc}") from exc

    if not isinstance(document, dict):
        raise ProductRegistryError("registry root must be an object")
    if document.get("schema") != _SCHEMA_ID or document.get("version") != 1:
        raise ProductRegistryError("unsupported product registry schema or version")
    if document.get("repository") != "Ivan-VHS/OPlague":
        raise ProductRegistryError("registry repository identity mismatch")
    if document.get("total_products") != _EXPECTED_COUNT:
        raise ProductRegistryError("total_products must equal 44")

    records = document.get("products")
    if not isinstance(records, list) or len(records) != _EXPECTED_COUNT:
        raise ProductRegistryError("products must contain exactly 44 entries")

    result: list[ProductDefinition] = []
    seen_ids: set[str] = set()
    seen_lines: set[str] = set()

    for index, record in enumerate(records):
        if not isinstance(record, dict):
            raise ProductRegistryError(f"product[{index}] must be an object")

        product_id = _required_text(record, "product_id", index)
        source_line_id = _required_text(record, "source_line_id", index)
        product_kind = _required_text(record, "product_kind", index)
        implementation_status = _required_text(record, "implementation_status", index)

        if product_id != f"OPlague-{source_line_id}":
            raise ProductRegistryError(f"product[{index}] identity does not match its source line")
        if source_line_id in seen_lines or product_id in seen_ids:
            raise ProductRegistryError(f"duplicate product or source line: {product_id}")
        if product_kind not in _ALLOWED_KINDS:
            raise ProductRegistryError(f"unsupported product kind: {product_kind}")
        if implementation_status != _ALLOWED_STATUS:
            raise ProductRegistryError(f"invalid implementation status: {implementation_status}")

        seen_ids.add(product_id)
        seen_lines.add(source_line_id)
        result.append(
            ProductDefinition(
                product_id=product_id,
                source_line_id=source_line_id,
                slug=_required_text(record, "slug", index),
                name=_required_text(record, "name", index),
                product_kind=product_kind,
                source_concept=_required_text(record, "source_concept", index),
                functional_scope=_required_text(record, "functional_scope", index),
                native_stack=_required_text(record, "native_stack", index),
                implementation_status=implementation_status,
                safety_boundary=_required_text(record, "safety_boundary", index),
            )
        )

    expected_lines = {f"L{i:02d}" for i in range(1, 45)}
    if seen_lines != expected_lines:
        raise ProductRegistryError("source lines must cover L01 through L44 exactly once")

    return tuple(result)


def find_product(product_id: str, path: Path | None = None) -> ProductDefinition | None:
    """Return one product by stable identity; unknown identifiers return None."""
    return next(
        (item for item in load_product_catalog(path) if item.product_id == product_id),
        None,
    )


def products_for_source_line(
    source_line_id: str, path: Path | None = None
) -> tuple[ProductDefinition, ...]:
    """Return all products derived from a source line (one per repository portfolio)."""
    return tuple(
        item for item in load_product_catalog(path) if item.source_line_id == source_line_id
    )
