# Noi 1.5.2 — Signal Cinema: архитектура

Noi сохраняет действующую связку **Tk/ttk + FFplay + FFmpeg**. Оболочка отвечает за интерфейс и состояние приложения, FFplay/FFmpeg — за реальное воспроизведение, аудиовывод, A/V sync и декодирование. C++20 helper core остаётся отдельной проверяемой библиотекой; он не объявляется новым GUI или заменой текущего playback host.

## Четыре функции

| Функция | Владелец / контракт | Реальная зона ответственности |
|---|---|---|
| **CineCore Engine** | Reaper / `.rpr` | Demux/decode, transport, pause/seek, A/B, frame clock, timecode, очередь и playback lifecycle. |
| **Visual Lab** | OPlague / `.rpr` | FFmpeg filter graph, LUT, deinterlace, optics, source metadata и numerical RGB scopes. |
| **Motion & Frame Review** | Reaper / `.rpr` | Keyframe math, easing, on-twos/on-threes, onion skin, frame stepping, A/B review и локальные маркеры. |
| **Studio Control** | Pytyliki / `.rpr` | Host inventory, bounded diagnostics, local settings, offline policy, hashes и release evidence. |

Сводная точка входа — `build_noi_studio_plan()`. Контрактные `.rpr` исходники и JSON-проекции находятся в `reaper/`, `integrations/` и `src/noi/assets/`.

## GUI: Signal Cinema

- База — графит/почти чёрный, белая читаемая типографика, один сигнально-жёлтый акцент.
- Композиция — tool rail / центральный 16:9 viewport / inspector; очередь — drawer; транспорт центрирован.
- Из семи концептов взяты Bento-композиция, Noir Signal-контраст, Cinema Deck-транспорт, Edit Suite-инспектор, сдержанная Frosted-глубина и Terminal-метки.
- Удалены конкурирующие фронтенды и псевдометрики. Нет декоративного металлического корпуса и симулированной GPU-телеметрии.
- `design/noi-signal-cinema.tokens.json` — единый источник цветовых, типографических и композиционных токенов.

## Аудио-граница

Обычный аудиопоток видео, выбор аудиодорожки, громкость и синхронизация остаются в Noi. Аудиомастеринг, loudness, обработка, эффекты и stems вынесены из приложения: владелец этих возможностей — VentuSample. `audio_pipeline.py`, аудиопрофили, их тесты и неисполняемый мост удалены.

## Реализация и честные ограничения

- Python/Tk — активная GUI-оболочка; C++20 — вспомогательное нативное ядро.
- FFplay/FFmpeg — реальный media backend; нет MPV dependency.
- Qt6/QML, ImGui, Slint и HTML не заявляются активными оболочками.
- GLSL/HLSL/SPIR-V ресурсы не являются активными FFplay shader passes.
- HDR output, аппаратное декодирование, GPU статистика и AI upscale зависят от установленного backend и измеряются/подтверждаются отдельно.
- VentuSample, Pytyliki и OPlague не клонируются и не запускаются автоматически; внешние границы отражены в интеграционном отчёте.
