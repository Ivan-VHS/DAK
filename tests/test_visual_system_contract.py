from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CSS = (ROOT / "mora" / "styles.css").read_text(encoding="utf-8")
CONTRACT = (ROOT / "docs" / "visual-system.v1.json").read_text(encoding="utf-8")


def test_mora_uses_layered_progressive_css():
    for feature in (
        "@layer reset, legacy, tokens, base, components, utilities;",
        "@container mora-app",
        "@supports selector(.app-area:has(.app-tile:focus-visible))",
        "color-mix(in oklch",
        "oklch(from var(--mora-brand)",
        "grid-template-columns: subgrid",
        "position-anchor: --mora-anchor",
        "[popover].mora-popover",
        "animation-timeline: scroll(root block)",
        "prefers-reduced-motion: reduce",
        ":focus-visible",
    ):
        assert feature in CSS, f"missing progressive CSS feature: {feature}"


def test_dak_keeps_canonical_identity_and_semantic_geometry():
    assert "--mora-page: #050505" in CSS
    assert "--mora-brand: #FFD700" in CSS
    assert "--mora-space-7: 48px" in CSS
    assert '"DAK": "Mora-CSS-preview-and-native-host"' in CONTRACT


def test_visual_contract_requires_accessible_motion_and_targets():
    assert '"minimumInteractiveTargetPx": 44' in CONTRACT
    assert '"wcagTextContrastNormal": 4.5' in CONTRACT
    assert '"reducedMotion": "disable-nonessential"' in CONTRACT
