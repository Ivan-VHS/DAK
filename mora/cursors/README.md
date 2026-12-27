# DAK Signal cursor pack

A 16-role system cursor theme for Mora / DAK, aligned with Signal Modern: graphite black, white and DAK yellow.

1. Default / Указатель
2. Help / Помощь
3. Working / Работа в фоне (animated)
4. Busy / Занят (animated)
5. Precision / Точный выбор
6. Text / Текст
7. Handwriting / Рукопись
8. Unavailable / Недоступно
9. Resize vertical / Высота
10. Resize horizontal / Ширина
11. Resize diagonal 1
12. Resize diagonal 2
13. Move / Перемещение
14. Alt select / Альтернативный выбор
15. Link select / Ссылка
16. Special / Особый

Build with Python 3.10+, Pillow and CairoSVG:

    python -m pip install -r requirements-build.txt
    python tools/build_theme.py --preview
    python tools/test_theme.py

Outputs: SVG masters, multi-size Windows CUR files, two animated ANI states, Linux Xcursor aliases and a preview.

Linux:
    bash install-linux.sh
    bash install-linux.sh --apply
    bash install-linux.sh --uninstall

Windows PowerShell:
    .\install-windows.ps1
    .\install-windows.ps1 -Apply
    .\install-windows.ps1 -Uninstall

Installing copies assets only. Changing the current user's pointer scheme requires the explicit apply switch and saves a rollback snapshot. No admin rights or system-file replacement required.

Mora is currently a host-native Qt desktop companion, not a DAK kernel compositor. The theme is applied through supported host cursor settings and does not claim universal control over every Wayland surface.

## Visual concept — DAK Signal v2

![DAK Signal v2 — 16-role cursor system concept](concept/DAK-Signal-v2-concept.svg)

The vector poster is the design reference for the Mora cursor settings surface and the full 16-role family. It is included in the installed Mora cursor asset directory as a visual specification; the live cursor binaries remain generated from the SVG role masters under `source/`.
