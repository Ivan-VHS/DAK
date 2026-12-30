# Potreby C# Presentation Runtime v1

Отдельный managed-модуль для усиления ощущения удара и физического контакта в Potreby. Цель модуля — перевести подтверждённое боевым ядром событие в согласованный пакет анимационных, VFX, camera, audio и haptics-команд.

## Граница ответственности

- **Potreby C17 / Reaper остаются единственным источником истины** для hitbox/hurtbox, подтверждения попадания, урона, stun, pushback, кадров боя, таймера раунда и replay state.
- C# получает только `PotrebyConfirmedImpact`, уже подтверждённый боевым resolver. Он не ищет столкновения и не применяет игровой урон.
- `NativeHitStopFrames` только передаётся дальше. Managed runtime не добавляет собственные игровые тики и не меняет длительность hit-stop.
- `IPotrebyPresentationSink` — точка подключения renderer/audio/gamepad host. Она получает cue-пакет и исполняет только те возможности, которые реально поддерживает платформа.
- Повторная последовательность события, чужой match ID, регресс simulation tick или hit-stop за пределом C17 ABI отклоняются.

## Что реализовано в C#

- Детерминированная классификация силы удара с учётом импульса, combo и типа события.
- Контактные animation cues: contact IK, recoil, flinch, block response, pushback hint, weight transfer, foot planting, grappling, ragdoll blend, air collision, cloth wind, finger curl, asymmetric fall и другие.
- Impact frames и наборы VFX: sparks, shockwave, debris, sweat/blood, block energy, heat haze, refraction, dust, persistent decals, arena-damage request и др.
- Camera cue stack: shake, directional push, zoom, Dutch tilt, rack focus, KO slow-motion, shutter, cutaway, orbit, macro, inertia pan, DOF jitter и limb tracking.
- Layered audio cues: transient, body bass, material impact, whoosh, crowd duck, sub-bass, grunts, surface friction, spatial echo, tinnitus и др.
- Направленный haptics и trigger resistance, когда host подтверждает наличие контроллера.
- Накопительное presentation-state бойца: bruises, cuts, cloth/armor damage и sweat.
- Детерминированные seeds для VFX от match seed + event sequence + effect kind.
- Визуальный профиль допускает source-texture до 8192 px, но сохраняет обязательные для текущего Potreby pixel grid и nearest sampling.

## Чего модуль не заявляет

`8192 px` — верхняя граница исходного ресурса, а не утверждение о готовом 8K framebuffer. Текущий HopeYouRise backend — 2D software/pixel-art renderer; Nanite, path tracing и ray tracing не включены. SSS, volumetric lighting, PBR, HDR, GPU-частицы и физическое разрушение арены требуют соответствующих host/backend реализаций.

Текущий C ABI Potreby пока не публикует отдельный поток `confirmed impact events`, а существующий Qt host ещё не вызывает эту managed-библиотеку. Поэтому кодовый модуль и контракт уже лежат в проекте, но визуальное/звуковое исполнение cue-пакетов в текущем исполняемом файле ещё не подключено. Для активации host должен передавать подтверждённые события в `PotrebyPresentationHostAdapter.OnConfirmedImpact()` и реализовать `IPotrebyPresentationSink`.

Gameplay-механики из исходного списка, которых ещё нет в боевом ядре (armor frames, air/juggle physics, wall/floor break, guard crush, grapple clash и т. п.), представлены только типами событий/визуальными запросами. C# не подменяет ими правила боя.

## Сборка и проверка

Требуется .NET 10 SDK.

```sh
dotnet build projects/potreby/csharp/Potreby.Presentation.csproj -c Release
dotnet run --project projects/potreby/csharp/tests/Potreby.Presentation.Tests.csproj -c Release
```

Успешный smoke-test печатает:

```text
POTREBY_CSHARP_PRESENTATION_V1:PASS
```

Подробная трассировка всех 100 пунктов исходного требования находится в [`FEATURE_COVERAGE.md`](FEATURE_COVERAGE.md).
