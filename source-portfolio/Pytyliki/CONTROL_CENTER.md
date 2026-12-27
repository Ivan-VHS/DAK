# Pytyliki — Native Control Center

**Основная точка входа:** Pytyliki Workbench → **Вид и навигация → Открыть нативный Control Center**.

Control Center теперь открывается как отдельное нативное окно Tk/ttk внутри Workbench. Оно загружает каталог проекта из `control-center/catalog.json`, поддерживает поиск, фильтрацию по слоям, карточку компонента и открытие локальных файлов/каталогов, когда найдена исходная копия репозитория. В portable-сборке без checkout локальное открытие отключено, остаётся GitHub-навигация. Для локального открытия сначала применяется C11-политика относительных путей, затем Python-представление разрешает путь и проверяет, что конечный объект остаётся внутри корня репозитория.

## Запуск

Из корня репозитория:

```powershell
python desktop/pytyliki_desktop.py
```

Откройте **Вид и навигация → Открыть нативный Control Center**.

Сборка native CLI и теста политики путей:

```powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --target pytyliki-workbench-cli pytyliki-project-path-policy-tests
ctest --test-dir build -C Release -R native-project-path-policy-v1 --output-on-failure
```

## Проверка каталога

```powershell
python control-center/validate.py
```

## Браузерный preview

HTML/CSS/JavaScript сохранены только как необязательный публичный preview. Они больше не являются обязательной desktop-средой:

```powershell
python -m http.server 8080 --directory control-center
```

Откройте `http://127.0.0.1:8080`.

## Границы безопасности

- Каталог определяет только репозиторные пути и информационные ссылки.
- Путь проверяется нативной C11-политикой до открытия.
- После проверки приложение разрешает путь относительно корня репозитория и отклоняет symlink/realpath, выходящий за его пределы.
- Открытие файла использует системный обработчик и не запускает shell-команду.
- Контроллер не меняет частоты, напряжения, прошивку, драйверы или устройства.
- HTML preview не считается реализацией нативного приложения.

Наличие элемента в каталоге не доказывает его production-readiness; статус остаётся отдельным полем исходного `catalog.json`.
