# DAK Universal Loader

Единый загрузчик пакетов **DAK** и **DAK Anthem** для Windows, macOS, Linux и Android/Termux. Код: Reaper (`.rpr` flow spec), Python 3.10+, C11 host probe, POSIX shell и PowerShell.

> Это инструмент получения и проверки пакетов, не универсальный установщик/прошивальщик. Он не модифицирует устройство. Реальная установка возможна только после добавления проверенного профиля конкретной модели и отдельного аудированного backend.

## Структура

- `rpr/mobile_os_launch_core.rpr` — Reaper flow-first спецификация.
- `scripts/dak_loader.py` — основной кроссплатформенный CLI, stdlib only.
- `scripts/validate_launch_bundle.py` — автономная офлайн-проверка.
- `native/dak_host_probe.c` — переносимый C11 host descriptor без серийных номеров.
- `platform/Install-Dak.ps1`, `scripts/dak-loader` — оболочки Windows/POSIX.
- `schemas/` — контракты манифеста и матрицы совместимости.
- `config/target_matrix.example.json` — только демонстрационный download-only профиль.
- `.github/workflows/launch-pipeline-verify.yml` — CI-проверка.
- `tests/` — негативные и позитивные тесты.

## Скачивание

```sh
python3 scripts/dak_loader.py info
python3 scripts/dak_loader.py download --product DAK --manifest-url https://RELEASE_HOST/DAK/launch_bundle.json --output ./downloads --allow-unsigned-dev
python3 scripts/dak_loader.py download --product DAK_ANTHEM --manifest-url https://RELEASE_HOST/DAK-ANTHEM/launch_bundle.json --output ./downloads --allow-unsigned-dev
```

Флаг `--allow-unsigned-dev` разрешает только явно помеченные `UNSIGNED_DEV_ONLY` dev-пакеты. Пакеты `SIGNATURE_REQUIRED` блокируются, потому что production trust policy в этой версии ещё не подключена.

## Offline validate и dry-run

```sh
python3 scripts/validate_launch_bundle.py --manifest ./downloads/DAK/VERSION/launch_bundle.json --root ./downloads/DAK/VERSION --allow-unsigned-dev
python3 scripts/dak_loader.py plan --manifest ./downloads/DAK/VERSION/launch_bundle.json --root ./downloads/DAK/VERSION --matrix config/target_matrix.example.json --target-id download-only-host --mode dry_run --report ./downloads/DAK/VERSION/launch_report.json
```

## Проверка проекта

```sh
python3 -m unittest discover -s tests -v
python3 scripts/dak_loader.py info
cc -std=c11 -Wall -Wextra -Werror -pedantic native/dak_host_probe.c -o dak-host-probe
./dak-host-probe
```

См. [руководство по безопасности и восстановлению](docs/LAUNCH_SAFETY_AND_RECOVERY.md).