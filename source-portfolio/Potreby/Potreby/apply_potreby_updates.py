#!/usr/bin/env python3
"""Apply the Potreby in-place integration hunks to a clean repository checkout."""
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


def append_once(path: Path, marker: str, block: str, label: str) -> None:
    source = path.read_text(encoding="utf-8")
    if block.strip() in source:
        return
    if marker not in source:
        raise RuntimeError(f"{label}: insertion marker not found in {path}")
    path.write_text(source.replace(marker, marker + block, 1), encoding="utf-8")


def install_payload(repository_root: Path, payload_root: Path) -> None:
    payload_paths = (
        "02-Current-Source/v0.4.0/reaper/source/potreby_combat_calibration.rpr",
        "02-Current-Source/v0.4.0/reaper/source/potreby_replay_dump_v1.rpr",
        "02-Current-Source/v0.4.0/reaper/tests/test_combat_calibration.rpr",
        "02-Current-Source/v0.4.0/docs/COMBAT_CALIBRATION_V1.md",
        "docs/ECOSYSTEM_INTEGRATION_NOTES_V1.md",
        "docs/RELEASE_CHECKLIST_ADDENDUM_V1.md",
        "schemas/potreby.release.v1.schema.json",
        "tools/create_release_manifest.py",
        "tests/test_release_manifest.py",
    )
    for relative in payload_paths:
        source = payload_root / relative
        destination = repository_root / relative
        if not source.is_file():
            raise FileNotFoundError(f"payload file is missing: {source}")
        destination.parent.mkdir(parents=True, exist_ok=True)
        if destination.exists():
            if destination.read_bytes() != source.read_bytes():
                raise RuntimeError(
                    f"refusing to overwrite a different existing file: {destination}"
                )
            continue
        shutil.copy2(source, destination)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repository", type=Path, help="path to the Potreby repository root")
    root = parser.parse_args().repository.resolve()
    payload_root = Path(__file__).resolve().parent
    install_payload(root, payload_root)
    source = root / "02-Current-Source/v0.4.0/reaper/source/potreby_engine.rpr"
    ai = root / "02-Current-Source/v0.4.0/reaper/source/potreby_ai.rpr"
    ci = root / ".github/workflows/ci.yml"
    release = root / ".github/workflows/release.yml"
    contracts = root / ".github/workflows/reaper-contracts.yml"
    validator = root / "tools/validate_data.py"

    replace_once(source,
        'import "potreby_data.rpr" as data\n',
        'import "potreby_data.rpr" as data\nimport "potreby_combat_calibration.rpr" as calibration\n',
        "engine calibration import")

    old_attack = '''        make total_frames := move[2] + move[3] + move[4]
        when next_frame >= total_frames {
            when button > 0 and not guard {
                make recovered := fighter_replace(fighter, fighter[3], fighter[4], fighter[5], stamina,
                                                  fighter[7], "idle", 0, 0, false, combo,
                                                  false, fighter[14], fighter[15])
                yield begin_attack(recovered, button)
            }
            yield fighter_replace(fighter, fighter[3], fighter[4], fighter[5], stamina,
                                  fighter[7], "idle", 0, 0, false, combo,
                                  false, fighter[14], fighter[15])
        }
'''
    new_attack = '''        make timeline := calibration["move_timeline"](move, fighter[10], fighter[12], fighter[7], fighter[6])
        make cancel_window := calibration["micro_cancel_window"](fighter[10], button, fighter[7], fighter[6])
        when button > 0 and not guard and cancel_window > 0 and next_frame >= timeline[3] - cancel_window {
            make recovered := fighter_replace(fighter, fighter[3], fighter[4], fighter[5], stamina,
                                              fighter[7], "idle", 0, 0, false, combo,
                                              false, fighter[14], fighter[15])
            yield begin_attack(recovered, button)
        }
        when next_frame >= timeline[3] {
            yield fighter_replace(fighter, fighter[3], fighter[4], fighter[5], stamina,
                                  fighter[7], "idle", 0, 0, false, combo,
                                  false, fighter[14], fighter[15])
        }
'''
    replace_once(source, old_attack, new_attack, "frame sequencer/micro-cancel")
    replace_once(source,
        '    make active_start := move[2]\n    make active_end := move[2] + move[3]\n',
        '    make timeline := calibration["move_timeline"](move, attacker[10], attacker[12], attacker[7], attacker[6])\n',
        "active timeline")
    replace_once(source,
        '    make close_enough := distance_between(attacker, defender) <= move[8]\n',
        '    make effective_range := calibration["legacy_hitbox_hook"](move[8], defender[8], attacker[10])\n'
        '    make close_enough := distance_between(attacker, defender) <= effective_range\n',
        "legacy hitbox/dynamic hurtbox")
    replace_once(source,
        '    when attacker[9] < active_start or attacker[9] >= active_end or not correct_side or not close_enough {\n',
        '    when attacker[9] < timeline[1] or attacker[9] >= timeline[2] or not correct_side or not close_enough {\n',
        "active hit-frame boundaries")
    replace_once(source,
        '    make raw_damage := (move[5] * scale) // 100\n',
        '    make hype := calibration["style_hype_multiplier"](attacker[12], attacker[7])\n'
        '    make raw_damage := (move[5] * scale * hype) // 100000\n',
        "style meter/hype multiplier")
    replace_once(source,
        '    vary pause := 4\n    when is_guarding { change pause := 3 }\n',
        '    make pause := calibration["transient_hitstop"](attacker[10], is_guarding, damage)\n',
        "transient hitstop calibration")

    merge_function = '''
# Merge two same-tick hit results without making the second attacker disappear.
# The incoming hit owns position/health/reaction; outgoing hit-owned meter/combo
# progress is retained. This preserves symmetric trade resolution.
export craft merge_trade_state(original, outgoing, incoming) {
    make meter_delta := (outgoing[7] - original[7]) + (incoming[7] - original[7])
    make next_meter := calibration["bounded_integer"](original[7] + meter_delta, 0, 100)
    vary next_stamina := outgoing[6]
    when incoming[6] < next_stamina { change next_stamina := incoming[6] }
    yield fighter_replace(
        original, incoming[3], incoming[4], incoming[5], next_stamina, next_meter,
        incoming[8], incoming[9], 0, outgoing[11], outgoing[12], false,
        original[14], original[15]
    )
}

export craft resolve_contact_with_feedback(attacker, defender, arena_width, tick_index) {
    make contact := resolve_contact(attacker, defender, arena_width)
    when contact[2] == 0 { yield [contact, []] }
    make event := calibration["make_hit_feedback_event"](tick_index, attacker, defender, contact[1])
    yield [contact, event]
}

'''
    append_once(source, 'export craft finish_round(world, p1, p2, timer_left) {', merge_function,
                "trade merge and hit feedback")

    old_contacts = '''    make contact1 := resolve_contact(p1, p2, 1000)
    change p1 := contact1[0]
    change p2 := contact1[1]
    vary pause := contact1[3]

    make contact2 := resolve_contact(p2, p1, 1000)
    change p2 := contact2[0]
    change p1 := contact2[1]
    when contact2[3] > pause { change pause := contact2[3] }
'''
    new_contacts = '''    # Both hit checks use the same post-movement frame snapshot. Results are
    # committed together so valid same-tick trades cannot be suppressed.
    make contact1 := resolve_contact(p1, p2, 1000)
    make contact2 := resolve_contact(p2, p1, 1000)
    vary pause := contact1[3]
    when contact2[3] > pause { change pause := contact2[3] }

    when contact1[2] == 1 and contact2[2] == 1 {
        change p1 := merge_trade_state(faced[0], contact1[0], contact2[1])
        change p2 := merge_trade_state(faced[1], contact2[0], contact1[1])
    }
    when contact1[2] == 1 and contact2[2] == 0 {
        change p1 := contact1[0]
        change p2 := contact1[1]
    }
    when contact1[2] == 0 and contact2[2] == 1 {
        change p2 := contact2[0]
        change p1 := contact2[1]
    }
'''
    replace_once(source, old_contacts, new_contacts, "master frame sequencer simultaneous contacts")
    append_once(source, 'export craft reset_match(player_id, opponent_id, stage_id) {\n    yield make_world(player_id, opponent_id, stage_id)\n}\n', '''

# Compatibility side-channel for hosts that need frame-stamped visual/audio
# feedback. The canonical world and replay checksum formats remain unchanged.
export craft step_world_with_feedback(world, input_p1, input_p2) {
    make stepped := step_world(world, input_p1, input_p2)
    when world[5] != "fight" or world[6] > 0 { yield [stepped, [[], []]] }
    make p1_step := step_fighter(world[0], input_p1, 1000)
    make p2_step := step_fighter(world[1], input_p2, 1000)
    make faced := face_pair(p1_step, p2_step)
    make tick_index := world[2] + 1
    make contact1 := resolve_contact_with_feedback(faced[0], faced[1], 1000, tick_index)
    make contact2 := resolve_contact_with_feedback(faced[1], faced[0], 1000, tick_index)
    yield [stepped, [contact1[1], contact2[1]]]
}
''', "feedback side channel")

    replace_once(ai,
        'import "potreby_engine.rpr" as engine\n',
        'import "potreby_engine.rpr" as engine\nimport "potreby_combat_calibration.rpr" as calibration\n',
        "AI calibration import")
    replace_once(ai,
        '    when difficulty >= 2 and cpu[7] >= special[10] and distance <= special[8] {\n'
        '        yield [0, false, 3]\n'
        '    }\n',
        '    make directed_action := calibration["ai_combo_director"](distance, cpu[12], cpu[7], difficulty, special[10])\n'
        '    when directed_action > 0 { yield [0, false, directed_action] }\n',
        "heuristic combo director")
    replace_once(ai,
        '    when distance <= 112 {\n        yield [0, false, 1]\n    }\n',
        '    when distance <= 112 {\n'
        '        make pattern_action := calibration["procedural_pattern_synthesis"](cpu[0], cpu[12], difficulty, cpu[7], special[10])\n'
        '        yield [0, false, pattern_action]\n'
        '    }\n',
        "procedural AI pattern synthesis")

    replace_once(ci,
        'cmake -S . -B build -DPOTREBY_BUILD_TESTS=ON -DPOTREBY_BUILD_TOOLS=ON -DCMAKE_BUILD_TYPE=Release',
        'cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release',
        "CI CMake cache options")
    replace_once(ci,
        '      - name: Package smoke-tested runtime\n        run: cpack --config build/CPackConfig.cmake -G ZIP\n',
        '      - name: Package smoke-tested runtime\n'
        '        shell: bash\n'
        '        run: |\n'
        '          set -euo pipefail\n'
        '          cmake --build build --target package\n'
        '          mapfile -t packages < <(find build -maxdepth 1 -type f -name "Potreby-*-Linux-*.tar.gz" -print)\n'
        '          test "${#packages[@]}" -eq 1\n'
        '          tar -tzf "${packages[0]}" | grep -Eq "(^|/)bin/potreby$"\n'
        '          sha256sum "${packages[0]}" > "${packages[0]}.sha256"\n',
        "CI package smoke")
    append_once(ci, '      - name: Validate authoritative game data\n        run: python tools/validate_data.py\n',
        '      - name: Test release manifest contract\n'
        '        run: |\n'
        '          python -m py_compile tools/validate_data.py tools/create_release_manifest.py\n'
        "          python -m unittest discover -s tests -p \"test_release_manifest.py\" -v\n",
        "CI release manifest tests")

    replace_once(release,
        '          cp build/Potreby-0.4.0-Linux-x86_64.tar.gz dist/\n'
        '          (cd dist && sha256sum potreby-linux-x86_64 Potreby-0.4.0-Linux-x86_64.tar.gz > SHA256SUMS)\n',
        '          mapfile -t packages < <(find build -maxdepth 1 -type f -name "Potreby-*-Linux-*.tar.gz" -print)\n'
        '          test "${#packages[@]}" -eq 1\n'
        '          archive="${packages[0]}"\n'
        '          tar -tzf "$archive" | grep -Eq "(^|/)bin/potreby$"\n'
        '          cp "$archive" dist/\n'
        '          (cd dist && sha256sum potreby-linux-x86_64 "$(basename "$archive")" > SHA256SUMS)\n'
        '          project_version="$(sed -nE \'s/^project\\(Potreby VERSION ([0-9]+\\.[0-9]+\\.[0-9]+).*/\\1/p\' CMakeLists.txt | head -n1)"\n'
        '          if [[ "$GITHUB_REF_TYPE" == "tag" && "${GITHUB_REF_NAME#v}" != "$project_version" ]]; then\n'
        '            echo "Release tag must match CMake project version ($project_version)." >&2\n'
        '            exit 1\n'
        '          fi\n'
        '          python tools/create_release_manifest.py --directory dist --version "$project_version" --commit "$GITHUB_SHA" --platform linux-x86_64 --compiler "$(c++ --version | head -n1)" --ref "$GITHUB_REF"\n'
        '          python tools/create_release_manifest.py --directory dist --manifest RELEASE-MANIFEST.json --verify\n',
        "release archive discovery and provenance")

    old_checks = '''      - name: Check Potreby Reaper modules and tests
        run: |
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/source/potreby_match_bo3.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/tests/test_potreby_round_8slots_v2.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/tests/test_match_bo3.rpr

      - name: Run Potreby Reaper acceptance tests
        run: |
          python -m reaper 02-Current-Source/v0.4.0/reaper/tests/test_potreby_round_8slots_v2.rpr
          python -m reaper 02-Current-Source/v0.4.0/reaper/tests/test_match_bo3.rpr
'''
    new_checks = '''      - name: Check Potreby Reaper modules and tests
        run: |
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/source/potreby_engine.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/source/potreby_ai.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/source/potreby_combat_calibration.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/source/potreby_replay.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/source/potreby_replay_dump_v1.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/tests/test_potreby_round_8slots_v2.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/tests/test_match_bo3.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/tests/test_replay.rpr
          python -m reaper --check 02-Current-Source/v0.4.0/reaper/tests/test_combat_calibration.rpr

      - name: Run Potreby Reaper acceptance tests
        run: |
          python -m reaper 02-Current-Source/v0.4.0/reaper/tests/test_potreby_round_8slots_v2.rpr
          python -m reaper 02-Current-Source/v0.4.0/reaper/tests/test_match_bo3.rpr
          python -m reaper 02-Current-Source/v0.4.0/reaper/tests/test_replay.rpr
          python -m reaper 02-Current-Source/v0.4.0/reaper/tests/test_combat_calibration.rpr
'''
    replace_once(contracts, old_checks, new_checks, "Reaper parser/runtime contracts")

    source_root = '    runtime = project.get("canonical_runtime", {})\n    require(runtime.get("simulation_rate_hz") == 60, "canonical simulation rate must remain 60 Hz")\n'
    addition = '''    resolve_source_path("reaper/source/potreby_combat_calibration.rpr", "combat calibration module")
    resolve_source_path("reaper/source/potreby_replay_dump_v1.rpr", "replay dump provenance module")
    resolve_source_path("reaper/tests/test_combat_calibration.rpr", "combat calibration acceptance tests")
'''
    replace_once(validator, source_root, source_root + addition, "authoritative data validator")

    print("Potreby integration updates applied. Review the diff and run the Reaper/CMake workflows before merge.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
