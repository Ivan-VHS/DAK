# Arcade DX — три игры для DAK

Пакет содержит три законченные однокнопочные аркады с общим пиксельным ядром 320×240:

| ID | Игра | Основной цикл |
|---|---|---|
| `01` | Pendulum Latch DX | маятник с инерцией, магнитный тормоз с перегревом, обычное и JUST-окно, реверс LoopB |
| `12` | Phase Shift DX | слои Solid/Echo, резонансный щит, FEVER-boost, инверсия слоя в LoopB |
| `22` | Pulse Vault DX | ритм-затвор, каскад ригелей, антиспам-клин и шестишаговый Master Lock в LoopB |

## Распаковка исходников

В этой поставке managed-исходники хранятся в трёх компактных tar.gz bundles. Из корня репозитория:

```sh
tar -xzf 'C#/ArcadeDX.Base.tar.gz' -C .
tar -xzf 'C#/ArcadeDX.Games.tar.gz' -C .
tar -xzf 'C#/ArcadeDX.Hosts.tar.gz' -C .
```

После распаковки появятся проекты `Arcade.DX`, `Arcade.Host`, `Arcade.Host.WinForms` и `Arcade.Tests`.

## Состав

- `Arcade.DX` — общий контракт, ограниченный pixel buffer, bitmap-шрифт 5×7, цикл LoopA → Fever → LoopB и три игровые симуляции.
- `Arcade.Host.WinForms` — Windows-хост с настоящими key-down/key-up событиями и nearest-neighbor масштабированием.
- `Arcade.Host` — кроссплатформенный terminal host и headless PPM renderer.
- `Arcade.Tests` — regression runner без тестовых NuGet-пакетов.
- Все проекты multi-target `net8.0`, `net9.0`, `net10.0`; сторонние NuGet-пакеты не нужны.

.NET 8 и .NET 9 завершили поддержку 10 ноября 2026 года. Для нового развёртывания используйте .NET 10; цели 8/9 сохранены по требованию для сборки и проверки совместимости. Источник: [Microsoft .NET lifecycle](https://learn.microsoft.com/lifecycle/products/microsoft-net-and-net-core).

## Сборка и тесты

После распаковки, из корня репозитория:

```sh
dotnet build 'C#/Arcade.DX/Arcade.DX.csproj' -c Release -p:TargetFrameworks=net10.0
dotnet run --project 'C#/Arcade.Tests/Arcade.Tests.csproj' -c Release -f net10.0 -p:TargetFrameworks=net10.0
dotnet build 'C#/Arcade.Host/Arcade.Host.csproj' -c Release -f net10.0 -p:TargetFrameworks=net10.0
dotnet run --project 'C#/Arcade.Host/Arcade.Host.csproj' -c Release -f net10.0 -p:TargetFrameworks=net10.0 -- --game 22 --frames 900 --tap-interval 34 --out pulse-vault.ppm
```

Windows GUI:

```powershell
dotnet build 'C#/Arcade.Host.WinForms/Arcade.Host.WinForms.csproj' -c Release -f net10.0-windows -p:TargetFrameworks=net10.0-windows
dotnet run --project 'C#/Arcade.Host.WinForms/Arcade.Host.WinForms.csproj' -f net10.0-windows -p:TargetFrameworks=net10.0-windows -- --game 01
```

Клавиши: `Space` — нажатие/удержание, `1` — Pendulum, `2` — Phase Shift, `3` — Pulse Vault, `Esc` — выход. В terminal host удержание определяется polling-таймаутом и зависит от терминала; WinForms передаёт key-down/key-up точно.

## URI и сохранения

URI: `duck-arcade://game/01`, `duck-arcade://game/12`, `duck-arcade://game/22`. Windows registration пример:

```powershell
$exe = 'C:\Duck\ArcadeDX\Arcade.Host.WinForms.exe'
New-Item -Path 'HKCU:\Software\Classes\duck-arcade\shell\open\command' -Force | Out-Null
New-Item -Path 'HKCU:\Software\Classes\duck-arcade' -Force | Out-Null
Set-ItemProperty -Path 'HKCU:\Software\Classes\duck-arcade' -Name '(Default)' -Value 'URL:Duck Arcade DX'
Set-ItemProperty -Path 'HKCU:\Software\Classes\duck-arcade' -Name 'URL Protocol' -Value ''
Set-ItemProperty -Path 'HKCU:\Software\Classes\duck-arcade\shell\open\command' -Name '(Default)' -Value "`"$exe`" `"%1`""
```

Лучшие результаты: `%APPDATA%/Duck/ArcadeDX/saves.json`, JSON schema 1, максимум 32 KiB, запись через временный файл и атомарную замену. Linux terminal host можно зарегистрировать в `~/.local/share/applications/duck-arcade.desktop` с `MimeType=x-scheme-handler/duck-arcade;` и `Terminal=true`, затем обновить `update-desktop-database` и `xdg-mime`. На macOS интерактивный terminal host запускается через Terminal; отдельный LaunchServices GUI wrapper в этой версии не заявлен.

## Граница интеграции Duck

C#-проекты — external-host package для стандартного .NET runtime. Текущий language profile DAK не регистрирует CLR/.NET как исполняемую среду Duck. Пакет **не заявляется как запускаемый внутри Duck OS** и не добавляется как preinstalled/native game до квалификации runtime adapter, sandbox/capability policy и реальных input/render/lifecycle providers.

Native seam реализован на C17:

- `include/dak/game/arcade_bridge.h`
- `src/arcade_bridge.c`
- `dak_arcade_frame_copy()` проверяет ABI, формат, размерности, stride и capacity;
- `dak_arcade_frame_digest()` рассчитывает стабильный digest без row padding.

ABI caller-owned, ARGB8888, ограничен 1280×720 и 4 MiB. Мост не выделяет память и не обращается к GPU/устройствам; CLR запуск, input routing и compositor presentation остаются отдельными адаптерами.
