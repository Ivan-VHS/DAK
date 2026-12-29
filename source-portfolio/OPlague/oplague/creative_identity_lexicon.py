"""Read-only access to the versioned creative identity lexicon."""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any


LEXICON_SCHEMA = "creative.identity-lexicon/v1"
LEXICON_PATH = (
    Path(__file__).resolve().parents[1]
    / "federation"
    / "creative_identity_lexicon.v1.json"
)


class LexiconValidationError(ValueError):
    """Raised when a lexicon document violates its versioned contract."""


@dataclass(frozen=True, slots=True)
class LexiconGroup:
    id: str
    canonical_phrase: str
    domain: str
    relation: str
    entry_count: int


@dataclass(frozen=True, slots=True)
class LexiconEntry:
    id: str
    group_id: str
    ordinal: int
    label: str
    relation: str


@dataclass(frozen=True, slots=True)
class CreativeIdentityLexicon:
    groups: tuple[LexiconGroup, ...]
    entries: tuple[LexiconEntry, ...]

    def entries_for(self, group_id: str) -> tuple[LexiconEntry, ...]:
        if not any(group.id == group_id for group in self.groups):
            raise KeyError(group_id)
        return tuple(entry for entry in self.entries if entry.group_id == group_id)

    def entry(self, group_id: str, ordinal: int) -> LexiconEntry:
        for item in self.entries:
            if item.group_id == group_id and item.ordinal == ordinal:
                return item
        raise KeyError((group_id, ordinal))


def _required_text(value: Any, field: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise LexiconValidationError(f"{field} must be a non-empty string")
    return value


def load_lexicon(path: str | Path | None = None) -> CreativeIdentityLexicon:
    """Load and validate the local lexicon; no network or write access is used."""
    source = Path(path) if path is not None else LEXICON_PATH
    try:
        document = json.loads(source.read_text(encoding="utf-8"))
    except OSError as error:
        raise LexiconValidationError(f"cannot read lexicon: {source}") from error
    except json.JSONDecodeError as error:
        raise LexiconValidationError(f"invalid JSON in lexicon: {source}") from error

    if not isinstance(document, dict) or document.get("schema") != LEXICON_SCHEMA:
        raise LexiconValidationError("unsupported lexicon schema")
    if document.get("version") != "1.0.0":
        raise LexiconValidationError("unsupported lexicon version")

    raw_groups = document.get("groups")
    raw_entries = document.get("entries")
    if not isinstance(raw_groups, list) or len(raw_groups) != 5:
        raise LexiconValidationError("the lexicon must define exactly five groups")
    if not isinstance(raw_entries, list) or len(raw_entries) != 100:
        raise LexiconValidationError("the lexicon must define exactly one hundred entries")

    groups: list[LexiconGroup] = []
    group_ids: set[str] = set()
    for raw in raw_groups:
        if not isinstance(raw, dict):
            raise LexiconValidationError("group records must be objects")
        group_id = _required_text(raw.get("id"), "group.id")
        if group_id in group_ids:
            raise LexiconValidationError(f"duplicate group id: {group_id}")
        group_ids.add(group_id)
        count = raw.get("entry_count")
        if type(count) is not int or count != 20:
            raise LexiconValidationError(f"{group_id} must declare twenty entries")
        groups.append(
            LexiconGroup(
                id=group_id,
                canonical_phrase=_required_text(raw.get("canonical_phrase"), "canonical_phrase"),
                domain=_required_text(raw.get("domain"), "domain"),
                relation=_required_text(raw.get("relation"), "relation"),
                entry_count=count,
            )
        )

    entries: list[LexiconEntry] = []
    seen_ids: set[str] = set()
    ordinals: dict[str, set[int]] = {group_id: set() for group_id in group_ids}
    for raw in raw_entries:
        if not isinstance(raw, dict):
            raise LexiconValidationError("entry records must be objects")
        entry_id = _required_text(raw.get("id"), "entry.id")
        group_id = _required_text(raw.get("group_id"), "entry.group_id")
        ordinal = raw.get("ordinal")
        if group_id not in group_ids:
            raise LexiconValidationError(f"unknown group id: {group_id}")
        if entry_id in seen_ids:
            raise LexiconValidationError(f"duplicate entry id: {entry_id}")
        if type(ordinal) is not int or not 1 <= ordinal <= 20:
            raise LexiconValidationError(f"invalid ordinal in {entry_id}")
        if ordinal in ordinals[group_id]:
            raise LexiconValidationError(f"duplicate ordinal {ordinal} in {group_id}")
        seen_ids.add(entry_id)
        ordinals[group_id].add(ordinal)
        entries.append(
            LexiconEntry(
                id=entry_id,
                group_id=group_id,
                ordinal=ordinal,
                label=_required_text(raw.get("label"), "entry.label"),
                relation=_required_text(raw.get("relation"), "entry.relation"),
            )
        )

    if any(values != set(range(1, 21)) for values in ordinals.values()):
        raise LexiconValidationError("each group must contain ordinals 1 through 20")

    entries.sort(key=lambda item: (item.group_id, item.ordinal))
    return CreativeIdentityLexicon(tuple(groups), tuple(entries))
