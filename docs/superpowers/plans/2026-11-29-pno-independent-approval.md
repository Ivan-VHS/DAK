# ПНО: независимое одобрение во всех репозиториях — план внедрения

**Цель:** внедрить единый протокол независимого одобрения с доменными правилами, проверяемой аттестацией, точной привязкой к commit SHA и fail-closed auto-merge.

**Архитектура:** общий Node.js evaluator без внешних зависимостей; проектная JSON-политика и Schema; workflow, который исполняет evaluator из base revision; отдельные адаптации auto-merge. GitHub Rulesets остаются административным уровнем.

**Репозитории:** Pytyliki, Reaper, OPlague, VentuSample, DAK, Kaskad.

## Решения и ограничения

- Автоматический PASS не равен экспертному одобрению.
- Обычные изменения: один независимый reviewer; high-assurance: два reviewer и хотя бы одна независимая проверка со статусом passed.
- Review привязывается к текущему head SHA; самоодобрение, авторы коммитов, bot accounts, старые approvals и позднейшие dismissals не засчитываются.
- Evaluator и policy берутся из base SHA, а не из проверяемого PR, чтобы изменение PR не могло подменить собственный контролёр.
- Kaskad сохраняет научный реестр без автоматического повышения статусов.
- GitHub Rulesets читаются через подключение, но не изменяются им; пустые rulesets и bypass mode always требуют отдельной админской настройки.

## Файлы на репозиторий

- `.github/scripts/pno-independent-review.mjs`
- `.github/scripts/pno-independent-review.test.mjs`
- `.github/workflows/independent-review-gate.yml`
- `independent-review-policy.v1.json`
- `schemas/independent-review-policy.v1.schema.json`
- `docs/INDEPENDENT_APPROVAL_PROTOCOL.md`
- ссылка из `CONTRIBUTING.md`
- проверка ПНО перед auto-merge там, где он автоматизирован.

## Проверки

- TDD evaluator: attestation, конфликт интересов, self-approval, commit author, stale SHA, latest review, высокоуверенный путь, policy validation.
- Node.js syntax + `node --test`.
- JSON parse / schema consistency.
- Workflow YAML structure.
- PR CI on each repository.
- Independent reviewer approval before merge; no direct main push and no automatic merge of this rollout.

## Выходные критерии

Изменения созданы отдельными ветками и PR; CI зелёный; reviewer подтверждает изменения независимо; правила main содержат обязательные PNO/CI checks, dismiss stale approvals и запрет прямого push. До выполнения административного последнего пункта статус остаётся PARTIALLY_ENFORCED.
