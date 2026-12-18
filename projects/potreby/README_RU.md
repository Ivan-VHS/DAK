# Potreby

**Potreby** — нативный 2D-тактический файтинг. Это официальное имя объединённого продукта. **Ponble** и **Pondl** сохраняются только как исторические псевдонимы исходных материалов.

> Жанр не меняется: это файтинг. Не превращать продукт в платформер, beat-'em-up, ритм-игру или аудиоплеер.

## Состояние объединения

| Область | Каноническая база |
|---|---|
| Последняя документированная игровая версия | Ponble 0.5.0-alpha |
| Доступный полный исходный файл из Library | Ponble 0.2.0 C++20/X11 — исторический reference snapshot |
| Поздняя боевая спецификация | 0.5.0-alpha: 16 бойцов, 9 арен, D/R, stamina, Momentum, Overdrive, Perfect Guard, Clash и arena hazards |
| Музыка | Четыре legacy MP3 из 0.4.0 плюс отдельный пакет из шести уникальных MP3 с SHA-256 |
| Звуковые эффекты | Поздний build report указывает 41 WAV PCM16/48 kHz |
| Визуальный слой | Inkbound 0.4.1: четыре hand-inked спрайта, cel-shaded fallback, девять арен и fighting HUD |
| DAK | Native launcher зарегистрирован; до восстановления актуального исходного дерева приложение имеет состояние `needs-build` |

**Старый файл 0.2.0 не выдаётся за объединённый исходник 0.5.0.** В доступной библиотеке есть ранняя реализация и поздние спецификации/отчёты, но полного исходного дерева 0.5.0-alpha нет. Сборка поэтому заблокирована: поздний код нельзя честно реконструировать по changelog-описаниям.

## Канонический состав

- **16 бойцов:** Kaito, Akira, Valkor, Seira, Ren, Mira, Drago, Zero-9, Chronos, Kaguya, Iron Hans, Nyx, Aurelia, Vector-7, Ignis, Oracle.
- **9 арен:** Neon Tokyo, Kyoto Rooftops, Industrial Dock, Floating Temples, Roman Colosseum, Mars Wasteland, Forgotten Volcano, Helios Station, Time Fracture.
- **18 палитровых вариантов:** Day/Night для девяти арен.
- **Режимы:** Arcade/Story, Local Versus, Training, Fighter Gallery.
- **План боя:** до десяти сырых входов упаковываются в восемь тактических ячеек.
- **Команды:** P — Punch, K — Kick, G — Guard, F — одноразовый Fake-Out, D — Dodge, R — Parry.
- **Механики:** stamina, Momentum, Overdrive, timed Perfect Guard, Clash, arena hazards, comeback routes, Wall-Splat и пассивки бойцов.

Точные боевые значения должны оставаться согласованными с roster JSON и Combat Spec. Не придумывать frame data там, где текущая ячеечная модель использует приближение.

## Музыка и SFX

Музыка — часть игрового процесса и контента Potreby, а не системный пакет DAK. Все MP3 остаются в пользовательском пространстве игры, без установки в ядро, системный образ или общий аудиоплеер.

- Legacy-набор 0.4.0: `music_arcade.mp3`, `music_championship.mp3`, `music_tactical.mp3`, `music_arcade_alt.mp3`.
- Дополнительный игровой пакет: шесть уникальных треков с длительностями, параметрами аудио и SHA-256 в `assets/music/music-library.v1.json`.
- Поздний build report: 41 WAV-эффект; эффекты не участвуют в боевой математике.
- Музыка выключена по умолчанию; F2 — переключатель. Исторический host fallback — необязательный `ffplay`.

Legacy-четвёрка и новый шеститрековый пакет не объединяются по имени. Дедупликация выполняется только после сравнения SHA-256 оригинальных файлов.

## Визуальная идентичность

Potreby наследует fighting-game направление: выразительные силуэты бойцов, hand-inked контуры, cel shading, драматические арены, портретные медальоны, health/stamina/Momentum HUD и читаемые боевые эффекты.

Отдельные Pondl-концепты платформера/городского приключения **не** относятся к файтингу и не должны автоматически переноситься в Potreby. Используются только fighting-game материалы.

## DAK integration

Potreby зарегистрирован как отдельное приложение в native desktop catalog:

- ID: `potreby`, категория: `Games`;
- executable target: `projects/potreby/release/bin/potreby` (Windows: `potreby.exe`);
- запуск через QProcess, только по действию пользователя;
- фиксированные аргументы, package-contained executable/working directory, без shell и elevation.

Пока бинарный файл не собран и не установлен в package path, каталог обязан показывать `needs-build`; запуск не имитируется. Текущая интеграция — host/user-space, а не kernel-owned game session. См. [DAK_INTEGRATION.md](DAK_INTEGRATION.md).

## Миграция сохранений

Исторические пути: `$XDG_DATA_HOME/ponble`, `$HOME/.local/share/ponble`, `$HOME/.ponble`, `%APPDATA%/Ponble`.

Целевой путь: `$XDG_DATA_HOME/potreby` или `$HOME/.local/share/potreby` (Windows: `%APPDATA%/Potreby`). Перенос должен быть идемпотентным, не удалять исходные каталоги, не перезаписывать конфликты и сохранять replay/profile данные. Реальный мигратор добавляется с актуальным исходным кодом; launcher manifest сам по себе миграцию не запускает.

## Source/build gate

Для source-level консолидации нужен полный исходный пакет 0.5.0-alpha (CMake, src, data, audio, sprites, tests, schemas) и Windows build kit. До его импорта:
1. 0.2.0 остаётся reference snapshot в Library;
2. поздние функции являются целевым merge baseline, а не кодом, уже слитым в DAK;
3. executable и release не объявляются готовыми;
4. после импорта обновляются namespaces, executable names, replay schemas, profile paths, resource lookup, CI и installer scripts.

Исторические тестовые результаты 0.5.0-alpha не являются результатом тестирования этого DAK integration change.
