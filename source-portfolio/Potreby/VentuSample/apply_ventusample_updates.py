#!/usr/bin/env python3
"""Install the offline impact bus and wire it into VentuSample's game-audio pack."""
from __future__ import annotations

import argparse
import shutil
from pathlib import Path


def replace_once(path: Path, old: str, new: str, label: str) -> None:
    source = path.read_text(encoding="utf-8")
    count = source.count(old)
    if count != 1:
        raise RuntimeError(f"{label}: expected one exact source match in {path}, found {count}")
    path.write_text(source.replace(old, new, 1), encoding="utf-8")


def install_payload(root: Path, payload_root: Path) -> None:
    for relative in (
        "src/impact_signal_bus.hpp",
        "src/impact_signal_bus.cpp",
        "tests/test_impact_signal_bus.cpp",
        "docs/IMPACT_SIGNAL_BUS_V1.md",
    ):
        source = payload_root / relative
        destination = root / relative
        if not source.is_file():
            raise FileNotFoundError(f"payload file is missing: {source}")
        destination.parent.mkdir(parents=True, exist_ok=True)
        if destination.exists():
            if destination.read_bytes() != source.read_bytes():
                raise RuntimeError(f"refusing to overwrite a different existing file: {destination}")
            continue
        shutil.copy2(source, destination)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repository", type=Path, help="path to the VentuSample repository root")
    root = parser.parse_args().repository.resolve()
    payload_root = Path(__file__).resolve().parent
    install_payload(root, payload_root)

    replace_once(
        root / "CMakeLists.txt",
        """add_library(ventusample_game_audio STATIC
    src/game_audio_pack.cpp
    src/game_audio_pack.hpp
)""",
        """add_library(ventusample_game_audio STATIC
    src/game_audio_pack.cpp
    src/game_audio_pack.hpp
    src/impact_signal_bus.cpp
    src/impact_signal_bus.hpp
)""",
        "game-audio library sources",
    )
    replace_once(
        root / "CMakeLists.txt",
        """    add_executable(ventusample_game_audio_pack_tests tests/test_game_audio_pack.cpp)
    target_link_libraries(ventusample_game_audio_pack_tests PRIVATE ventusample_game_audio)
    add_test(NAME ventusample-game-audio-pack COMMAND ventusample_game_audio_pack_tests)
""",
        """    add_executable(ventusample_game_audio_pack_tests tests/test_game_audio_pack.cpp)
    target_link_libraries(ventusample_game_audio_pack_tests PRIVATE ventusample_game_audio)
    add_test(NAME ventusample-game-audio-pack COMMAND ventusample_game_audio_pack_tests)

    add_executable(ventusample_impact_signal_bus_tests tests/test_impact_signal_bus.cpp)
    target_link_libraries(ventusample_impact_signal_bus_tests PRIVATE ventusample_game_audio)
    add_test(NAME ventusample-impact-signal-bus COMMAND ventusample_impact_signal_bus_tests)
""",
        "impact-bus CTest target",
    )
    replace_once(
        root / "src/game_audio_pack.cpp",
        '#include "game_audio_pack.hpp"\n',
        '#include "game_audio_pack.hpp"\n#include "impact_signal_bus.hpp"\n\n#include <utility>\n',
        "impact-bus include",
    )
    replace_once(
        root / "src/game_audio_pack.cpp",
        """Buffer makeEffect(const EffectRecipe& recipe, int sample_rate, std::uint32_t seed) {
    Buffer audio;
    audio.sample_rate = sample_rate;
    const auto frames = frameCount(recipe.duration, sample_rate);""",
        """Buffer makeEffect(const EffectRecipe& recipe, int sample_rate, std::uint32_t seed) {
    Buffer audio;
    audio.sample_rate = sample_rate;
    if (recipe.kind == EffectKind::BladeImpact) {
        ImpactRequest request;
        request.sample_rate = sample_rate;
        request.seed = seed;
        request.strength_permille = 860u;
        request.duration_ms = static_cast<std::uint32_t>(std::lround(recipe.duration * 1000.0));
        request.impact_class = ImpactClass::Heavy;
        auto impact = MaxPuritySignalBus::render(request);
        if (!impact) return audio;
        audio.samples = std::move(impact.interleaved);
        return audio;
    }
    const auto frames = frameCount(recipe.duration, sample_rate);""",
        "blade impact rendering route",
    )
    replace_once(
        root / "tests/test_game_audio_pack.cpp",
        """    require(readBytes(first.pack_directory / "duck-os/notification.wav") ==
            readBytes(second.pack_directory / "duck-os/notification.wav"),
            "fixed seed must produce byte-identical OS sounds");
""",
        """    require(readBytes(first.pack_directory / "duck-os/notification.wav") ==
            readBytes(second.pack_directory / "duck-os/notification.wav"),
            "fixed seed must produce byte-identical OS sounds");
    require(readBytes(first.pack_directory / "game/combat/blade_impact.wav") ==
            readBytes(second.pack_directory / "game/combat/blade_impact.wav"),
            "fixed seed must produce byte-identical 32 Hz impact assets");
""",
        "deterministic impact pack assertion",
    )
    print("VentuSample impact bus installed. Build the native target and run CTest before merge.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
