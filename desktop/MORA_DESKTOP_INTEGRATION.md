# Mora HTML Desktop — интеграция актуальных PR

Снимок исходников: **2026-12-11**. Целевой интерфейс: `desktop/index.html` (браузерный preview), визуальное направление — полноэкранный Warm Glass с чёрной базой, тёплым светлым текстом и жёлтым системным акцентом.

## Какие изменения сведены

- DAK #537 — полноэкранная Mora-оболочка Warm Glass для HTML preview. Ветка была draft; изменения включены в эту интеграционную ветку, а не объявлены слитыми.
- DAK #543 — Start, dock/taskbar, menu/tray, quick settings, snap/window surfaces, notifications, accessibility, маршруты приложений и workbench allowlist policy.
- DAK #544 — Reaper-owned session policy, DPI-aware accessible hit targets и подтверждения для привилегированных действий.
- DAK #545 — responsive grid policy, keyboard focus и увеличенные hit areas.
- DAK #532 — семантическая палитра Brutal Board для Qt-native desktop. Она остаётся отдельным нативным host-профилем; HTML preview сохраняет Warm Glass, чтобы не смешивать разные renderer targets.
- Reaper #795, #798, #793, #794, #790, #796 — общий application-shell catalog, визуальные минимумы, app-shell profiles и interaction sizing.
- Pytyliki #548, #551–554; OPlague #413, #416, #418–421; VentuSample #381, #385, #387–390; Kaskad #383 — соответствующие рабочие поверхности и профили экосистемы.

## Каталог Mora

Каталог построен по исходному `mora/experience_shell.rpr` в активной ветке DAK #543:
- **33** ID встроенных приложений;
- **5** нативных служб;
- **5** workbench-маршрутов экосистемы.

Описание PR #543 говорит о 32 встроенных приложениях, но функция `app_known()` содержит 33 различных ID. HTML-каталог следует машинному списку исходника.

## Граница возможностей preview

- Встроенные приложения открываются как панели/маршруты Mora, а не как реальные процессы.
- Workbench-передача требует allowlist и подтверждения нативного хоста; HTML ничего не запускает.
- Системные службы показываются как preview/read-only. Доступ к драйверам, устройствам, аудиомаршрутам, прошивкам и ядру не выполняется.
- Переключатели быстрого доступа и виртуальные рабочие столы изменяют только локальный интерфейс страницы.
- Файловый просмотр использует только папку, которую пользователь сам выбирает в браузере.

## Проверка

Файл подключает отдельные `mora-catalog.css` и `mora-catalog.js`. Интеграция не является подтверждением нативной Windows/Qt квалификации; полный CI и host tests должны проходить в соответствующих PR/CI workflow.


## Unified visual system update — 2026-12-22

The native Qt host and browser reference now consume the same Mora visual contract. `mora/theme.json` is the palette source; `desktop-native/src/mora_theme.hpp` resolves `mora-native.qss` locally for Qt 6 Widgets, and `desktop/index.html` loads `design-system/mora/mora-system.css` after the reference styles. The QML theme mirrors the same semantic roles. Each product adapter preserves the application's existing palette and information architecture while inheriting shell chrome, spacing, typography, geometry, focus treatment, material depth and accessibility policy. The adapter status remains implementation-in-progress until the native and browser CI suites pass.
