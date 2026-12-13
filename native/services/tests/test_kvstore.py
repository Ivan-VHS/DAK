from __future__ import annotations

import io
import tempfile
import time
import unittest
from pathlib import Path

from duckos_services.common import ServiceError
from duckos_services.kvstore import (
    KeyValueStore,
    encode_resp,
    parse_size,
    read_resp_command,
)


class KeyValueStoreTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.directory = Path(self.temporary.name)
        self.store = KeyValueStore(self.directory)

    def tearDown(self) -> None:
        self.store.close()
        self.temporary.cleanup()

    def command(self, *parts: bytes):
        return self.store.execute(list(parts))

    def test_string_ttl_and_integer_commands(self) -> None:
        self.assertEqual(self.command(b"SET", b"session", b"abc", b"PX", b"5000"), b"OK")
        self.assertEqual(self.command(b"GET", b"session"), b"abc")
        self.assertGreater(self.command(b"PTTL", b"session"), 0)
        self.assertEqual(self.command(b"INCRBY", b"counter", b"4"), 4)
        self.assertEqual(self.command(b"DECR", b"counter"), 3)
        self.assertEqual(self.command(b"PERSIST", b"session"), 1)
        self.assertEqual(self.command(b"TTL", b"session"), -1)

    def test_expired_values_are_removed_on_read(self) -> None:
        self.command(b"SET", b"short", b"lived", b"PX", b"15")
        time.sleep(0.03)
        self.assertIsNone(self.command(b"GET", b"short"))
        self.assertEqual(self.command(b"EXISTS", b"short"), 0)

    def test_hash_list_set_and_sorted_set(self) -> None:
        self.assertEqual(self.command(b"HSET", b"user", b"name", b"ada", b"role", b"admin"), 2)
        self.assertEqual(self.command(b"HGET", b"user", b"name"), b"ada")
        self.assertEqual(self.command(b"HLEN", b"user"), 2)

        self.assertEqual(self.command(b"RPUSH", b"queue", b"one", b"two"), 2)
        self.assertEqual(self.command(b"LRANGE", b"queue", b"0", b"-1"), [b"one", b"two"])
        self.assertEqual(self.command(b"LPOP", b"queue"), b"one")

        self.assertEqual(self.command(b"SADD", b"tags", b"a", b"b", b"a"), 2)
        self.assertEqual(self.command(b"SISMEMBER", b"tags", b"b"), 1)
        self.assertEqual(self.command(b"SCARD", b"tags"), 2)

        self.assertEqual(self.command(b"ZADD", b"ranking", b"2.5", b"bob", b"1", b"ada"), 2)
        self.assertEqual(
            self.command(b"ZRANGE", b"ranking", b"0", b"-1", b"WITHSCORES"),
            [b"ada", b"1", b"bob", b"2.5"],
        )

    def test_wrong_type_is_rejected(self) -> None:
        self.command(b"SET", b"item", b"value")
        with self.assertRaises(ServiceError):
            self.command(b"HGET", b"item", b"field")

    def test_wal_recovers_committed_mutations(self) -> None:
        self.command(b"SET", b"persisted", b"value")
        self.command(b"HSET", b"record", b"field", b"data")
        self.store.close()

        recovered = KeyValueStore(self.directory)
        try:
            self.assertEqual(recovered.execute([b"GET", b"persisted"]), b"value")
            self.assertEqual(recovered.execute([b"HGET", b"record", b"field"]), b"data")
        finally:
            recovered.close()

    def test_snapshot_then_wal_tail_recovers(self) -> None:
        self.command(b"SET", b"before", b"snapshot")
        wal_path = self.directory / "dak-kv.wal"
        self.assertGreater(wal_path.stat().st_size, 0)
        self.store.save_snapshot()
        self.assertEqual(wal_path.stat().st_size, 0)
        self.command(b"SET", b"after", b"snapshot")
        self.store.close()

        recovered = KeyValueStore(self.directory)
        try:
            self.assertEqual(recovered.execute([b"GET", b"before"]), b"snapshot")
            self.assertEqual(recovered.execute([b"GET", b"after"]), b"snapshot")
        finally:
            recovered.close()

    def test_incomplete_wal_tail_is_truncated(self) -> None:
        self.command(b"SET", b"safe", b"entry")
        self.store.close()
        with (self.directory / "dak-kv.wal").open("ab") as stream:
            stream.write(b"\x00\x00")

        recovered = KeyValueStore(self.directory)
        try:
            self.assertTrue(recovered.status()["recovery_truncated_wal_tail"])
            self.assertEqual(recovered.execute([b"GET", b"safe"]), b"entry")
        finally:
            recovered.close()

    def test_noeviction_rejects_growth_past_memory_budget(self) -> None:
        limited = KeyValueStore(
            self.directory / "limited", maxmemory=250, eviction_policy="noeviction"
        )
        try:
            limited.execute([b"SET", b"one", b"x" * 120])
            with self.assertRaises(ServiceError):
                limited.execute([b"SET", b"two", b"y" * 120])
        finally:
            limited.close()

    def test_lru_policy_evicts_a_key_to_respect_budget(self) -> None:
        limited = KeyValueStore(
            self.directory / "evict", maxmemory=250, eviction_policy="allkeys-lru"
        )
        try:
            limited.execute([b"SET", b"one", b"x" * 120])
            limited.execute([b"SET", b"two", b"y" * 120])
            self.assertEqual(limited.status()["keys"], 1)
            self.assertEqual(limited.status()["evicted_keys"], 1)
        finally:
            limited.close()

    def test_resp2_parser_and_encoder(self) -> None:
        wire = b"*2\r\n$4\r\nPING\r\n$4\r\ntest\r\n"
        self.assertEqual(read_resp_command(io.BytesIO(wire)), [b"PING", b"test"])
        self.assertEqual(encode_resp([b"PONG", 7, None]), b"*3\r\n$4\r\nPONG\r\n:7\r\n$-1\r\n")

    def test_size_parser(self) -> None:
        self.assertEqual(parse_size("256MiB"), 256 * 1024 * 1024)
        self.assertEqual(parse_size("2G"), 2 * 1024 * 1024 * 1024)
        with self.assertRaises(ServiceError):
            parse_size("many")

    def test_status_exposes_explicit_maturity_boundary(self) -> None:
        status = self.store.status()
        self.assertEqual(status["service"], "DAK-KV")
        self.assertEqual(status["protocol"], "RESP2")
        self.assertEqual(status["replication"], "not-implemented")


if __name__ == "__main__":
    unittest.main()
