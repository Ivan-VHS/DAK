from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator


ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "rmsp.sync.v1.schema.json"


def valid_delta_envelope() -> dict[str, object]:
    digest = "a" * 64
    return {
        "schema": "dak.rmsp.sync.v1",
        "protocol": "rmsp/1",
        "header": {
            "protocolVersion": 1,
            "messageType": "DELTA_PUSH",
            "sessionId": "session-a",
            "sessionEpoch": 1,
            "senderId": "mobile-01",
            "senderGeneration": 1,
            "senderReplicaId": "mobile-01.g1",
            "senderRole": "Mobile",
            "lamportTs": 12,
            "vectorClock": {"desktop-01.g1": 14, "mobile-01.g1": 9},
            "firstSeq": 9,
            "lastSeq": 9,
            "baseRev": 4,
            "headRev": 5,
            "payloadBytes": 64,
            "operationCount": 1,
            "payloadDigest": digest,
        },
        "operations": [
            {
                "opId": "mobile-01:1:9",
                "originSeq": 9,
                "lamportTs": 12,
                "observedClock": {"desktop-01.g1": 14, "mobile-01.g1": 8},
                "kind": "SET",
                "key": "ui.theme",
                "payloadBytes": 32,
                "payloadDigest": digest,
                "payload": {"value": "dark"},
            }
        ],
        "controlPayload": {},
    }


def sequence_semantics_valid(envelope: dict[str, object]) -> bool:
    header = envelope["header"]
    operations = envelope["operations"]
    if header["operationCount"] != len(operations) or not operations:
        return False
    if header["lastSeq"] - header["firstSeq"] + 1 != len(operations):
        return False
    replica_id = header["senderReplicaId"]
    expected_replica_id = f'{header["senderId"]}.g{header["senderGeneration"]}'
    if replica_id != expected_replica_id:
        return False
    if header["vectorClock"].get(replica_id, 0) < header["lastSeq"]:
        return False
    expected_sequence = header["firstSeq"]
    for operation in operations:
        if operation["originSeq"] != expected_sequence:
            return False
        if operation["observedClock"].get(replica_id, 0) != operation["originSeq"] - 1:
            return False
        expected_sequence += 1
    return True


class RmspSchemaTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_valid_delta_envelope(self) -> None:
        envelope = valid_delta_envelope()
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])
        self.assertTrue(sequence_semantics_valid(envelope))

    def test_control_frame_has_no_operations(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"].update(
            messageType="ACK",
            firstSeq=0,
            lastSeq=0,
            operationCount=0,
        )
        envelope["operations"] = []
        envelope["controlPayload"] = {
            "committedVectorClock": {"desktop-01.g1": 14, "mobile-01.g1": 9},
            "watermarks": [
                {"replicaId": "desktop-01.g1", "contiguousSeq": 14},
                {"replicaId": "mobile-01.g1", "contiguousSeq": 9},
            ],
            "journalDigest": "b" * 64,
        }
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])

    def test_unsupported_version_and_unknown_fields_are_rejected(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"]["protocolVersion"] = 2
        envelope["unexpected"] = True
        self.assertTrue(list(self.validator.iter_errors(envelope)))

    def test_unbounded_vector_clock_is_rejected(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"]["vectorClock"] = {
            f"device-{index:02d}": index for index in range(65)
        }
        self.assertTrue(list(self.validator.iter_errors(envelope)))

    def test_delta_requires_at_least_one_operation(self) -> None:
        envelope = valid_delta_envelope()
        envelope["operations"] = []
        envelope["header"]["operationCount"] = 0
        self.assertTrue(list(self.validator.iter_errors(envelope)))

    def test_declared_operation_count_and_sequence_range_match_batch(self) -> None:
        envelope = valid_delta_envelope()
        header = envelope["header"]
        operations = envelope["operations"]
        self.assertEqual(header["operationCount"], len(operations))
        self.assertEqual(
            header["lastSeq"] - header["firstSeq"] + 1,
            len(operations),
        )
        self.assertEqual(
            [operation["originSeq"] for operation in operations],
            list(range(header["firstSeq"], header["lastSeq"] + 1)),
        )

    def test_noncontiguous_batch_is_detected_by_semantic_gate(self) -> None:
        envelope = valid_delta_envelope()
        envelope["operations"].append(
            {
                "opId": "mobile-01:1:11",
                "originSeq": 11,
                "lamportTs": 13,
                "observedClock": {"desktop-01.g1": 14, "mobile-01.g1": 9},
                "kind": "DELETE",
                "key": "ui.old",
                "payloadBytes": 0,
                "payloadDigest": "b" * 64,
            }
        )
        envelope["header"]["operationCount"] = 2
        envelope["header"]["lastSeq"] = 10
        # Shape validation is not a substitute for cross-field causal semantics.
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])
        self.assertFalse(sequence_semantics_valid(envelope))

    def test_hello_requires_typed_limits_and_state_digest(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"].update(messageType="HELLO", firstSeq=0, lastSeq=0, operationCount=0)
        envelope["operations"] = []
        envelope["controlPayload"] = {
            "features": ["delta-v1", "snapshot-v1"],
            "schemaVersions": ["session-state.v1"],
            "limits": {
                "maxFrameBytes": 1048576,
                "maxOperations": 256,
                "maxVectorNodes": 64,
                "maxOperationBytes": 262144,
                "maxNackRanges": 32,
            },
            "stateDigest": "c" * 64,
        }
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])
        envelope["controlPayload"]["limits"]["maxOperations"] = 1000
        self.assertTrue(list(self.validator.iter_errors(envelope)))

    def test_nack_rejects_unknown_reason_and_unscoped_replica_id(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"].update(messageType="NACK", firstSeq=0, lastSeq=0, operationCount=0)
        envelope["operations"] = []
        envelope["controlPayload"] = {
            "reason": "retry-forever",
            "missingRanges": [
                {"replicaId": "mobile-01", "firstSeq": 4, "lastSeq": 5}
            ],
        }
        self.assertTrue(list(self.validator.iter_errors(envelope)))

    def test_snapshot_offer_requires_a_bounded_immutable_manifest(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"].update(messageType="SNAPSHOT_OFFER", firstSeq=0, lastSeq=0, operationCount=0)
        envelope["operations"] = []
        envelope["controlPayload"] = {
            "manifest": {
                "snapshotId": "snap-01",
                "sessionEpoch": 1,
                "schemaVersion": "session-state.v1",
                "parentDigest": None,
                "contentDigest": "d" * 64,
                "capturedClock": {"desktop-01.g1": 14, "mobile-01.g1": 9},
                "byteLength": 4096,
                "chunkBytes": 1024,
                "chunkCount": 4,
            }
        }
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])

    def test_sender_vector_clock_must_cover_delta_range(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"]["vectorClock"]["mobile-01.g1"] = 8
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])
        self.assertFalse(sequence_semantics_valid(envelope))

    def test_sender_replica_id_must_match_device_generation(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"]["senderReplicaId"] = "desktop-01.g1"
        # The JSON shape is valid; trusted identity binding is a semantic gate.
        self.assertEqual(list(self.validator.iter_errors(envelope)), [])
        self.assertFalse(sequence_semantics_valid(envelope))

    def test_digest_format_is_strict(self) -> None:
        envelope = valid_delta_envelope()
        envelope["header"]["payloadDigest"] = "not-a-digest"
        self.assertTrue(list(self.validator.iter_errors(envelope)))


if __name__ == "__main__":
    unittest.main()
