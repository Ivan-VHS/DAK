from noi.ui_runtime import (
    ActionDebouncer,
    SpringValue,
    fuzzy_score,
    format_frame_counter,
    modifier_step,
    rank_fuzzy,
    remember_recent,
    responsive_chrome_mode,
)


def test_critical_action_debounce_has_a_50ms_floor():
    debounce = ActionDebouncer(default_interval=0.05)
    assert debounce.allow("play", now=1.0)
    assert not debounce.allow("play", now=1.049)
    assert debounce.allow("play", now=1.05)
    assert debounce.allow("fullscreen", now=1.051)


def test_spring_value_converges_without_overshooting_unboundedly():
    spring = SpringValue(0.0, 1.0)
    values = [spring.step(1 / 60, stiffness=300, damping=20) for _ in range(100)]
    assert 0.99 <= spring.value <= 1.001
    assert all(-0.1 <= value <= 1.2 for value in values)
    assert spring.velocity == 0.0


def test_fuzzy_command_search_accepts_non_contiguous_matches():
    assert fuzzy_score("plpy", "[PLAYBACK] Play / Pause") is not None
    ranked = rank_fuzzy("vol db", ["[PLAYBACK] Play / Pause", "[VOLUME] Perceptual dB Fader", "[VIEW] Fullscreen"])
    assert ranked[0].label == "[VOLUME] Perceptual dB Fader"


def test_modifier_steps_support_fine_and_coarse_adjustment():
    assert modifier_step(2.0) == 2.0
    assert modifier_step(2.0, shift=True) == 0.2
    assert modifier_step(2.0, control=True) == 20.0
    assert modifier_step(2.0, shift=True, control=True) == 20.0


def test_recent_tools_are_deduplicated_and_limited_to_three():
    assert remember_recent(["A", "B", "C"], "B") == ["B", "A", "C"]
    assert remember_recent(["A", "B", "C"], "D") == ["D", "A", "B"]


def test_responsive_layout_never_collapses_a_pinned_panel():
    assert responsive_chrome_mode(1100) == "compact"
    assert responsive_chrome_mode(1100, pinned=True) == "expanded"
    assert responsive_chrome_mode(1440) == "expanded"


def test_frame_counter_is_source_metadata_only():
    assert format_frame_counter(0.0, 100.0, 24.0) == "FRAME 000000 / 002400"
    assert format_frame_counter(4.0, 100.0, 24.0) == "FRAME 000096 / 002400"
    assert format_frame_counter(100.0, 100.0, 24.0) == "FRAME 002399 / 002400"
    assert format_frame_counter(4.0, 100.0, None) == "FRAME — / —"
    assert format_frame_counter(float("nan"), 100.0, 24.0) == "FRAME — / —"
