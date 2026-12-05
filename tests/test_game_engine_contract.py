from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "dak.game-engine-command.v1.schema.json"
SAMPLE_PATH = ROOT / "contracts" / "game-engine" / "dak.game-engine-command.v1.json"


class DakGameEngineCommandContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        cls.sample = json.loads(SAMPLE_PATH.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_sample_command_is_valid(self) -> None:
        self.validator.validate(self.sample)

    def test_each_command_operation_has_a_valid_payload(self) -> None:
        commands = [
            {
                "operation": "entity.create",
                "entity": None,
                "payload": {},
            },
            {
                "operation": "entity.destroy",
                "entity": {"index": 0, "generation": 1},
                "payload": {},
            },
            {
                "operation": "transform.set",
                "entity": {"index": 0, "generation": 1},
                "payload": {
                    "x_q16": 0, "y_q16": 0, "rotation_turns_q16": 0,
                    "scale_x_q16": 65536, "scale_y_q16": 65536,
                },
            },
            {
                "operation": "velocity.set",
                "entity": {"index": 0, "generation": 1},
                "payload": {"x_units_per_second_q16": 0, "y_units_per_second_q16": 0},
            },
            {
                "operation": "sprite.set",
                "entity": {"index": 0, "generation": 1},
                "payload": {"asset_id": 1, "tint_argb": 4294967295, "layer": 0},
            },
            {
                "operation": "audio.emit",
                "entity": {"index": 0, "generation": 1},
                "payload": {"asset_id": 1, "volume_permille": 1000, "pan_permille": -1000, "loop": False},
            },
        ]
        for index, item in enumerate(commands, start=1):
            with self.subTest(operation=item["operation"]):
                candidate = {
                    "schema": "dak.game-engine-command.v1",
                    "version": 1,
                    "world_generation": 1,
                    "sequence": index,
                    "tick_index": 0,
                    **item,
                }
                self.validator.validate(candidate)

    def test_rejects_stale_or_invalid_identity_fields(self) -> None:
        for field, value in [
            ("world_generation", 0),
            ("sequence", 0),
            ("tick_index", -1),
            ("version", 2),
        ]:
            with self.subTest(field=field):
                candidate = copy.deepcopy(self.sample)
                candidate[field] = value
                self.assertTrue(list(self.validator.iter_errors(candidate)))

    def test_rejects_overflow_and_malformed_operation_payloads(self) -> None:
        invalid_payloads = [
            ("transform.set", {"x_q16": 2147483648, "y_q16": 0, "rotation_turns_q16": 0, "scale_x_q16": 1, "scale_y_q16": 1}),
            ("velocity.set", {"x_units_per_second_q16": 0.5, "y_units_per_second_q16": 0}),
            ("sprite.set", {"asset_id": 0, "tint_argb": 0, "layer": 0}),
            ("audio.emit", {"asset_id": 1, "volume_permille": 1001, "pan_permille": 0, "loop": False}),
        ]
        for operation, payload in invalid_payloads:
            with self.subTest(operation=operation):
                candidate = copy.deepcopy(self.sample)
                candidate["operation"] = operation
                candidate["entity"] = {"index": 0, "generation": 1}
                candidate["payload"] = payload
                self.assertTrue(list(self.validator.iter_errors(candidate)))

    def test_rejects_unknown_fields_pointers_and_unbounded_payloads(self) -> None:
        candidate = copy.deepcopy(self.sample)
        candidate["kernel_pointer"] = "0xDEADBEEF"
        self.assertTrue(list(self.validator.iter_errors(candidate)))

        candidate = copy.deepcopy(self.sample)
        candidate["payload"]["host_path"] = "../../outside"
        self.assertTrue(list(self.validator.iter_errors(candidate)))

    def test_rejects_entity_handle_outside_capacity_or_without_generation(self) -> None:
        candidate = copy.deepcopy(self.sample)
        candidate["entity"]["index"] = 1048576
        self.assertTrue(list(self.validator.iter_errors(candidate)))

        candidate = copy.deepcopy(self.sample)
        del candidate["entity"]["generation"]
        self.assertTrue(list(self.validator.iter_errors(candidate)))


if __name__ == "__main__":
    unittest.main()
