# Potreby status — 0.3.0

- Approved playable roster: Ivan and Mora only.
- Native C++20/X11 tactical host builds; CTest: 3/3 passed.
- Native self-test: two fighters, nine arenas, fighter passives, signature routes, comeback routes, Fake-Out, Just Guard, Wall-Splat and anti-spam checks.
- GUI smoke was launched under Xvfb and inspected. This is not a target Duck desktop release certification.
- Reaper 60 Hz simulation modules and acceptance tests are present in the source bundle. The Reaper runtime was unavailable during this build, so those tests are authored but not executed.
- Reaper simulation is not yet wired to native rendering/input.
- Final pixel-art sprite sheets, atlas automation and visual-regression snapshots remain open work.
- Online rollback, campaign persistence and final sound implementation are not claimed.

## Source bundle
The complete 28-file source snapshot is available in the delivered `Potreby_0.3.0_source.zip` and is also archived in ChatGPT Library under `/Potreby/Source 0.3.0`. The repository index and Mora integration are submitted on the Potreby feature branch; the compressed source snapshot is not yet mirrored as individual GitHub files.
