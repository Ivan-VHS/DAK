# Дополнительные материалы — DAK

## Основные источники

- [README.md](../../README.md)
- [ARCHITECTURE.md](../../ARCHITECTURE.md)
- [GETTING_STARTED.md](../../GETTING_STARTED.md)
- [CONTRIBUTING.md](../../CONTRIBUTING.md)
- [CHANGELOG.md](../../CHANGELOG.md)
- [SECURITY.md](../../SECURITY.md)
- [AGENTS.md](../../AGENTS.md)

## Необходимый набор
- Boot-flow diagrams и serial/debug output для каждой поддерживаемой конфигурации.
- ABI register/stack convention reference и тестовые вызовы системных служб.
- ELF fixtures: корректные, повреждённые, relocatable и unsupported variants.
- Memory map, page size, alignment и allocator test cases.
- Driver ABI/PCI/interrupt reference с матрицей реально поддержанных устройств.
- Emulator setup, kernel debugging, symbol/map files и crash triage.
- MORA UI/component references отдельно от kernel contracts.
- Roadmap по стадиям с чёткими критериями exit.

Каждый аппаратный capability statement должен ссылаться на конкретный target и воспроизводимый результат.