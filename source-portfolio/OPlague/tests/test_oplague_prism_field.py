import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APPROVED = {"#0A2463", "#FB3640", "#605F5E", "#247BA0", "#E2E2E2"}
KUNGEN_V3_BRAND_COLORS = {"#252622", "#F2EEE5", "#AD432F", "#686B65"}


class OPlaguePrismFieldTests(unittest.TestCase):
    def test_machine_readable_graphic_grammar_is_o_plague_scoped(self):
        data = json.loads((ROOT / "design-system" / "oplague-imperial-blue.v1.json").read_text(encoding="utf-8"))
        grammar = data["graphic_language"]
        self.assertEqual(len(grammar["editorial_fields"]), 7)
        self.assertEqual(len(grammar["evidence_route"]), 7)
        self.assertIn("not a live progress", grammar["progress_semantics"])
        self.assertIn("not transferred", grammar["adaptation"])

    def test_route_and_preview_assets_use_only_o_plague_palette(self):
        paths = (
            ROOT / "assets" / "ui" / "oplague-prism-route.svg",
            ROOT / "assets" / "ui" / "oplague-ecosystem-motifs.svg",
            ROOT / "docs" / "uiux" / "oplague-prism-field-preview.svg",
            ROOT / "docs" / "uiux" / "oplague-ecosystem-workbench-preview.svg",
        )
        for path in paths:
            source = path.read_text(encoding="utf-8")
            colors = {value.upper() for value in re.findall(r"#[0-9A-Fa-f]{6}", source)}
            self.assertTrue(colors, str(path))
            self.assertLessEqual(colors, APPROVED, f"{path}: {sorted(colors - APPROVED)}")
            self.assertTrue(colors.issubset(APPROVED))
            self.assertFalse(colors & KUNGEN_V3_BRAND_COLORS)

    def test_native_workbench_has_seven_static_evidence_stages(self):
        source = (ROOT / "apps" / "desktop" / "ui" / "app.slint").read_text(encoding="utf-8")
        self.assertEqual(source.count("EvidenceStage {"), 7)
        self.assertIn("STATIC WORKFLOW MAP · NOT LIVE PROGRESS", source)
        self.assertIn("EVIDENCE BEFORE ACTION", source)
        self.assertIn('@image-url("../../../assets/ui/oplague-ecosystem-motifs.svg")', source)

    def test_native_workbench_preserves_rust_host_api(self):
        slint = (ROOT / "apps" / "desktop" / "ui" / "app.slint").read_text(encoding="utf-8")
        rust = (ROOT / "apps" / "desktop" / "src" / "main.rs").read_text(encoding="utf-8")
        required = (
            "device-count", "pci-count", "usb-count", "scan-summary",
            "device-list", "warnings-text", "status-text", "scan-requested",
            "export-requested", "overview-requested", "topology-requested",
            "udb-requested", "packages-requested", "latency-requested",
            "snapshots-requested", "warnings-requested",
        )
        for name in required:
            self.assertIn(name, slint, name)
        self.assertIn("set_device_count", rust)
        self.assertIn("set_warnings_text", rust)
        self.assertIn("on_export_requested", rust)
        self.assertIn("on_warnings_requested", rust)

    def test_portfolio_synthesis_covers_all_accessible_repositories(self):
        data = json.loads((ROOT / "design-system" / "oplague-imperial-blue.v1.json").read_text(encoding="utf-8"))
        grammar = data["graphic_language"]
        repositories = {entry["repo"] for entry in grammar["source_repositories"]}
        self.assertEqual(
            repositories,
            {"DAK", "Kaskad", "Kungen", "MEMENTO", "OPlague", "Pytyliki", "Reaper", "SAM", "VentuSample", "Ynifed"},
        )
        motifs = set(grammar["motifs"])
        for motif in ("orbital-survey-rings", "typed-evidence-lattice", "gate-checkpoints",
                      "revision-capsules", "provenance-mesh", "point-route"):
            self.assertIn(motif, motifs)

    def test_native_inspection_boundary_is_not_mislabelled_as_global_read_only(self):
        source = (ROOT / "apps" / "desktop" / "ui" / "app.slint").read_text(encoding="utf-8")
        self.assertIn("INSPECTION ONLY", source)
        self.assertIn("no qualified change broker is connected", source)
        self.assertIn("Privileged driver/device changes require a separately qualified broker.", source)

    def test_primary_action_has_accessible_foreground_background_pair(self):
        source = (ROOT / "apps" / "desktop" / "ui" / "app.slint").read_text(encoding="utf-8")
        start = source.index("component PrimaryAction")
        end = source.index("component EvidenceMetric", start)
        component = source[start:end]
        self.assertIn("background: #0A2463;", component)
        self.assertIn("color: #E2E2E2;", component)


if __name__ == "__main__":
    unittest.main()
