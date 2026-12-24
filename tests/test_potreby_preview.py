from __future__ import annotations

from html.parser import HTMLParser
from pathlib import Path
import unittest


REPO_ROOT = Path(__file__).resolve().parents[1]
PREVIEW_DIR = REPO_ROOT / "apps" / "potreby" / "preview"


class PreviewDocumentParser(HTMLParser):
    def __init__(self) -> None:
        super().__init__(convert_charrefs=True)
        self.local_assets: list[str] = []
        self.mode_buttons: set[str] = set()
        self.title_text = ""
        self._inside_title = False
        self.tags: set[str] = set()

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        values = dict(attrs)
        self.tags.add(tag)

        if tag == "title":
            self._inside_title = True

        if tag in {"script", "img"} and values.get("src"):
            self.local_assets.append(values["src"] or "")

        if tag == "link" and values.get("rel") == "stylesheet" and values.get("href"):
            self.local_assets.append(values["href"] or "")

        if tag == "button" and values.get("data-mode"):
            self.mode_buttons.add(values["data-mode"] or "")

    def handle_endtag(self, tag: str) -> None:
        if tag == "title":
            self._inside_title = False

    def handle_data(self, data: str) -> None:
        if self._inside_title:
            self.title_text += data


class PotrebyPreviewTests(unittest.TestCase):
    def test_document_and_local_assets_are_present(self) -> None:
        html_path = PREVIEW_DIR / "index.html"
        self.assertTrue(html_path.is_file(), "showcase index.html is missing")

        parser = PreviewDocumentParser()
        parser.feed(html_path.read_text(encoding="utf-8"))

        self.assertIn("Potreby", parser.title_text)
        self.assertTrue({"main", "header", "footer", "button"}.issubset(parser.tags))
        self.assertEqual(parser.mode_buttons, {"arcade", "versus", "dojo"})

        for asset_ref in parser.local_assets:
            self.assertFalse(
                asset_ref.startswith(("http://", "https://", "//")),
                f"showcase must not load remote assets: {asset_ref}",
            )
            asset_path = (PREVIEW_DIR / asset_ref).resolve()
            self.assertTrue(
                asset_path.is_relative_to(REPO_ROOT.resolve()),
                f"asset escapes repository: {asset_ref}",
            )
            self.assertTrue(asset_path.is_file(), f"missing local asset: {asset_ref}")

    def test_current_nonhuman_roster_is_visible_by_callsign_only(self) -> None:
        html = (PREVIEW_DIR / "index.html").read_text(encoding="utf-8")
        upper = html.upper()

        self.assertIn("AXIS-7", upper)
        self.assertIn("LOOM-3", upper)
        self.assertNotIn("IVAN", upper)
        self.assertNotIn("MORA", upper)
        self.assertIn("ENGINE NOT CONNECTED", upper)

    def test_preview_is_responsive_and_respects_reduced_motion(self) -> None:
        css = (PREVIEW_DIR / "preview.css").read_text(encoding="utf-8")

        self.assertIn("@media (max-width: 900px)", css)
        self.assertIn("@media (max-width: 620px)", css)
        self.assertIn("@media (prefers-reduced-motion: reduce)", css)
        self.assertNotIn("@import", css)
        self.assertNotIn("https://", css)

    def test_showcase_controls_do_not_claim_to_run_combat(self) -> None:
        script = (PREVIEW_DIR / "preview.js").read_text(encoding="utf-8")
        readme = (PREVIEW_DIR / "README.md").read_text(encoding="utf-8")

        self.assertIn("does not launch or advance a match", script)
        self.assertIn("combat state", script)
        self.assertIn("not a playable match", readme.lower())
        self.assertIn("combat core", readme.lower())


if __name__ == "__main__":
    unittest.main()
