# Качество и доказуемая готовность — DAK

## Что измерять раздельно
Boot; CPU init; physical memory; virtual memory; interrupts; scheduler; syscalls; ELF loading; VFS; processes; driver ABI; graphics/compositor; desktop shell. Статус одной подсистемы не распространяется на остальные.

## Evidence
Сохраняй commit SHA, target triple, toolchain, эмулятор/оборудование, build flags, boot log, test output и hash образа. Скриншот оболочки — UI evidence, а не kernel evidence.

## Шкала 0–100
Пять областей по 20 баллов: архитектура/контракты; ядро и userspace implementation; tests/boot evidence; документация и operator UX; versioning/release artifacts. Каждый балл требует подтверждения в конкретном слое и target.

## Ступени
Заявлено → специфицировано → реализовано → host-tested → boot-tested → CI-tested на SHA → подтверждено release image на заявленной платформе.

## Gate 100%
100% разрешено только для явно ограниченного profile/target и после прохождения всех применимых критериев. Не называй DAK завершённой операционной системой из-за успешного boot или работающего web desktop. Непроверенные subsystems перечисляй отдельно; hardware-only claims без hardware evidence запрещены.