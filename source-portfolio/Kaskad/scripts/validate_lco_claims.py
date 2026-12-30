from __future__ import annotations

import json
import re
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / "research" / "continuity" / "claims.v1.json"
CANONICAL_PATH = ROOT / "docs" / "LIFE_CONTINUITY_OBSERVATORY_V1.md"
EXPECTED_ANCHORS = {f"H{number}" for number in range(1, 9)}
ALLOWED_STATUS = {"hypothesis"}


def validate_lco_claim_registry(
    registry: Any,
    canonical_text: str,
) -> list[str]:
    """Validate the LCO hypothesis index against the canonical research text.

    This checks repository integrity and epistemic boundaries only. It does not
    validate whether a scientific hypothesis is true or whether evidence is
    sufficient for a status promotion.
    """
    errors: list[str] = []
    if not isinstance(registry, dict):
        return ["registry must be a JSON object"]

    if registry.get("schema") != "kaskad.lco-claims.v1":
        errors.append("unexpected LCO claim registry schema")
    if registry.get("version") != "1.1.0":
        errors.append("registry version must be 1.1.0")

    canonical = registry.get("canonical_source")
    if not isinstance(canonical, dict) or canonical.get("path") != "docs/LIFE_CONTINUITY_OBSERVATORY_V1.md":
        errors.append("canonical_source must point to the LCO source document")

    claims = registry.get("claims")
    if not isinstance(claims, list):
        return errors + ["claims must be an array"]

    seen_ids: set[str] = set()
    seen_anchors: set[str] = set()
    for index, claim in enumerate(claims):
        label = f"claims[{index}]"
        if not isinstance(claim, dict):
            errors.append(f"{label} must be an object")
            continue

        claim_id = claim.get("id")
        anchor = claim.get("anchor")
        if not isinstance(claim_id, str) or not re.fullmatch(r"LCO-H[1-8]", claim_id):
            errors.append(f"{label}.id must be LCO-H1 through LCO-H8")
        elif claim_id in seen_ids:
            errors.append(f"duplicate claim id: {claim_id}")
        else:
            seen_ids.add(claim_id)

        if not isinstance(anchor, str) or anchor not in EXPECTED_ANCHORS:
            errors.append(f"{label}.anchor must be H1 through H8")
        elif anchor in seen_anchors:
            errors.append(f"duplicate canonical anchor: {anchor}")
        else:
            seen_anchors.add(anchor)

        if claim.get("status") not in ALLOWED_STATUS:
            errors.append(f"{label} may only remain an open hypothesis in this registry")
        if not isinstance(claim.get("statement"), str) or not claim["statement"].strip():
            errors.append(f"{label}.statement must be non-empty")
        for field in ("required_evidence", "falsifiers", "limitations"):
            values = claim.get(field)
            if not isinstance(values, list) or not values or any(
                not isinstance(value, str) or not value.strip() for value in values
            ):
                errors.append(f"{label}.{field} must contain non-empty entries")

        if isinstance(anchor, str) and anchor in EXPECTED_ANCHORS:
            if not re.search(rf"\b{re.escape(anchor)}\s*[—-]", canonical_text):
                errors.append(f"canonical LCO document is missing {anchor}")

    if seen_anchors != EXPECTED_ANCHORS:
        missing = sorted(EXPECTED_ANCHORS - seen_anchors)
        extra = sorted(seen_anchors - EXPECTED_ANCHORS)
        if missing:
            errors.append("missing claim anchors: " + ", ".join(missing))
        if extra:
            errors.append("unexpected claim anchors: " + ", ".join(extra))

    if len(claims) != 8:
        errors.append("LCO v1 register must contain exactly eight tracked hypotheses")

    return errors


def main() -> int:
    try:
        registry = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
        canonical_text = CANONICAL_PATH.read_text(encoding="utf-8")
    except (OSError, json.JSONDecodeError) as error:
        print(f"LCO claim registry: FAIL ({error})")
        return 1

    errors = validate_lco_claim_registry(registry, canonical_text)
    if errors:
        for error in errors:
            print(f"FAIL: {error}")
        return 1

    print("LCO claim registry integrity: PASS (H1-H8, unique IDs, falsifiers and limitations).")
    print("Epistemic gate: all entries remain hypotheses; no automatic promotion is performed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
