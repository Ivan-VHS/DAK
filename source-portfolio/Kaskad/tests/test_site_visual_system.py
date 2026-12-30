from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CSS = (ROOT / "site" / "styles.css").read_text(encoding="utf-8")
HTML = (ROOT / "site" / "index.html").read_text(encoding="utf-8")
CONTRACT = (ROOT / "docs" / "visual-system.v1.json").read_text(encoding="utf-8")


def test_kaskad_uses_modern_css_as_progressive_enhancement():
    for feature in (
        "@layer reset, legacy, tokens, base, components, utilities;",
        "@container kaskad-page",
        "@supports selector(.site-header:has(.mobile-menu[open]))",
        "color-mix(in oklch",
        "oklch(from var(--jade)",
        "grid-template-columns: subgrid",
        "position-anchor: --kaskad-trigger",
        "[popover].kaskad-popover",
        "animation-timeline: scroll(root block)",
        "@view-transition",
        "prefers-reduced-motion: reduce",
        ":focus-visible",
    ):
        assert feature in CSS, f"missing progressive CSS feature: {feature}"


def test_reading_progress_is_nonsemantic_decoration():
    assert '<div class="scroll-progress" aria-hidden="true"></div>' in HTML
    assert ".scroll-progress" in CSS
    assert "animation-timeline: scroll(root block)" in CSS


def test_kaskad_preserves_its_mathematical_editorial_palette():
    assert "--jade: #b9d7a5" in CSS
    assert "--violet: #b1a9cf" in CSS
    assert '"Kaskad": "semantic-html-css"' in CONTRACT


def test_shared_geometry_and_accessibility_contract_exists():
    assert '"spacingScalePx": [\n      4,\n      8,\n      12,\n      16,\n      24,\n      32,\n      48\n    ]' in CONTRACT
    assert '"minimumInteractiveTargetPx": 44' in CONTRACT
    assert '"wcagTextContrastNormal": 4.5' in CONTRACT


def test_kaskad_mora_revival_accent_preserves_jade_identity():
    assert "--gold: #d8ad58" in CSS
    assert "--earth: #5d4227" in CSS
    assert "--jade: #b9d7a5" in CSS
    assert "--violet: #b1a9cf" in CSS
    assert ".button-primary { color: #0b130c; background: linear-gradient(110deg, #e6c77e, #d8ad58);" in CSS
    assert ".mobile-menu > summary { width: 44px; height: 44px; }" in CSS
    assert ".atlas-number { width: 28px; height: 28px; border-color: rgba(216,173,88,.56); }" in CSS
    assert "@media (prefers-reduced-motion: reduce)" in CSS


def test_retro_future_atlas_layer_preserves_jade_and_imperial_gold_identity():
    for token in (
        "--atlas-frame: #151B22",
        "--atlas-metal-edge:",
        "--atlas-focus: #E6C77E",
        ".site-header",
        ".mobile-menu > summary",
        "min-width:44px",
        "min-height:44px",
        "prefers-reduced-motion:reduce",
    ):
        assert token in CSS, f"missing retro-future visual contract: {token}"
    assert "--jade: #b9d7a5" in CSS
    assert "--violet: #b1a9cf" in CSS
    assert "--gold: #d8ad58" in CSS


def test_mobile_reader_has_viewport_and_small_screen_reflow_contract():
    assert '<meta name="viewport" content="width=device-width, initial-scale=1">' in HTML
    assert "@media (max-width: 820px)" in CSS
    assert "@media (max-width: 560px)" in CSS
    assert ".mobile-menu > summary" in CSS
    assert "min-width:44px" in CSS
    assert "min-height:44px" in CSS


def test_mobile_reader_preserves_reduced_motion_and_high_contrast_modes():
    assert "prefers-reduced-motion:reduce" in CSS or "prefers-reduced-motion: reduce" in CSS
    assert "@media (forced-colors: active)" in CSS


def test_body_type_scale_and_reading_hierarchy_are_bounded():
    assert "font: 16px/1.65 Inter" in CSS
    assert ".hero-summary" in CSS and "font-size:18px" in CSS
    assert ".section-copy { font-size:16px" in CSS
    assert ".desktop-nav a, .footer-links a" in CSS
    assert ".principle p" in CSS and "font-size:16px" in CSS
    assert ".evidence-block p" in CSS and "font-size:16px" in CSS


def test_mobile_navigation_and_content_targets_remain_reachable():
    assert '<summary aria-label="Toggle navigation"' in HTML
    assert ".mobile-menu > summary { width:44px; height:44px;" in CSS
    assert ".mobile-menu nav a { min-height:44px;" in CSS
    assert "@media (max-width:420px)" in CSS
    assert "min-width:320px" in CSS
    assert "overflow-x: clip" in CSS


def test_mora_common_accessibility_baseline_does_not_recolor_kaskad_identity():
    assert "prefers-reduced-motion:reduce" in CSS
    assert ":focus-visible" in CSS
    assert "--jade: #b9d7a5" in CSS
    assert "--violet: #b1a9cf" in CSS
    assert "--gold: #d8ad58" in CSS
