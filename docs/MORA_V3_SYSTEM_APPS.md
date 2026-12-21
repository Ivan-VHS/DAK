# Mora v3 · системные приложения DAK

Этот пакет адаптирует десять экранов из концепта Mora v3 к существующей архитектуре DAK. Он подключён к нативному Qt-лаунчеру и к браузерной reference-shell Mora; это host/user-space приложения, а не новые kernel services.

## Экраны концепта и реализация

| Экран концепта | Компонент DAK | Реализация |
|---|---|---|
| Duck Store | DAK Store / Mora Commons | Фильтруемый каталог встроенных приложений и запуск доступных панелей. Установка внешних пакетов пока закрыта до появления подписанного package manager. |
| Reaper Terminal | Reaper Terminal | Нативная консоль со встроенными командами help, version, apps, status, system, storage, date, clear. Произвольные shell-команды и выполнение Reaper-кода не подключены. |
| Workspaces | Workspaces | Локальные профили «Работа», «Студия», «Игры», «Фокус». Сохраняют выбор контекста; не являются kernel-owned virtual desktops. |
| Control | Control Center / Control | Быстрые переходы к настройкам, монитору, терминалу, рабочим профилям, проводнику и галерее. |
| Expedition | DakFileWorkbench | Переиспользует существующий нативный файловый Workbench, не создаёт второй файловый менеджер. Browser preview только перечисляет файлы выбранной папки. |
| Mora Monitor | Sestem / System Monitor | Read-only загрузка host CPU, физической памяти и системного тома там, где ОС предоставляет соответствующий API. GPU/NPU остаётся отдельным аппаратным адаптером. |
| Kavun | Kavun Gallery | Нативные миниатюры локально выбранных изображений и открытие оригинала системным просмотрщиком; browser preview показывает выбранные локальные изображения через object URLs. |
| VHS Planet Studio | VHS Planet Studio | Локальная медиатека; native host передаёт файл системному плееру, browser preview воспроизводит через HTML audio/video. Нативный DSP/audio routing не имитируется. |
| Duck Cloud | DAK Cloud | Версионированный JSON export/import ограниченного набора настроек с проверкой схемы и подтверждением при восстановлении. Это локальный backup bridge, не облачная синхронизация. |
| Settings | DAK Settings / SetupUP | Сохранение масштаба UI, плотности и reduced-motion; палитра DAK фиксирована. |

## Границы доступа и данных

- Новые browser-панели не имеют доступа к произвольной файловой системе. Операции с файлами начинаются только после явного выбора пользователя.
- Kavun и VHS Planet работают с выбранными локальными файлами. Оригиналы не отправляются в сеть.
- Expedition в browser reference-shell перечисляет только метаданные выбранных файлов; полный файловый Workbench запускается в нативной Qt-оболочке.
- Reaper Terminal не вызывает QProcess, system(), shell или произвольные программы. Это встроенная диагностическая консоль до подключения настоящего Reaper runtime.
- Mora Monitor считывает только доступные host counters: Windows GetSystemTimes / GlobalMemoryStatusEx, Linux /proc/stat /proc/meminfo, плюс QStorageInfo. Недоступные значения отображаются как отсутствующие. Это не мониторинг состояния ядра DAK.
- Workspaces сохраняет активный пользовательский профиль; переключение compositor-level desktop sessions ещё не реализовано.
- DAK Cloud экспортирует только allowlisted preferences: appearance/, rhythm/, gaming/, workspace/, ui/. Импорт проверяет размер, schema, профиль, типы и ключи; пользователь подтверждает запись. Документы, заметки, пароли и файлы приложений не экспортируются.
- Удалённый аккаунт DAK Cloud, сервер синхронизации, подпись backup-файлов и package repository отсутствуют.
- Системная идентичность остаётся чёрно-белой с жёлтым акцентом. Пользовательские тематические палитры не добавляются.

## Проверки

Browser contract checks:

    npm test

Native build and CTest:

    cmake -S desktop-native -B build/mora-v3 -DCMAKE_BUILD_TYPE=Release
    cmake --build build/mora-v3 --target duckos-desktop duckos-desktop-catalog-tests --parallel
    ctest --test-dir build/mora-v3 --output-on-failure

Native CI must build the Qt desktop on supported Windows/Linux runners. A manifest entry or visible panel is not by itself evidence of kernel integration or verified hardware support.
