# Potreby — трассировка 100 visual-impact требований

Статусы:

- **C# cue/state** — managed runtime формирует структурированный cue или состояние.
- **Host gate** — нужен реальный renderer, аудиобэкенд, контроллер или asset pipeline; C# описывает запрос, но не эмулирует отсутствующий backend.
- **Core gate** — механика должна быть утверждена и реализована в authoritative C17/Reaper combat runtime до того, как presentation сможет её показывать.
- **2D N/A** — конкретная 3D-технология не является частью текущего 2D pixel-art renderer.

## I. Графика, рендеринг и детализация (1–15)

| № | Требование | Применение в Potreby |
|---:|---|---|
| 1 | Micro-surface maps / микродетали | **Host gate.** Профиль разрешает исходные страницы до 8192 px; нормали/roughness и утверждённые микротекстуры должны пройти asset validation. |
| 2 | SSS 2.0 | **Host gate.** Запрос к skin/material pass; не заявляется для текущего software renderer. |
| 3 | Nanite / micro-polygons | **2D N/A.** Вместо Nanite используются проверенные sprite atlases и точная pixel-grid геометрия. |
| 4 | PBR 4.0 | **Host gate.** Material kind доходит до cues; физический PBR pass требует отдельного renderer backend. |
| 5 | Ray tracing / path tracing | **2D N/A / disabled.** В профиле эти режимы отклоняются, пока Potreby не получит отдельный поддерживаемый backend. |
| 6 | Per-object motion blur | **C# cue + Host gate.** `PerObjectMotionBlur` cue выдаётся для сильных атак. |
| 7 | Dynamic sweat | **C# cue/state.** Пот и spray cue обновляют persistent fighter visual state. |
| 8 | Muscle / soft-tissue deformation | **C# cue + Host gate.** `MuscleFlex` и `SoftBodyDeform` привязаны к подтверждённому импакту. |
| 9 | Veins / capillaries | **C# cue + Host gate.** `VeinPulse` добавляется для тяжёлых/специальных попаданий. |
| 10 | Bruises / cuts | **C# state.** Уровни ушибов и рассечений накапливаются до 100. |
| 11 | Cloth / armor tear | **C# state + Host gate.** Раздельные cloth/armor damage значения и fragment cues; фактическая деформация экипировки зависит от ассетов и renderer. |
| 12 | Volumetric light / dust | **C# cue + Host gate.** `VolumetricDust` cue доступен host; реальный volumetric pass не включён. |
| 13 | Caustics / refraction | **C# cue + Host gate.** `RefractionParticles` cue формируется на попадании; шейдер остаётся задачей renderer. |
| 14 | Ambient occlusion | **C# cue + Host gate.** `AmbientOcclusionPulse` — локальный запрос акцента контакта; AO pass должен быть реализован host. |
| 15 | HDR Ultra | **Host gate.** Профиль допускает HDR только при поддержке хоста; текущий backend не получает заявления об HDR output. |

## II. Тайминг, анимация и соприкасаемость (16–35)

| № | Требование | Применение в Potreby |
|---:|---|---|
| 16 | Hit stop | **C# cue.** Передаётся ровно native `hitstop_frames`; C# не меняет simulation cadence. |
| 17 | Adaptive hit stop | **Core gate.** Длительность задаётся move data в authoritative ядре. Managed слой классифицирует силу для impact frames, но не подменяет игровые кадры. |
| 18 | Contact IK | **C# cue.** `ContactIk` + точка контакта и нормаль в событии. |
| 19 | Foot planting | **C# cue.** `FootPlant` поднимается для контактов ногами/землёй и падений. |
| 20 | Soft-body / mesh deform | **C# cue + Host gate.** `SoftBodyDeform` и severity; деформация выполняется skeletal/sprite backend. |
| 21 | Recoil | **C# cue.** Направленная реакция отдачи выдаётся для каждого подтверждённого контакта. |
| 22 | Block stun / pushback | **C# cue + Core.** Отдельная реакция блока и pushback hint; фактическое смещение остаётся в C17. |
| 23 | Hit reaction matrix | **C# state/cue.** `HitZone` различает голову, корпус, живот, руки, ноги, guard и окружение. |
| 24 | Weight transfer | **C# cue.** `WeightTransfer` формируется для реакции на удар. |
| 25 | Active ragdoll | **C# cue + Host gate.** Blend cue для падений/бросков; физическая симуляция должна существовать на стороне host. |
| 26 | Precision grappling | **C# cue + Core gate.** `PrecisionGrapple` для Throw/GrappleClash; правила захвата остаются в combat core. |
| 27 | Counter-hit extension | **C# cue + Core.** Counter-hit получает расширенный impact presentation; исходный combat hitstop не переопределяется. |
| 28 | Cloth/hair wind | **C# cue + Host gate.** `ClothWind` cue для fabric/armor impact. |
| 29 | Anticipation | **C# cue.** Высокая относительная скорость включает animation anticipation. |
| 30 | Eye tracking | **C# cue.** `EyeTracking` выдаётся для contact response. |
| 31 | Air-to-air collision | **Core gate.** Тип события и animation cue есть; прыжковая физика текущим ядром не заявлена. |
| 32 | Friction / drag | **C# cue + Host gate.** `SurfaceDrag` при бросках и падениях; фактический drag — animation/physics backend. |
| 33 | Flinching | **C# cue.** `Flinch` формируется для неблокированных попаданий. |
| 34 | Finger curling | **C# cue.** `FingerCurl` выдаётся в contact reaction. |
| 35 | Asymmetric fall | **C# cue + Host gate.** Cue выдаётся при KO/throw/floor break; выбор конкретной анимации — host clip catalog. |

## III. VFX, частицы и визуальный импакт (36–55)

| № | Требование | Применение в Potreby |
|---:|---|---|
| 36 | Hit sparks | **C# cue.** Точка контакта и детерминированный seed. |
| 37 | Shockwave rings | **C# cue.** Для импактов с severity от 600. |
| 38 | Impact frames | **C# cue.** 1–3 impact frames в зависимости от типа события. |
| 39 | Environment debris | **C# cue + Core gate.** Запрос выдаётся при wall/floor break событиях. |
| 40 | Blood / sweat splatter | **C# cue/state.** Управляется `EnableBloodAndSweat`; блок не создаёт blood cue. |
| 41 | Scuff marks | **C# cue.** Persistent ground scuff при неблокированном контакте. |
| 42 | Emissive flash | **C# cue.** Короткий flash на точке удара. |
| 43 | Screen distortion / heat haze | **C# cue + Host gate.** `HeatHaze` и distortion intensity cue. |
| 44 | Motion ribbons | **C# cue.** Для heavy/special/counter-hit. |
| 45 | Smoke / vortex | **C# cue.** `DustVortex` на throw/floor break. |
| 46 | Block VFX | **C# cue.** Block/guard-crush выдаёт `BlockEnergy` вместо обычного spark-only response. |
| 47 | Mesh debris | **C# cue + Host gate.** `ArmorFragments` при metal/armor material. |
| 48 | Chromatic aberration | **C# cue.** Краткий cue при severity от 750. |
| 49 | Critical vignette | **C# cue.** Только для KO. |
| 50 | Camera splatter | **C# cue + Host gate.** Выключено по умолчанию; включается `EnableCameraLensSplatter`. |
| 51 | Rim-light flashing | **C# cue.** Для special/counter/armored impact. |
| 52 | Hot metal glow | **C# cue.** Для armor/metal contact. |
| 53 | Freeze particles | **C# cue.** Длительность привязана к native hit-stop. |
| 54 | Dynamic stage degradation | **C# cue + Core/Host gate.** `ArenaDamage` request для wall/floor event; реальное разрушение требует game-state rule и stage meshes. |
| 55 | Persistent decals | **C# cue/state.** Декаль получает координату и стабильный event seed; хранение/отрисовка — host. |

## IV. Камера и кинематографичность (56–70)

| № | Требование | Применение в Potreby |
|---:|---|---|
| 56 | Camera shake | **C# cue.** Амплитуда масштабируется severity. |
| 57 | Directional camera push | **C# cue.** Направление берётся из contact normal. |
| 58 | Impact zoom | **C# cue.** Для сильных попаданий. |
| 59 | Dutch angle | **C# cue.** Для counter/KO/floor-break событий. |
| 60 | Rack focus | **C# cue.** Фокус связывается с Y контакта. |
| 61 | KO slow motion | **C# cue + Host gate.** Только presentation cue, не изменяет simulation clock. |
| 62 | Shutter angle speed | **C# cue.** Короткая shutter-change команда. |
| 63 | Cinematic cutaways | **C# cue + Host gate.** Для special/KO; host решает, допустима ли смена ракурса. |
| 64 | Low angle on falls | **C# cue.** Ground-level angle при KO. |
| 65 | Handheld shake | **C# cue.** Добавляется при высокой severity. |
| 66 | 360 sweep | **C# cue + Host gate.** Orbit cue для бросков; для side-on camera может быть проигнорирован host. |
| 67 | Macro impact shot | **C# cue.** Для KO, с указанием зоны контакта. |
| 68 | Inertia pan | **C# cue.** Для wall/floor bounce событий. |
| 69 | DOF jitter | **C# cue.** Для сильных ударов. |
| 70 | Limb tracking | **C# cue.** Для heavy/special атак. |

## V. Звуковой импакт (71–85)

| № | Требование | Применение в Potreby |
|---:|---|---|
| 71 | Layered impact sounds | **C# cue.** Несколько независимых аудиослоёв на один контакт. |
| 72 | Punchy transients | **C# cue.** Отдельный punch transient. |
| 73 | Audio ducking | **C# cue.** Crowd duck при сильном импакте. |
| 74 | Sub-bass drop | **C# cue.** Для тяжёлого события. |
| 75 | Whoosh / swish | **C# cue.** Масштабируется относительной скоростью. |
| 76 | Material differentiation | **C# cue.** Материал передаётся в `MaterialVariant`. |
| 77 | Bone cracking | **C# cue.** На counter-hit/KO; actual sample назначает host. |
| 78 | Grunts | **C# cue.** Fighter grunt при тяжёлых контактах. |
| 79 | Ground friction | **C# cue.** Throw, wall bounce и floor break. |
| 80 | Spatial audio | **C# cue.** Spatial echo при высокой severity. |
| 81 | Sonic boom / pop | **C# cue.** Для special-hit. |
| 82 | Tinnitus | **C# cue.** Для KO/stun-like presentation. |
| 83 | Weapon/material sound | **C# cue.** Отдельный material layer для armor/metal. |
| 84 | Fluid sound | **C# cue.** Опциональный FluidImpact; отключается вместе с blood/sweat. |
| 85 | Slow-motion pitch | **C# cue.** На KO; реальное time-stretching — audio host. |

## VI. Геймплей и тактильный отклик (86–100)

| № | Требование | Применение в Potreby |
|---:|---|---|
| 86 | Haptic feedback | **C# cue.** Левый/правый канал зависит от contact normal. |
| 87 | Adaptive triggers | **C# cue.** Resistance cue для block/guard-crush/throw; устройство решает host. |
| 88 | Armor frames | **Core gate.** `ArmoredHit` классифицируется для presentation; сами armor frames нельзя вводить только в C#. |
| 89 | Interrupt / counter | **Core gate.** CounterHit event уже имеет визуальный профиль; правила interruption должны подтвердить combat core. |
| 90 | Pushback scaling | **Core + C# cue.** Pushback рассчитывает Potreby; C# только выводит соответствующую реакцию. |
| 91 | Weight classes | **Core gate.** Текущий combat contract не содержит утверждённой массы персонажей. |
| 92 | Wall bounce | **Core gate + C# cue.** `WallBounce` event type имеет VFX/camera/audio response; физическое правило должно быть реализовано в core. |
| 93 | Floor break | **Core gate + C# cue.** `FloorBreak` event type имеет debris/arena response; переход уровня остаётся за core/host. |
| 94 | Air juggle decay | **Core gate + C# cue.** `JuggleImpact` и `JuggleWeightDecay` — только визуальный контракт до появления juggle simulation. |
| 95 | Counter-hit windows | **Core gate.** Окна уязвимости — frame data, не presentation. |
| 96 | Grapple clashes | **Core gate + C# cue.** `GrappleClash` event type поддержан cue-слоем, но не добавляет мини-игру захвата. |
| 97 | Double hit / trade | **Core.** Текущий C17 resolver рассчитывает simultaneous active moves из одного pre-hit snapshot; host передаёт подтверждённые стороны как отдельные sequenced events. |
| 98 | Guard crush | **Core gate + C# cue.** Есть визуальный event type, но guard meter/rules не добавляются managed runtime. |
| 99 | Per-hit combo recoil | **C# cue.** Recoil выдаётся на каждый event sequence. |
| 100 | Environmental interactions | **Core/Host gate + C# cue.** Wall/floor/environment event types могут инициировать cue-пакет; интерактивная арена должна быть реализована отдельно. |

## Release boundary

Эта трассировка не означает, что все 100 эффектов уже физически отрисованы/проиграны текущим executable. C# реализует event-to-cue runtime и состояние; renderer, sound device, gamepad provider и недостающие gameplay rules остаются явными интеграционными гейтами. Это сохраняет существующую архитектуру Potreby и не выдаёт визуальные запросы за реализованную симуляцию.
