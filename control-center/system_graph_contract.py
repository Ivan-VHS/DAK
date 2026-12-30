"""Validation for the machine-readable DAK System Atlas graph."""

import re
from pathlib import Path

ROADMAP_SCHEMA = "ivan-vhs.duckos-full-system-roadmap.v1"
MATURITY_VALUES = {
    "native_partially_verified",
    "policy_only",
    "host_only",
    "planned",
}


def _safe_repo_path(value, label, repository_root, errors):
    if not isinstance(value, str) or not value.strip():
        errors.append(label + " must be a non-empty repository-relative path")
        return
    if "\\" in value or "\x00" in value or value.startswith("/"):
        errors.append(label + " must be a repository-relative path")
        return

    parts = value.split("/")
    if any(part in ("", ".", "..") or ":" in part for part in parts):
        errors.append(label + " contains an unsafe path segment")
        return

    root = Path(repository_root).resolve()
    candidate = root.joinpath(*parts).resolve()
    try:
        candidate.relative_to(root)
    except ValueError:
        errors.append(label + " resolves outside the repository")


def validate_roadmap(data, repository_root):
    """Return (errors, domain_count, dependency_count) without executing data."""
    errors = []
    if not isinstance(data, dict):
        return ["system roadmap root must be an object"], 0, 0

    if data.get("schema") != ROADMAP_SCHEMA:
        errors.append("system roadmap schema is not recognized")
    if data.get("version") != 1:
        errors.append("system roadmap version must be 1")

    declared_maturity = data.get("maturity_values")
    if (
        not isinstance(declared_maturity, list)
        or len(declared_maturity) != len(MATURITY_VALUES)
        or any(not isinstance(item, str) for item in declared_maturity)
        or set(declared_maturity) != MATURITY_VALUES
    ):
        errors.append("system roadmap maturity_values must match the supported states")

    domains = data.get("domains")
    if not isinstance(domains, list) or not domains:
        errors.append("system roadmap domains must be a non-empty array")
        return errors, 0, 0

    by_id = {}
    numbers = set()
    dependency_count = 0

    for index, domain in enumerate(domains):
        prefix = "domains[" + str(index) + "]"
        if not isinstance(domain, dict):
            errors.append(prefix + " must be an object")
            continue

        domain_id = domain.get("id")
        if not isinstance(domain_id, str) or not domain_id.strip():
            errors.append(prefix + ".id must be a non-empty string")
            continue
        if not re.fullmatch(r"[a-z][a-z0-9-]*", domain_id):
            errors.append(prefix + ".id must be a lowercase identifier")
        if domain_id in by_id:
            errors.append("duplicate system domain id: " + domain_id)
            continue
        by_id[domain_id] = domain

        number = domain.get("number")
        if not isinstance(number, int) or isinstance(number, bool) or number < 1:
            errors.append(prefix + ".number must be a positive integer")
        elif number in numbers:
            errors.append("duplicate system domain number: " + str(number))
        else:
            numbers.add(number)

        for field in ("title", "current_boundary", "next_gate"):
            value = domain.get(field)
            if not isinstance(value, str) or not value.strip():
                errors.append(prefix + "." + field + " must be a non-empty string")

        if not isinstance(domain.get("maturity"), str) or domain.get("maturity") not in MATURITY_VALUES:
            errors.append(prefix + ".maturity is not recognized")

        dependencies = domain.get("depends_on")
        if not isinstance(dependencies, list):
            errors.append(prefix + ".depends_on must be an array")
            dependencies = []
        if any(not isinstance(item, str) or not item for item in dependencies):
            errors.append(prefix + ".depends_on must contain non-empty domain ids only")
        valid_dependencies = [item for item in dependencies if isinstance(item, str)]
        if len(valid_dependencies) != len(set(valid_dependencies)):
            errors.append(prefix + ".depends_on contains duplicate ids")
        dependency_count += len(dependencies)

        for field in ("current_evidence", "verification"):
            paths = domain.get(field)
            if not isinstance(paths, list):
                errors.append(prefix + "." + field + " must be an array")
                continue
            for path_index, path in enumerate(paths):
                _safe_repo_path(
                    path,
                    prefix + "." + field + "[" + str(path_index) + "]",
                    repository_root,
                    errors,
                )

        acceptance = domain.get("acceptance", [])
        if not isinstance(acceptance, list) or any(
            not isinstance(item, str) or not item.strip() for item in acceptance
        ):
            errors.append(prefix + ".acceptance must be an array of non-empty strings")

    for domain_id, domain in by_id.items():
        dependencies = domain.get("depends_on", [])
        if not isinstance(dependencies, list):
            continue
        for dependency in dependencies:
            if not isinstance(dependency, str):
                continue
            if dependency not in by_id:
                errors.append(domain_id + " references unknown dependency: " + dependency)
            elif dependency == domain_id:
                errors.append(domain_id + " cannot depend on itself")

    visiting = set()
    visited = set()
    cycles = set()

    def visit(domain_id):
        if domain_id in visiting:
            cycles.add(domain_id)
            return
        if domain_id in visited or domain_id not in by_id:
            return

        visiting.add(domain_id)
        dependencies = by_id[domain_id].get("depends_on", [])
        if isinstance(dependencies, list):
            for dependency in dependencies:
                if isinstance(dependency, str) and dependency in by_id:
                    visit(dependency)
        visiting.remove(domain_id)
        visited.add(domain_id)

    for domain_id in by_id:
        visit(domain_id)

    for domain_id in sorted(cycles):
        errors.append("system roadmap contains a dependency cycle at " + domain_id)

    return errors, len(by_id), dependency_count
