# Ветки и версии — DAK

`main` — источник релизного состояния. Изменения boot, kernel, ABI, userspace, graphics и documentation веди в отдельных короткоживущих ветках: `feat/`, `fix/`, `docs/`, `refactor/`, `test/`, `ci/`, `release/`, `hotfix/`. Используй существующую интеграционную ветку только если её назначение документировано; не создавай постоянную `develop` автоматически.

## Правила ветвления
- ABI, boot protocol и format changes получают самостоятельный PR и migration note.
- Kernel changes включают тестовый сценарий/лог загрузки и ограничения среды.
- Разделяй эмуляторные тесты, host-side unit tests и физическое железо.
- Изменения графической сессии не должны блокировать kernel bring-up.

## Версионность
SemVer `vMAJOR.MINOR.PATCH` применяй к релизам и toolchain artifacts. MAJOR — breaking ABI/boot/protocol; MINOR — новая совместимая системная возможность; PATCH — исправление. Для ранней стадии явно обозначай экспериментальную совместимость и поддерживаемые targets.

Каждый тег указывает на проверенный SHA. Релизный пакет сопровождается build configuration, boot evidence, checksums, known limitations и rollback/recovery notes. ABI и disk/image format versioning веди отдельно от номера приложения.