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


def test_revival_palette_restores_neutral_surfaces_and_semantic_danger():
    assert "--mora-surface: #101010" in CSS
    assert "--mora-elevated: #171717" in CSS
    assert "--mora-secondary: #E5E5E5" in CSS
    assert "--mora-muted: #A6A6A6" in CSS
    assert "--mora-brand-hover: #FFE6A3" in CSS
    assert "--mora-danger: rgba(227,93,91,1)" in CSS
    assert "@media (max-width: 760px)" in CSS
    assert ".dock-item { flex: 0 0 44px; }" in CSS
