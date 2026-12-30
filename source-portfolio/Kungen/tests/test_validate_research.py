from __future__ import annotations

import json
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_ROOT))

from tools.validate_research import validate_repository  # noqa: E402


class ResearchValidationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp_dir = tempfile.TemporaryDirectory()
        self.root = Path(self.temp_dir.name)
        (self.root / "data/research").mkdir(parents=True)
        (self.root / "data/schemas").mkdir(parents=True)
        (self.root / "research/slices/proposals").mkdir(parents=True)
        (self.root / "research/slices/analysis").mkdir(parents=True)
        (self.root / "research/slices/verified").mkdir(parents=True)
        (self.root / "research/slices/archive").mkdir(parents=True)

        shutil.copy2(PROJECT_ROOT / "data/research/anchors.json", self.root / "data/research/anchors.json")
        shutil.copy2(PROJECT_ROOT / "data/schemas/research-slice.schema.json", self.root / "data/schemas/research-slice.schema.json")
        shutil.copy2(PROJECT_ROOT / "data/schemas/research-invariant.schema.json", self.root / "data/schemas/research-invariant.schema.json")
        shutil.copy2(PROJECT_ROOT / "data/schemas/research-ontology.schema.json", self.root / "data/schemas/research-ontology.schema.json")
        self.write_json("data/research/ontology.json", {
            "schema_version": 1,
            "entities": [{
                "id": "principle:balance-control",
                "title": "Тестовая сущность равновесия",
                "description": "Сущность используется только как фикстура теста.",
                "status": "candidate"
            }]
        })

    def tearDown(self) -> None:
        self.temp_dir.cleanup()

    def write_json(self, relative_path: str, value: dict) -> None:
        path = self.root / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding="utf-8")

    def write_yaml(self, relative_path: str, value: dict) -> None:
        import yaml

        path = self.root / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(yaml.safe_dump(value, allow_unicode=True, sort_keys=False), encoding="utf-8")

    def proposal(self, *, anchors: list[str] | None = None, slice_id: str = "slice-balance-control-001") -> dict:
        return {
            "id": slice_id,
            "title": "Контроль равновесия в разных условиях",
            "anchors": anchors or ["biomechanics", "distance-management"],
            "question": "Какие факторы меняют контроль равновесия при разных дистанциях и типах контакта?",
            "boundaries": {
                "participants": "Совершеннолетние практикующие с подтверждённым допуском.",
                "conditions": "Контролируемые учебные условия; без свободного травмоопасного контакта.",
                "included": "Наблюдаемые признаки устойчивости и восстановления позиции.",
                "excluded": "Медицинская диагностика и выводы о превосходстве стилей.",
            },
            "rationale": "Проверить, какие параметры можно сопоставлять без рейтинга школ.",
            "status": "proposed",
            "author": "Kungen research team",
            "date_proposed": "2026-12-13",
            "estimated_effort": "2-3 weeks",
            "required_expertise": ["biomechanics", "karate pedagogy"],
            "sources": [
                {
                    "id": "src-balance-01",
                    "type": "secondary_research",
                    "title": "Reference study",
                    "creator": "Research group",
                    "published": "2024",
                    "locator": "https://example.org/study",
                    "accessed_on": "2026-12-13",
                    "notes": "Fixture used only in tests.",
                }
            ],
            "success_criteria": "Question is answerable and all claims are traceable to evidence.",
            "risks": "Overgeneralizing from one school, rule set, or participant group.",
        }

    def analysis_document(self, slice_id: str) -> str:
        proposal = self.proposal(slice_id=slice_id)
        import yaml

        frontmatter = yaml.safe_dump(proposal, allow_unicode=True, sort_keys=False).strip()
        body = "\n\n".join(
            [
                "## Контекст",
                "Обоснование исследовательского вопроса.",
                "## Данные",
                "Описание наблюдений и источников.",
                "## Анализ",
                "Сопоставление параметров без рейтинга.",
                "## Кандидаты в инварианты",
                "Пока не подтверждены.",
                "## Ограничения",
                "Границы применимости.",
                "## Практические следствия",
                "Требуют очной проверки.",
                "## Источники",
                "Список источников.",
            ]
        )
        return f"---\n{frontmatter}\n---\n\n{body}\n"

    def test_accepts_a_well_formed_proposal_with_two_registered_anchors(self) -> None:
        proposal = self.proposal()
        self.write_yaml(f"research/slices/proposals/{proposal['id']}.yaml", proposal)

        self.assertEqual(validate_repository(self.root), [])

    def test_rejects_more_than_two_anchors(self) -> None:
        proposal = self.proposal(anchors=["biomechanics", "distance-management", "timing-rhythm"])
        self.write_yaml(f"research/slices/proposals/{proposal['id']}.yaml", proposal)

        errors = validate_repository(self.root)
        self.assertTrue(any("anchors" in error.lower() and "2" in error for error in errors), errors)

    def test_rejects_unknown_anchor(self) -> None:
        proposal = self.proposal(anchors=["biomechanics", "invented-anchor"])
        self.write_yaml(f"research/slices/proposals/{proposal['id']}.yaml", proposal)

        errors = validate_repository(self.root)
        self.assertTrue(any("invented-anchor" in error for error in errors), errors)

    def test_rejects_duplicate_research_questions_for_the_same_anchors(self) -> None:
        first = self.proposal(slice_id="slice-balance-control-001", anchors=["biomechanics"])
        second = self.proposal(slice_id="slice-balance-control-002", anchors=["biomechanics"])
        second["title"] = "Повторное исследование того же вопроса"
        self.write_yaml(f"research/slices/proposals/{first['id']}.yaml", first)
        self.write_yaml(f"research/slices/proposals/{second['id']}.yaml", second)

        errors = validate_repository(self.root)
        self.assertTrue(any("duplicate" in error.lower() and "question" in error.lower() for error in errors), errors)

    def test_rejects_an_invariant_with_an_unknown_ontology_entity(self) -> None:
        slice_id = "slice-balance-control-001"
        proposal = self.proposal(slice_id=slice_id)
        self.write_yaml(f"research/slices/proposals/{slice_id}.yaml", proposal)
        (self.root / f"research/slices/analysis/{slice_id}.md").write_text(
            self.analysis_document(slice_id), encoding="utf-8"
        )
        invariant = {
            "id": "invariant-balance-control",
            "title": "Контроль равновесия",
            "statement": "Кандидат в принцип с ограниченной областью применимости.",
            "evidence": [{"slice_id": slice_id, "source_ids": ["src-balance-01"]}],
            "limitations": ["Проверено только в условиях учебного наблюдения."],
            "practical_application": "Использовать только как предмет дальнейшего анализа.",
            "ontology_reference": "principle:not-registered",
            "verification_status": "partially_verified",
            "independence_rationale": "Пока доступен один срез; независимость дополнительных оснований не установлена.",
            "reviewers": [
                {"reviewer_id": "reviewer-a", "expertise": "biomechanics", "decision": "accepted", "reviewed_on": "2026-12-13"},
                {"reviewer_id": "reviewer-b", "expertise": "karate pedagogy", "decision": "accepted", "reviewed_on": "2026-12-13"},
            ],
        }
        self.write_yaml(f"research/slices/verified/{invariant['id']}.yaml", invariant)

        errors = validate_repository(self.root)
        self.assertTrue(any("principle:not-registered" in error for error in errors), errors)

    def test_analysis_must_have_a_matching_proposal(self) -> None:
        slice_id = "slice-orphan-analysis-001"
        path = self.root / f"research/slices/analysis/{slice_id}.md"
        path.write_text(self.analysis_document(slice_id), encoding="utf-8")

        errors = validate_repository(self.root)
        self.assertTrue(any("proposal" in error.lower() and slice_id in error for error in errors), errors)

    def test_rejects_an_invariant_with_an_unregistered_source(self) -> None:
        slice_id = "slice-balance-control-001"
        proposal = self.proposal(slice_id=slice_id)
        self.write_yaml(f"research/slices/proposals/{slice_id}.yaml", proposal)
        (self.root / f"research/slices/analysis/{slice_id}.md").write_text(
            self.analysis_document(slice_id), encoding="utf-8"
        )
        invariant = {
            "id": "invariant-balance-control",
            "title": "Контроль равновесия",
            "statement": "Кандидат в принцип с ограниченной областью применимости.",
            "evidence": [{"slice_id": slice_id, "source_ids": ["src-not-registered"]}],
            "limitations": ["Проверено только в условиях учебного наблюдения."],
            "practical_application": "Использовать только как предмет дальнейшего анализа.",
            "ontology_reference": "principle:balance-control",
            "verification_status": "partially_verified",
            "independence_rationale": "Пока доступен один срез; независимость дополнительных оснований не установлена.",
            "reviewers": [
                {"reviewer_id": "reviewer-a", "expertise": "biomechanics", "decision": "accepted", "reviewed_on": "2026-12-13"},
                {"reviewer_id": "reviewer-b", "expertise": "karate pedagogy", "decision": "accepted", "reviewed_on": "2026-12-13"},
            ],
        }
        self.write_yaml(f"research/slices/verified/{invariant['id']}.yaml", invariant)

        errors = validate_repository(self.root)
        self.assertTrue(any("src-not-registered" in error for error in errors), errors)

    def test_fully_verified_invariant_requires_two_reviewers_two_slices_and_two_sources(self) -> None:
        invariant = {
            "id": "invariant-balance-control",
            "title": "Контроль равновесия",
            "statement": "Формулировка принципа, подтверждённого независимыми срезами.",
            "evidence": [
                {"slice_id": "slice-balance-control-001", "source_ids": ["src-balance-01"]}
            ],
            "limitations": ["Действует только в рамках исследованных условий."],
            "practical_application": "Учитывать устойчивость и возможность безопасного восстановления позиции.",
            "ontology_reference": "principle:balance-control",
            "verification_status": "fully_verified",
            "independence_rationale": "Два среза основаны на различных условиях наблюдения и независимых наборах данных.",
            "reviewers": [
                {"reviewer_id": "reviewer-a", "expertise": "biomechanics", "decision": "accepted", "reviewed_on": "2026-12-13"},
                {"reviewer_id": "reviewer-b", "expertise": "karate pedagogy", "decision": "accepted", "reviewed_on": "2026-12-13"},
            ],
        }
        self.write_yaml(f"research/slices/verified/{invariant['id']}.yaml", invariant)

        errors = validate_repository(self.root)
        self.assertTrue(any("fully_verified" in error for error in errors), errors)

    def test_fully_verified_invariant_accepts_two_reviewers_two_slices_and_two_sources(self) -> None:
        for slice_id in ("slice-balance-control-001", "slice-balance-control-002"):
            proposal = self.proposal(slice_id=slice_id)
            proposal["question"] = f"Какие наблюдаемые факторы меняют контроль равновесия в условиях среза {slice_id[-3:]}?"
            proposal["sources"] = [
                {
                    "id": f"src-{slice_id[-3:]}-a",
                    "type": "secondary_research",
                    "title": "Reference study A",
                    "creator": "Research group A",
                    "published": "2024",
                    "locator": "https://example.org/a",
                    "accessed_on": "2026-12-13",
                    "notes": "Fixture used only in tests.",
                },
                {
                    "id": f"src-{slice_id[-3:]}-b",
                    "type": "primary_observation",
                    "title": "Controlled observation B",
                    "creator": "Research team B",
                    "published": "2026",
                    "locator": "internal:observation-log-b",
                    "accessed_on": "2026-12-13",
                    "notes": "Fixture used only in tests.",
                },
            ]
            self.write_yaml(f"research/slices/proposals/{slice_id}.yaml", proposal)
            analysis = self.analysis_document(slice_id)
            import yaml
            metadata, body = analysis.split("---", 2)[1:]
            parsed_metadata = yaml.safe_load(metadata)
            parsed_metadata["sources"] = proposal["sources"]
            parsed_metadata["question"] = proposal["question"]
            analysis = f"---\n{yaml.safe_dump(parsed_metadata, allow_unicode=True, sort_keys=False)}---{body}"
            (self.root / f"research/slices/analysis/{slice_id}.md").write_text(analysis, encoding="utf-8")

        invariant = {
            "id": "invariant-balance-control",
            "title": "Контроль равновесия",
            "statement": "Формулировка принципа, поддержанная несколькими независимыми срезами.",
            "evidence": [
                {"slice_id": "slice-balance-control-001", "source_ids": ["src-001-a", "src-001-b"]},
                {"slice_id": "slice-balance-control-002", "source_ids": ["src-002-a", "src-002-b"]},
            ],
            "limitations": ["Не распространять вывод за пределы исследованных условий."],
            "practical_application": "Использовать как наблюдаемый критерий при очной проверке.",
            "ontology_reference": "principle:balance-control",
            "verification_status": "fully_verified",
            "independence_rationale": "Два среза основаны на различных условиях наблюдения и независимых наборах данных.",
            "reviewers": [
                {"reviewer_id": "reviewer-a", "expertise": "biomechanics", "decision": "accepted", "reviewed_on": "2026-12-13"},
                {"reviewer_id": "reviewer-b", "expertise": "karate pedagogy", "decision": "accepted", "reviewed_on": "2026-12-13"},
            ],
        }
        self.write_yaml(f"research/slices/verified/{invariant['id']}.yaml", invariant)

        self.assertEqual(validate_repository(self.root), [])


if __name__ == "__main__":
    unittest.main()
