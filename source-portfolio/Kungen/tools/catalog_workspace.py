"""Read-only unified workspace over Kungen's canonical learning catalogues.

The source catalogues remain authoritative. This module links their stable IDs,
reports unresolved taxonomy/stance references for editorial review, and keeps
candidate material distinct from instructor-approved curriculum.
"""
from __future__ import annotations

import json
from pathlib import Path
from typing import Any


WORKSPACE_SCHEMA = "kungen.catalog-workspace.v1"

_DATASETS = {
    "techniques": "data/technique-catalog.json",
    "taxonomy": "data/technique-taxonomy.json",
    "kata": "data/kata-catalog.json",
    "renkei_index": "data/renkei-index.json",
    "low_transition": "data/low-transition-renkei.json",
    "preparation": "data/kcs-preparation.json",
}


class CatalogWorkspaceError(ValueError):
    """Invalid catalog structure or a broken canonical-source relationship."""


def _read_json(root: Path, relative_path: str) -> dict[str, Any]:
    path = root / relative_path
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise CatalogWorkspaceError(f"cannot read {relative_path}: {error}") from error
    if not isinstance(value, dict):
        raise CatalogWorkspaceError(f"{relative_path} must contain a JSON object")
    return value


def load_catalog_inputs(root: Path) -> dict[str, dict[str, Any]]:
    """Load source catalogues without rewriting or normalizing their records."""
    base = Path(root)
    return {
        name: _read_json(base, relative_path)
        for name, relative_path in _DATASETS.items()
    }


def _entries(document: dict[str, Any], key: str, label: str) -> list[dict[str, Any]]:
    values = document.get(key)
    if not isinstance(values, list) or not values:
        raise CatalogWorkspaceError(f"{label}.{key} must be a non-empty list")
    if not all(isinstance(item, dict) for item in values):
        raise CatalogWorkspaceError(f"{label}.{key} must contain objects")
    return values


def _require_unique_ids(values: list[dict[str, Any]], label: str) -> None:
    identifiers = [item.get("id") for item in values]
    if any(not isinstance(value, str) or not value for value in identifiers):
        raise CatalogWorkspaceError(f"{label} contains a missing or invalid ID")
    if len(set(identifiers)) != len(identifiers):
        raise CatalogWorkspaceError(f"{label} contains duplicate IDs")


def build_catalog_workspace(root: Path) -> dict[str, Any]:
    """Build a deterministic link/index report over the canonical source files."""
    return build_catalog_workspace_from_inputs(load_catalog_inputs(root))


def build_catalog_workspace_from_inputs(
    source: dict[str, dict[str, Any]],
) -> dict[str, Any]:
    """Validate in-memory catalogue inputs and build the same read-only projection."""
    missing = set(_DATASETS) - set(source)
    if missing:
        raise CatalogWorkspaceError(f"missing catalogue inputs: {', '.join(sorted(missing))}")

    techniques_doc = source["techniques"]
    taxonomy_doc = source["taxonomy"]
    kata_doc = source["kata"]
    renkei_doc = source["renkei_index"]
    low_doc = source["low_transition"]
    preparation_doc = source["preparation"]

    if techniques_doc.get("system") != "Kungen":
        raise CatalogWorkspaceError("technique catalogue has the wrong system identity")
    if taxonomy_doc.get("system") != "KUNGEN":
        raise CatalogWorkspaceError("technique taxonomy has the wrong system identity")

    techniques = _entries(techniques_doc, "items", "techniques")
    domains = _entries(taxonomy_doc, "domains", "taxonomy")
    kata_forms = _entries(kata_doc, "forms", "kata")
    renkei_entries = _entries(renkei_doc, "entries", "renkei_index")
    low_items = _entries(low_doc, "items", "low_transition")
    low_links = _entries(low_doc, "links", "low_transition")
    preparation_items = _entries(preparation_doc, "items", "preparation")

    for values, label in (
        (techniques, "techniques"),
        (domains, "taxonomy domains"),
        (kata_forms, "kata forms"),
        (renkei_entries, "Renkei index"),
        (low_items, "low-transition compositions"),
        (low_links, "low-transition links"),
        (preparation_items, "preparation drills"),
    ):
        _require_unique_ids(values, label)

    canonical_sequence_source = "docs/method/combination-catalog.md"
    if renkei_doc.get("generated_from") != canonical_sequence_source:
        raise CatalogWorkspaceError("Renkei index must point to the canonical Markdown catalogue")
    if any(item.get("sequence_source") != canonical_sequence_source for item in renkei_entries):
        raise CatalogWorkspaceError("Renkei index entry points away from its canonical source")

    expected_counts = renkei_doc.get("counts", {})
    actual_renkei_counts = {
        "short_linear": sum(1 for item in renkei_entries if item.get("family") == "renkei_linear"),
        "extended": sum(1 for item in renkei_entries if item.get("family") == "renkei_extended"),
        "total": len(renkei_entries),
    }
    if expected_counts != actual_renkei_counts:
        raise CatalogWorkspaceError("Renkei index counts do not match its entries")
    if actual_renkei_counts != {"short_linear": 50, "extended": 50, "total": 100}:
        raise CatalogWorkspaceError("Renkei catalogue must retain the 50 + 50 stable index")

    if len(low_items) != 24 or len(low_links) != 48:
        raise CatalogWorkspaceError("low-transition catalogue must retain 24 compositions and 48 links")
    if any(item.get("status") != "candidate" for item in (*low_items, *low_links)):
        raise CatalogWorkspaceError("low-transition records must remain candidates pending instructor review")
    safety_rule = str(low_doc.get("rule", "")).lower()
    if "partner" not in safety_rule or "instructor" not in safety_rule:
        raise CatalogWorkspaceError("low-transition source must retain its instructor/partner safety boundary")

    preparation_ids = {item["id"] for item in preparation_items}
    if not {"P-01", "P-02", "P-03", "P-04", "P-05"}.issubset(preparation_ids):
        raise CatalogWorkspaceError("the five stable preparation drill IDs must remain present")

    domain_ids = {item["id"] for item in domains if isinstance(item.get("id"), str)}
    technique_prefixes = {
        "-".join(str(item["id"]).split("-")[:2])
        for item in techniques
    }
    unmapped_code_prefixes = sorted(technique_prefixes - domain_ids)

    stance_terms = {
        item.get("term")
        for item in techniques
        if item.get("category") == "stance" and isinstance(item.get("term"), str)
    }
    kata_stances = {
        stance
        for form in kata_forms
        for stance in form.get("primary_stances", [])
        if isinstance(stance, str)
    }
    unresolved_stance_terms = sorted(kata_stances - stance_terms)

    return {
        "schema": WORKSPACE_SCHEMA,
        "sources": dict(_DATASETS),
        "counts": {
            "techniques": len(techniques),
            "taxonomy_domains": len(domains),
            "kata_forms": len(kata_forms),
            "renkei_index": len(renkei_entries),
            "low_transition_compositions": len(low_items),
            "low_transition_links": len(low_links),
            "preparation_drills": len(preparation_items),
        },
        "canonical_relationships": {
            "renkei_sequence_authority": canonical_sequence_source,
            "technique_catalogue_is_source": True,
            "taxonomy_is_classification": True,
            "kata_and_learning_material_are_linked_not_copied": True,
        },
        "learning_progression": {
            "ordered_curriculum_layers": [
                item["id"] for item in taxonomy_doc.get("curriculum_layers", [])
                if isinstance(item, dict) and isinstance(item.get("id"), str)
            ],
            "technique_ids": [item["id"] for item in techniques],
            "kata_form_ids": [item["id"] for item in kata_forms],
            "renkei_linear_ids": [
                item["id"] for item in renkei_entries if item.get("family") == "renkei_linear"
            ],
            "renkei_extended_ids": [
                item["id"] for item in renkei_entries if item.get("family") == "renkei_extended"
            ],
            "preparation_drill_ids": [item["id"] for item in preparation_items],
            "low_transition_composition_ids": [item["id"] for item in low_items],
            "low_transition_link_ids": [item["id"] for item in low_links],
        },
        "editorial_review": {
            "unmapped_technique_code_prefixes": unmapped_code_prefixes,
            "kata_stance_terms_not_in_technique_catalogue": unresolved_stance_terms,
            "low_transition_status": "candidate",
            "low_transition_practice_boundary": low_doc.get("rule"),
        },
        "guardrails": {
            "candidate_records_are_not_instructor_approved": True,
            "catalogue_validation_does_not_certify_historical_provenance": True,
            "sequence_index_does_not_replace_canonical_markdown": True,
        },
    }


__all__ = [
    "WORKSPACE_SCHEMA",
    "CatalogWorkspaceError",
    "load_catalog_inputs",
    "build_catalog_workspace",
    "build_catalog_workspace_from_inputs",
]
