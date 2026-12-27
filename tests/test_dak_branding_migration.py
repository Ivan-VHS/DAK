from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

import rename_os_branding_to_dak as migration  # noqa: E402


class DAKBrandingMigrationTests(unittest.TestCase):
    def test_canonical_display_name_and_bootloader_names_are_rewritten(self) -> None:
        self.assertEqual(
            migration.rewrite("Duck OS / DuckBoot / duckboot / DUCKBOOT"),
            "DAK OS / DAKBoot / dakboot / DAKBOOT",
        )

    def test_separate_duckstory_product_name_is_preserved(self) -> None:
        for value in ("DuckStory", "DUCKSTORY", "duckstory"):
            with self.subTest(value=value):
                self.assertEqual(migration.rewrite(value), value)

    def test_public_v1_abi_identifiers_are_preserved(self) -> None:
        identifiers = (
            "DuckValue",
            "DuckCall",
            "DuckAbi",
            "DUCK_ABI",
            "DUCK_STATUS",
            "DUCK_OS",
            "duck_os",
            "DUCKOS",
            "DuckOS",
            "duckos",
            "DUCKID",
            "DuckID",
            "duckid",
            "DUCKPKG",
            "DuckPkg",
            "duckpkg",
        )
        for identifier in identifiers:
            with self.subTest(identifier=identifier):
                self.assertEqual(migration.rewrite(identifier), identifier)

    def test_versioned_abi_and_schema_paths_are_protected(self) -> None:
        protected = (
            "include/duckos/abi.h",
            "include/duck/limine_abi.h",
            "kernel/include/duckos/kernel.h",
            "native/abi/include/duckos/abi.h",
            "federation/rfs-01.duckos.v1.json",
            "schemas/duckos.ecosystem.v1.schema.json",
        )
        for path in protected:
            with self.subTest(path=path):
                self.assertTrue(migration.is_compatibility_path(path))
                self.assertEqual(migration.rewrite(path), path)

    def test_first_party_bootloader_source_path_remains_migratable(self) -> None:
        path = "duckboot/uefi/entry.c"
        self.assertFalse(migration.is_compatibility_path(path))
        self.assertEqual(migration.rewrite(path), "dakboot/uefi/entry.c")

    def test_generic_reaper_duck_typing_profile_is_not_rebranded(self) -> None:
        self.assertEqual(
            migration.rewrite("Duck language and duck typing", generic_reaper=True),
            "Duck language and duck typing",
        )


if __name__ == "__main__":
    unittest.main()
