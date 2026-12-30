# Noi 1.5.2 — запуск в Linux

Архив 1.5.2 содержит исходники и рецепты сборки. Готовый автономный Linux-бинарник в этот source archive не вложен.

## Установка зависимостей и запуск

Debian / Ubuntu:

```bash
sudo apt install python3 python3-venv python3-tk ffmpeg cmake g++ xvfb
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -e .
python -m noi
```

FFplay обеспечивает декодирование, видеовывод, звук и A/V synchronization. MPV не требуется. Для встроенной видеоповерхности нужен поддерживаемый X11/XWayland/SDL-сеанс; для звука — рабочий аудиодрайвер.

## Проверки

```bash
python scripts/verify_release_artifacts.py
python -m noi --version
python -m noi --self-check
python -m noi --verify-ui-contract
python -m noi --release-check
python -m pytest -q
```

Проверка GUI в headless CI:

```bash
xvfb-run -a env PYTHONPATH=src python scripts/verify_gui.py
```

## Нативное C++20-ядро

```bash
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
```
