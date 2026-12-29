# Инструменты разработчика Potreby

Все проверки запускаются из корня репозитория. Инструменты рассчитаны на
Python 3.12+ и стандартную библиотеку; нативная сборка использует CMake,
C++20, X11 и libpng.

## Перед сборкой

```sh
python -m compileall -q tools tests/test_release_contracts.py
python tools/release_preflight.py --self-test
python tools/install_transaction.py --self-test
python tools/validate_ecosystem.py --self-test
python tools/validate_data.py
python tools/validate_assets.py \
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \
  --audio-manifest Manifests/audio-source-library.v1.json \
  --layer-manifest Manifests/presentation-layers.v1.json \
  --moveset Manifests/default-moveset.v1.json \
  --asset-root .
python tools/validate_ecosystem.py
python -m unittest discover -s tests -p "test_release_contracts.py" -v
```

`validate_ecosystem.py` сверяет матрицу в
`Manifests/ecosystem-calibration.v1.json` с локальными Potreby/DAK контрактами.
Для проверки внешних checkout-ов в CI используется:

```sh
python tools/validate_ecosystem.py --sources-root peers --report calibration.json
```

Каждый каталог `peers/<repository>` должен быть отдельным Git checkout
ровно на SHA из калибровочной матрицы. Файлы чужих runtime не копируются
в Potreby.

## Нативная сборка и пакет

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
cmake --install build --prefix /tmp/potreby-stage
cmake --build build --config Release --target package
```

После установки и создания CPack-архива:

```sh
python tools/release_preflight.py \
  --binary build/bin/potreby \
  --package build/Potreby-0.4.0-Linux-x86_64.tar.gz \
  --install-root /tmp/potreby-stage \
  --output-dir dist \
  --source-ref local \
  --source-commit unknown
```

Preflight сверяет версии в трёх источниках, CLI self-tests, staging tree,
архивные пути, README, лицензию и SHA-256 бинарника. Он создаёт
`RELEASE-MANIFEST.json` и `SHA256SUMS`. Не публикуй архив, если проверка
не прошла.

## Границы продукта

Reaper остаётся каноническим runtime симуляции с частотой 60 Гц.
Potreby не содержит audio production/DSP модулей: это зона VentuSample.
DAK launch, privileged access, online PvP, rollback и неподтверждённая
анимация не считаются готовыми возможностями только из-за наличия схем
или исходных файлов.
