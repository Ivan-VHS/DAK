"""Typed project-quality contracts for OPlague.

The module keeps six quality dimensions independent and refuses unsupported
marketing or recognition claims. It performs no network access or telemetry.
"""
from __future__ import annotations

from dataclasses import asdict, dataclass
from enum import Enum
import math
import re
import struct
from typing import Any


AXIS_ALIASES: dict[str, tuple[str, ...]] = {
    "specialization": (
        "Профилизация", "Профильная направленность", "Профессиональная специализация",
        "Предметная специализация", "Отраслевая специализация", "Профессиональное профилирование",
        "Узкопрофильная ориентация", "Экспертная направленность", "Функциональная специализация",
        "Тематическая специализация", "Профильная дифференциация", "Предметная концентрация",
        "Профессиональная профилизация", "Специализированная направленность",
        "Компетентностная специализация", "Отраслевое профилирование", "Целевая специализация",
        "Углублённая профильная подготовка", "Экспертная специализация", "Системная профилизация",
    ),
    "tactfulness": (
        "Деликатность", "Дипломатичность", "Корректность", "Учтивость", "Вежливость",
        "Обходительность", "Предупредительность", "Сдержанность", "Чуткость", "Уважительность",
        "Этичность", "Тактичное поведение", "Корректность взаимодействия", "Деликатность общения",
        "Чувство меры", "Коммуникативная гибкость", "Доброжелательность", "Ненавязчивость",
        "Внимательность к собеседнику", "Культура взаимодействия",
    ),
    "formula_technicality": (
        "Математическая строгость формул и расчётов", "Вычислительная точность",
        "Формальная корректность математических выражений", "Расчётная обоснованность",
        "Алгоритмическая определённость", "Математическая выверенность",
        "Точность вычислительных операций", "Строгость математического аппарата",
        "Корректность расчётных зависимостей", "Формальная непротиворечивость",
        "Вычислительная надёжность", "Однозначность математической формализации",
        "Аналитическая точность", "Размерная согласованность формул", "Воспроизводимость расчётов",
        "Корректность вычислительных процедур", "Точность математического моделирования",
        "Методологическая строгость вычислений", "Проверяемость математических выражений",
        "Согласованность формул и расчётных моделей",
    ),
    "naming": (
        "Разработка названий", "Создание названий", "Формирование брендов", "Бренд-нейминг",
        "Создание брендовых имён", "Разработка фирменных наименований", "Проектирование названий",
        "Генерация названий", "Брендовая номинация", "Коммерческая номинация",
        "Разработка товарных знаков", "Формирование бренд-идентичности",
        "Создание вербальной идентичности", "Лингвистическое проектирование бренда",
        "Марочная номинация", "Разработка корпоративных имён", "Концептуализация названия",
        "Формирование имиджевого имени", "Создание рыночного наименования", "Стратегический нейминг",
    ),
    "marketing": (
        "Продвижение", "Рыночное позиционирование", "Коммерческое продвижение", "Бренд-менеджмент",
        "Рыночная коммуникация", "Рекламная деятельность", "Марочная стратегия",
        "Коммерческая стратегия", "Рыночное развитие", "Продвижение продукции", "Управление спросом",
        "Продвижение бренда", "Маркетинговое управление", "Рыночная аналитика",
        "Стратегическое продвижение", "Коммуникационный менеджмент", "Клиентское взаимодействие",
        "Формирование спроса", "Рыночная дифференциация", "Комплекс маркетинговых мероприятий",
    ),
    "recognition": (
        "Известность", "Распознаваемость", "Идентифицируемость", "Узнаваемость бренда",
        "Брендовая заметность", "Рыночная известность", "Потребительская узнаваемость",
        "Визуальная идентифицируемость", "Марочная узнаваемость", "Информационная заметность",
        "Репутационная известность", "Устойчивое распознавание", "Брендовая идентификация",
        "Потребительское распознавание", "Медийная заметность", "Общественная известность",
        "Ассоциативная узнаваемость", "Визуальная запоминаемость", "Сила брендового присутствия",
        "Уровень распознавания бренда",
    ),
}


class RoundingMode(str, Enum):
    NEAREST_EVEN = "nearest_even"
    TOWARD_ZERO = "toward_zero"
    DOWN = "down"
    UP = "up"


@dataclass(frozen=True)
class MarketingClaim:
    claim_id: str
    statement: str
    evidence_refs: tuple[str, ...]


@dataclass(frozen=True)
class RecognitionEvidence:
    source_id: str
    sample_count: int
    window_days: int
    recognition_rate: float


@dataclass(frozen=True)
class FormulaContract:
    formula_id: str
    unit: str
    precision: str
    rounding: RoundingMode
    absolute_tolerance: float
    relative_tolerance: float
    deterministic: bool = True

    def validate(self) -> None:
        _require_text(self.formula_id, "formula id", 96)
        _require_text(self.unit, "formula unit", 64)
        if self.precision not in {"binary32", "binary64", "decimal128", "exact_integer"}:
            raise ValueError("formula precision is unsupported")
        if not isinstance(self.rounding, RoundingMode):
            raise ValueError("formula rounding mode is unsupported")
        for label, value in (
            ("absolute tolerance", self.absolute_tolerance),
            ("relative tolerance", self.relative_tolerance),
        ):
            if isinstance(value, bool) or not isinstance(value, (int, float)):
                raise ValueError(f"{label} must be a finite non-negative number")
            if not math.isfinite(float(value)) or value < 0:
                raise ValueError(f"{label} must be a finite non-negative number")
        if self.precision == "exact_integer" and (
            self.absolute_tolerance != 0.0 or self.relative_tolerance != 0.0
        ):
            raise ValueError("exact_integer precision requires zero tolerances")
        if self.deterministic is not True:
            raise ValueError("formula contract must explicitly be deterministic")

    def matches(self, actual: float, expected: float) -> bool:
        self.validate()
        if any(isinstance(v, bool) or not isinstance(v, (int, float)) or not math.isfinite(float(v))
               for v in (actual, expected)):
            return False
        if self.precision == "decimal128":
            return False  # A float-backed comparator cannot claim decimal128 semantics.
        if self.precision == "binary32":
            try:
                for value in (actual, expected):
                    rounded = struct.unpack("!f", struct.pack("!f", float(value)))[0]
                    if not math.isfinite(rounded) or rounded != value:
                        return False
            except (OverflowError, struct.error):
                return False
        if self.precision == "exact_integer":
            exact_limit = (1 << 53) - 1
            for value in (actual, expected):
                if int(value) != value or abs(int(value)) > exact_limit:
                    return False
        error = abs(float(actual) - float(expected))
        tolerance = self.absolute_tolerance + self.relative_tolerance * max(
            abs(float(actual)), abs(float(expected))
        )
        return math.isfinite(error) and math.isfinite(tolerance) and error <= tolerance


@dataclass(frozen=True)
class ProjectQualityProfile:
    specialization_id: str
    scope: tuple[str, ...]
    exclusions: tuple[str, ...]
    audience: str
    tone: str
    urgency: str
    consent_required: bool
    uncertainty_explicit: bool
    canonical_name: str
    slug: str
    value_proposition: str
    claims: tuple[MarketingClaim, ...]
    formulas: tuple[FormulaContract, ...]
    recognition: RecognitionEvidence | None = None


def _require_text(value: Any, label: str, limit: int = 512) -> None:
    if not isinstance(value, str) or not value.strip() or len(value) > limit:
        raise ValueError(f"{label} must be non-empty text of at most {limit} characters")


def validate_slug(value: str) -> bool:
    return isinstance(value, str) and len(value) <= 63 and re.fullmatch(
        r"[a-z0-9]+(?:-[a-z0-9]+)*", value
    ) is not None


def validate_project_profile(profile: ProjectQualityProfile) -> None:
    if not isinstance(profile, ProjectQualityProfile):
        raise TypeError("profile must be a ProjectQualityProfile")
    _require_text(profile.specialization_id, "specialization id", 96)
    if not profile.scope or not profile.exclusions:
        raise ValueError("specialization scope and exclusions must both be explicit")
    for item in (*profile.scope, *profile.exclusions):
        _require_text(item, "specialization entry", 128)
    if profile.audience not in {"end_user", "operator", "developer"}:
        raise ValueError("audience is unsupported")
    if profile.tone not in {"respectful", "neutral"}:
        raise ValueError("tone is unsupported")
    if profile.urgency not in {"informational", "notice", "warning", "critical"}:
        raise ValueError("urgency is unsupported")
    if profile.consent_required is not True:
        raise ValueError("consent must be explicitly required for consequential actions")
    if profile.uncertainty_explicit is not True:
        raise ValueError("uncertainty must be explicit")
    _require_text(profile.canonical_name, "canonical name", 128)
    if not validate_slug(profile.slug):
        raise ValueError("slug must be lowercase ASCII kebab-case")
    if profile.claims:
        _require_text(profile.value_proposition, "marketing value proposition", 512)
    if not isinstance(profile.claims, tuple) or not isinstance(profile.formulas, tuple):
        raise ValueError("claims and formulas must be immutable tuples")
    claim_ids: set[str] = set()
    for claim in profile.claims:
        _require_text(claim.claim_id, "marketing claim id", 96)
        _require_text(claim.statement, "marketing claim statement", 512)
        if claim.claim_id in claim_ids:
            raise ValueError("marketing claim ids must be unique")
        claim_ids.add(claim.claim_id)
        if not claim.evidence_refs:
            raise ValueError("each marketing claim needs evidence references")
        for reference in claim.evidence_refs:
            _require_text(reference, "marketing evidence reference", 256)
    if not 1 <= len(profile.formulas) <= 32:
        raise ValueError("one to 32 formula contracts are required")
    formula_ids: set[str] = set()
    for formula in profile.formulas:
        formula.validate()
        if formula.formula_id in formula_ids:
            raise ValueError("formula ids must be unique")
        formula_ids.add(formula.formula_id)
    evidence = profile.recognition
    if evidence is not None:
        _require_text(evidence.source_id, "recognition source id", 128)
        if (isinstance(evidence.sample_count, bool) or not isinstance(evidence.sample_count, int)
                or evidence.sample_count <= 0):
            raise ValueError("recognition sample count must be positive")
        if (isinstance(evidence.window_days, bool) or not isinstance(evidence.window_days, int)
                or evidence.window_days <= 0):
            raise ValueError("recognition window must be positive")
        if (isinstance(evidence.recognition_rate, bool) or
                not isinstance(evidence.recognition_rate, (int, float)) or
                not math.isfinite(float(evidence.recognition_rate)) or
                not 0.0 <= evidence.recognition_rate <= 1.0):
            raise ValueError("recognition rate must be finite and between zero and one")


def profile_as_dict(profile: ProjectQualityProfile) -> dict[str, Any]:
    """Return a JSON-compatible snapshot without inventing measured values."""
    validate_project_profile(profile)
    return asdict(profile)


DEFAULT_PROFILE = ProjectQualityProfile(
    specialization_id="read-only-device-and-package-inspection",
    scope=("read-only Windows device inventory", "bounded offline INF/ZIP/UDRV inspection",
           "source-attributed deterministic reports", "normalized metric comparison"),
    exclusions=("driver installation or removal", "device modification", "package payload execution",
                "compatibility certification", "unmeasured brand-recognition claims"),
    audience="operator",
    tone="respectful",
    urgency="informational",
    consent_required=True,
    uncertainty_explicit=True,
    canonical_name="OPlague",
    slug="oplague",
    value_proposition="Inspect device and package evidence before a separate maintenance decision.",
    claims=(
        MarketingClaim(
            claim_id="package-payload-not-executed",
            statement="Imported package payloads are inspected as bounded metadata and are not executed.",
            evidence_refs=("tools/udrv_inspector.py", "tests/test_udrv_inspector.py",
                           "docs/DEVICE_COMPATIBILITY_GRAPH.md"),
        ),
        MarketingClaim(
            claim_id="hardware-match-is-candidate",
            statement="An exact hardware-ID match is a candidate and does not certify compatibility.",
            evidence_refs=("tools/device_graph.py", "tests/test_device_graph.py",
                           "docs/DEVICE_COMPATIBILITY_GRAPH.md"),
        ),
    ),
    formulas=(
        FormulaContract(
            formula_id="oplage.normalized-device-profile.v1",
            unit="normalized_ratio",
            precision="binary64",
            rounding=RoundingMode.NEAREST_EVEN,
            absolute_tolerance=1e-12,
            relative_tolerance=1e-10,
        ),
    ),
)
validate_project_profile(DEFAULT_PROFILE)
