# Potreby — единая дорожная карта

## P0 — воспроизводимая нативная сборка
- Один C17 combat authority и один HYR presentation projection.
- Qt6 resource paths, voice bank, package inputs и clean Release build.
- GCC/Clang build, CTest, native offscreen smoke test, packaged artifact checksum.
- Один source-of-truth manifest и согласованная документация.

## P1 — контроль и боевой regression
- Проверить клавиши P1/P2, simultaneous inputs, key release и focus loss.
- Усилить tests для направления, guard, light/heavy/special, blockstun, hitstop, round transitions и replay determinism.
- Зафиксировать frame data для всех matchup пар, затем проводить баланс-тесты.

## P2 — игровой character art pipeline
- Утвердить отдельный atlas и animation clips для каждого из 15 бойцов.
- Описать frame timing, feet-center pivot, palette, hurtbox/hitbox offsets и cancellation windows.
- Добавить import validation и screenshot regression; статичный концепт-лист не считать animation set.

## P3 — арен, HUD и game feel
- Реализовать 9 отдельных playable stages, transitions, camera bounds и stage-specific collision rules.
- Подключить animation clips, hitstop presentation, VFX и читаемый combat HUD.
- Добавить training fixtures и matchup lab.

## P4 — пользовательская доставка DAK
- Подключить Mora discovery, installer, explicit launch, user-data sandbox и package rollback.
- Проверить focus/resize/display loss, controller mapping/hotplug и audio device fallback.
- Квалифицировать package install/update/uninstall lifecycle.

## P5 — онлайн после стабилизации офлайна
- Спроектировать transport protocol, rollback determinism, replay interoperability, reconnect/desync handling.
- Реализовать security/rate limits и soak/netem tests.
- Не заявлять online PvP, rollback или ranked до прохождения gate.
