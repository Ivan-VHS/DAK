# Potreby — интеграционный контракт DAK

## Продукт

Potreby — самостоятельная офлайн-игра 1×1 в категории Games. Она владеет ростером, боевой симуляцией, раундами, реплеями и игровыми voice assets. Ядро DAK не исполняет боевую логику от имени игры.

## Единственный runtime authority

| Часть | Владелец | Ответственность |
|---|---|---|
| Бой | `src/combat.c`, `include/potreby/combat.h` | input admission, move state, hit confirmation, damage, stun, rounds, state digest |
| Реплеи | `src/replay.c` | versioned input stream, digest checkpoints, CRC32 |
| CPU | `src/hyr_ai.c` | выбор обычных Potreby input masks |
| Round director | `src/round_director.c` | bounded AI phrase generation; не подтверждает hits |
| Presentation | `src/hyr_engine.c` + HYR C17 | fixed-step budget, entity projection, broad-phase diagnostics, state hash, software renderer |
| Window / input / audio | `host/qt/hyr_main.cpp` | Qt window, keyboard events, image surface, QSoundEffect events |
| Content metadata | `data/*.json`, `assets/assets.v1.json` | roster, arenas, audio and package contracts |

Боевой resolver вызывается на каждый принятый tick. HYR не является вторым источником истины и не применяет урон.

## Нативная сборка

Точка входа: `host/qt/hyr_main.cpp`, target: `potreby_native`. Зависимости — Qt 6.4 Widgets и Multimedia, `dak_potreby_combat`, `dak_potreby_hyr_engine`. Qt resource collection `host/qt/potreby_audio.qrc` встраивает 15 WAV clips; source bank находится в `assets/audio/voice-bank.v1.json`.

```sh
cmake -S . -B build/potreby -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --parallel 2 --target potreby_native potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|potreby-native-smoke'
```

## Граница DAK / Mora

Potreby сейчас является обычным пользовательским процессом с собственным Qt окном. App manifest задаёт package ID, capability boundary и намерение запуска. Это **не** доказательство того, что Mora уже зарегистрировала, установила и запускает приложение.

Для полноценной shell-интеграции нужны:
- фактический Mora registrar, package resolver и запуск по явному действию пользователя;
- проверка package-contained executable и working directory;
- изоляция пользовательского профиля и lifecycle процесса;
- проверенные input, window/focus и package update/rollback transitions.

Ядру DAK не приписываются game window, production compositor, GPU, gamepad, audio или network services, пока они отдельно не реализованы и не протестированы.

## Assets и звук

Пакет включает 15 коротких voice clips в WAV PCM16 mono 48 kHz. QSoundEffect воспроизводит их при переходах боевых состояний; звук не меняет simulation tick, replay digest или hit confirmation. В проект не добавляется audio-production/generator subsystem и не импортируются soundtrack packs.

Portrait art и статичные character pose concepts являются референсами. Они не подменяют утверждённые игровые спрайт-листы, покадровые анимации, pivot metadata и animation clips.

## Сеть

Режим — offline only. Online PvP, rollback, matchmaking и spectator transport не заявлены. Для сетевого этапа сначала нужны deterministic transport/replay protocol, timeout policy, desync recovery и тесты на потери и перестановку пакетов.
