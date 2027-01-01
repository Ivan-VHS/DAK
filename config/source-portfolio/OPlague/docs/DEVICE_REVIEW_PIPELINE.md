# Read-only device review pipeline

The Python API exposes build_device_review(devices, drivers, ...) as one
orchestration entry point for the existing exact-ID candidate graph, dry-run
plan, candidate-coverage summary, and optional reference/candidate metric
matrix.

The report is evidence-only. It never installs, stages, removes, disables,
downloads or loads driver packages. An exact identifier edge remains a
candidate, not a compatibility, signature, provenance or safety verdict.
All host-specific and privileged action decisions remain outside this pipeline.

Example:

    from tools.review_pipeline import build_device_review

    report = build_device_review(
        devices,
        drivers,
        host_architecture="x64",
        reference_profiles=reference_profiles,
        candidate_profiles=candidate_profiles,
    )
