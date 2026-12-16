from pathlib import Path
import json
ROOT=Path(__file__).resolve().parents[1]
HTML=(ROOT/"mobile-dak"/"index.html").read_text(encoding="utf-8")
CSS=HTML
MANIFEST=json.loads((ROOT/"mobile-dak"/"manifest.webmanifest").read_text(encoding="utf-8"))
def test_pwa_workspace_start():
 assert MANIFEST["start_url"]=="./index.html" and MANIFEST["orientation"]=="any"
 for marker in ('id="home"','id="apps"','id="settings"','id="control-center"','id="library"'): assert marker in HTML
def test_blue_white_palette_families_are_registered():
 for name in ("sapphire","azure","cobalt","sky","cornflower","turquoise","indigo","ultramarine","aquamarine","ice","storm","moon"): assert f'data-palette={name}' in HTML
 for label in ("Сапфировый","Лазурный","Кобальтовый","Васильковый","Бирюзовый","Индиговый","Ультрамариновый","Аквамариновый"): assert label in HTML
def test_adaptive_layout_and_touch_targets():
 assert "grid-template-columns:195px minmax(0,1fr) 245px" in HTML
 assert "@media(max-width:850px)" in HTML and "min-height:44px" in HTML
 assert "prefers-reduced-motion:reduce" in HTML
def test_missing_system_providers_are_not_faked():
 assert "NO PROVIDER" in HTML and "UNKNOWN" in HTML and "Нет данных" in HTML
 assert "НЕ ПОДКЛЮЧЕНО" in HTML