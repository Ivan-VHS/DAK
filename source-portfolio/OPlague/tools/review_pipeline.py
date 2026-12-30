"""Compose OPlague's read-only device evidence into one review operation."""
from __future__ import annotations

from collections.abc import Mapping, Sequence
from typing import Any

from .device_graph import build_dry_run_plan
from .metric_analysis import compare_profile_matrix

MAX_REVIEW_RECORDS = 20_000


def build_device_review(
    devices: Sequence[Mapping[str, Any]],
    drivers: Sequence[Mapping[str, Any]],
    *,
    host_architecture: str | None = None,
    reference_profiles: Sequence[Mapping[str, Any]] | None = None,
    candidate_profiles: Sequence[Mapping[str, Any]] | None = None,
    metric_weights: Mapping[str, Any] | None = None,
) -> dict[str, Any]:
    """Build one complete, read-only review from device, driver and metric evidence.

    This orchestrates existing exact-ID graph construction, dry-run planning,
    candidate coverage and optional pairwise profile analysis. It never installs,
    downloads, stages, disables or otherwise changes devices or drivers.
    """
    if not isinstance(devices, (list, tuple)) or len(devices) > MAX_REVIEW_RECORDS:
        raise ValueError(f"devices must be a sequence of at most {MAX_REVIEW_RECORDS} records")
    if not isinstance(drivers, (list, tuple)) or len(drivers) > 5_000:
        raise ValueError("drivers must be a sequence of at most 5000 records")

    plan = build_dry_run_plan(
        devices, drivers, host_architecture=host_architecture
    )
    metric_review = None
    has_reference = reference_profiles is not None
    has_candidate = candidate_profiles is not None
    if has_reference != has_candidate:
        raise ValueError("reference_profiles and candidate_profiles must be supplied together")
    if has_reference:
        if not isinstance(reference_profiles, (list, tuple)) or not isinstance(candidate_profiles, (list, tuple)):
            raise TypeError("metric profile collections must be sequences")
        if not reference_profiles or not candidate_profiles:
            raise ValueError("metric profile collections must be non-empty when supplied")
        metric_review = compare_profile_matrix(
            reference_profiles, candidate_profiles, metric_weights
        )

    return {
        "schema": "oplague.device-review.v1",
        "dry_run": plan,
        "candidate_coverage": plan["candidate_coverage"],
        "metric_review": metric_review,
        "read_only": True,
        "privileged_action_performed": False,
        "decision": "manual_review_required",
        "semantics": (
            "This report composes discovery evidence only. Exact identifier matches "
            "and metric comparisons do not establish driver compatibility, signature "
            "validity, vendor provenance, safety, or authorization to install."
        ),
    }
