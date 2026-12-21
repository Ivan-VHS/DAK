# Native desktop qualification

Этот документ описывает доказательства, необходимые перед заявлениями, что настольное приложение действительно запускается, корректно обрабатывает DPI и выдерживает перенос между мониторами.

## Граница тестирования

Квалификация запускает фактический исполняемый файл приложения, находит его видимое top-level окно Windows в дереве процессов (это важно для PyInstaller one-file), сопоставляет заголовок с ожидаемым главным окном, проверяет ответ окна на WM_NULL, считывает DPI awareness context конкретного HWND и перемещает само окно между доступными дисплеями.

Нативная оболочка MORA в DAK — хостовое Qt-приложение. Этот тест не загружает экспериментальное ядро DAK и не доказывает наличие в ядре полной графической сессии, оконного менеджера или пользовательского ABI. Запуск приложений под хостовой Windows и их запуск внутри будущей пользовательской среды DAK — разные уровни квалификации.

## Проверки

- Видимое top-level окно принадлежит запущенному процессу или его потомку, а заголовок совпадает с заданным главным окном приложения.
- Размер окна достаточен для рабочего интерфейса, а его геометрия читается через Win32.
- Окно отвечает на WM_NULL в пределах заданного тайм-аута.
- Окно имеет Per-Monitor-V2 awareness, а не только system-DPI awareness.
- Windows сообщает как минимум один активный дисплей.
- Если подключено два или более дисплея, окно восстанавливается и перемещается на каждый из них; после переноса повторно считываются монитор и DPI-контекст.
- Завершение выполняется через WM_CLOSE; принудительное завершение фиксируется отдельно и применяется только как ограниченная очистка.

Hosted runner с одним дисплеем возвращает multiMonitor: SKIP и mixedDpi: SKIP. Это не доказательство поддержки нескольких мониторов. На нескольких дисплеях проверяется фактический GetDpiForWindow после каждого переноса: mixedDpi получает PASS только когда наблюдаются как минимум два разных DPI. Для этого нужен Windows runner или виртуальная машина с двумя или более активными дисплеями, настроенными на разные масштабы, например 100%, 150% и 200%.

## Локальный запуск для DAK

После установки Qt 6 и Visual Studio C++ workload выполните из корня репозитория:

    cmake -S desktop-native -B build/desktop-native -A x64 -DBUILD_TESTING=ON
    cmake --build build/desktop-native --config Release --parallel
    ctest --test-dir build/desktop-native -C Release --output-on-failure
    windeployqt --release --compiler-runtime build/desktop-native/Release/duckos-desktop.exe

Затем запустите проверку настоящего окна:

    pwsh -NoProfile -File tools/desktop-qa/Invoke-WindowQualification.ps1 -FilePath (Resolve-Path 'build/desktop-native/Release/duckos-desktop.exe').Path -ArgumentList @('--root', (Resolve-Path '.').Path) -WorkingDirectory (Resolve-Path '.').Path

Для специализированной лаборатории добавьте -RequireMultipleMonitors, чтобы один дисплей приводил к ошибке, и -RequireMixedDpi, чтобы требовать два различных значения DPI. Параметр -AllowNonPerMonitorV2 предназначен только для диагностики; release qualification не должен его использовать.

## Технологии по репозиториям

| Репозиторий | Реальная desktop-поверхность | Квалификация |
|---|---|---|
| DAK | Qt 6 Widgets / MORA host desktop | HWND, PMv2, Qt runtime, доступные переходы между мониторами |
| VentuSample | Qt 6 Widgets workstation | HWND, PMv2, доступные переходы между мониторами |
| MEMENTO | Qt 6 Widgets workbench | HWND, PMv2, доступные переходы между мониторами |
| Reaper | Tk desktop IDE | Реальное окно Studio и DPI-контекст Tk |
| Pytyliki | Tk workbench | Реальное окно Workbench и DPI-контекст Tk |
| OPlague | Slint desktop | Встроенный Windows PMv2 manifest и реальное окно Slint |
| Kaskad | Native Win32 workbench | Реальный HWND и PMv2 awareness |
| Ynifed | Tk decision workbench | Реальное окно Workbench и DPI-контекст Tk |
| SAM | CLI / automation control plane | Desktop-окна нет; window-тест неприменим |

Qt применяется в DAK, VentuSample и MEMENTO, где Qt уже является основой интерфейса. Остальные приложения сохраняют свою реальную технологию: Tk, Slint или Win32. Добавлять Qt в CLI, низкоуровневые библиотеки и приложения с другой зрелой UI-основой без архитектурной причины не нужно.

## CI и достоверность

Окружение CI собирает настоящий desktop target и запускает его отдельным процессом. Offscreen Qt smoke test полезен для проверки инициализации, но не заменяет проверку видимого HWND. Успешная сборка сама по себе также не доказывает корректную DPI-обработку.

Hosted runner с одним дисплеем может подтвердить PMv2 и запуск настоящего окна, но multi-monitor в таком случае честно остаётся SKIP. Для release gate, требующего multi-monitor PASS, нужен self-hosted Windows runner с двумя и более активными мониторами и разными масштабами.

Тестирование host-приложений Windows не является тестированием GUI внутри загрузившегося ядра DAK. Для последнего нужен отдельный bootable DAK image, реальная графическая подсистема и VM/hardware тестовый стенд.