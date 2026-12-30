from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAP_PATH = ROOT / '.vhs' / 'workstream-map.v1.json'
SCHEMA_PATH = ROOT / '.vhs' / 'workstream-map.v1.schema.json'


class WorkstreamMapContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.work_map = json.loads(MAP_PATH.read_text(encoding='utf-8'))
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding='utf-8'))

    def test_schema_and_local_map_validate(self) -> None:
        self.assertEqual(self.schema['$schema'], 'https://json-schema.org/draft/2020-12/schema')
        self.assertEqual(self.schema['properties']['version']['const'], '1.1.0')
        self.assertIn('language_track', self.schema['required'])
        self.assertEqual(self.work_map['version'], '1.1.0')

    def test_repository_and_canonical_language_identity(self) -> None:
        self.assertEqual(self.work_map['repository'], 'Ivan-VHS/Pytyliki')
        self.assertEqual(self.work_map['primary_language_track'], 'pytyliki')
        self.assertEqual(self.work_map['language_track']['id'], 'pytyliki')
        self.assertEqual(self.work_map['language_track']['intended_identity'], 'low_level_systems_language')

    def test_all_three_workstreams_are_present(self) -> None:
        self.assertEqual(
            set(self.work_map['workstreams']),
            {'language-engineering', 'hardware-native-engineering', 'domain-integration-engineering'},
        )
        self.assertIn(self.work_map['primary_workstream'], self.work_map['workstreams'])

    def test_hardware_default_is_ecosystem_consistent(self) -> None:
        route = self.work_map['hardware_intent_route']
        self.assertEqual(route['default_primary_repository'], 'Ivan-VHS/Pytyliki')
        self.assertEqual(route['default_primary_language'], 'pytyliki')
        self.assertTrue(route['local_role'])

    def test_language_gap_and_non_claims_are_explicit(self) -> None:
        track = self.work_map['language_track']
        self.assertGreaterEqual(len(track['source_surfaces']), 1)
        self.assertGreaterEqual(len(track['next_gap']), 10)
        self.assertGreaterEqual(len(track['not_claimed']), 1)
        self.assertGreaterEqual(len(self.work_map['language_task_policy']), 20)


if __name__ == '__main__':
    unittest.main()
