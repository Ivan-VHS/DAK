# System Control Center

**Основное приложение:** OPlague Desktop Workbench — Rust + Slint.

Desktop-интерфейс компилируется в нативное приложение через Cargo/Slint. Он не загружает HTML, не запускает локальный HTTP-сервер и не использует WebView. Страница `control-center/index.html` оставлена только как необязательная справочная карта репозитория.

## Сборка и запуск

Из корня репозитория:

```sh
cargo run -p oplague-desktop
```

Проверки:

```sh
cargo fmt --all -- --check
cargo test --workspace
cargo clippy --workspace --all-targets -- -D warnings
cargo build -p oplague-desktop
python control-center/validate.py
```

В актуальном Rust-приложении уже доступны нативные панели инвентаризации, топологии, UDB, пакетов, задержек, снимков, предупреждений и Omni-Forge. Доступность конкретного провайдера и полнота покрытия отображаются отдельно; отсутствие системного адаптера не заменяется фиктивными данными.

## Необязательный HTML preview

`control-center/index.html` можно открыть напрямую в браузере как обзор структуры репозитория. Он не является приложением и не входит в desktop runtime:

```sh
python -m http.server 8080 --directory control-center
```

## Границы безопасности

- Просмотр инвентаря и пакетов остаётся read-only.
- Управляющие операции с Driver Store не исполняются из каталога или UI-карточек.
- Ограниченный Windows install/update path остаётся отдельным проверяемым механизмом с подтверждением оператора, а не полномочием общей навигационной панели.
- Наличие элемента в каталоге не доказывает production-readiness; статус остаётся отдельным полем `catalog.json`.
