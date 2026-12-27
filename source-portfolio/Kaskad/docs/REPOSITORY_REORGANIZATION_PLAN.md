# План реорганизации дерева — Kaskad

**Базовый профиль:** [REPOSITORY_STRUCTURE_PROFILE.md](REPOSITORY_STRUCTURE_PROFILE.md).  
**Основной контур:** математический исследовательский корпус K3, exact reference implementation и traceable computational evidence.

## Сохраняемые канонические области

- `docs/01-foundations/` — определения, допущения и нотация.
- `docs/02-core-theory/` — каноническая теория и семантика.
- `docs/03-proofs-and-theorems/` — claims, зависимости, доказательства и статусы.
- `docs/04-algebra-and-topology/` — algebraic/topological development.
- `docs/05-classical-crosswalk/`, `06-open-problems/`, `07-applied-models/`, `08-computational-evidence/` — сопоставления, открытые проблемы, bounded applications и implementation evidence.
- `src/kaskad_k3/`, `tests/vectors/`, `schemas/`, `formal/` и CITATION metadata — вычислительный слой, тестовые векторы, форматы, существующие checker sources и provenance.

## Приоритетные действия

1. Считать тематические каталоги docs/01–08 единственными каноническими точками входа.
2. При перемещении главы обновлять docs/INDEX.md, тематические README, external links и link-check workflows.
3. Поддерживать различия между определением, гипотезой, теоремой, конечной проверкой, численным экспериментом и прикладной моделью.
4. Связывать каждый вычислительный результат с фиксированным input vector, версией алгоритма и воспроизводимой командой.
5. Не добавлять formal proof files, пока не определены actual proof assistant, checker version и build/check command.

## Что не делать

Не создавать параллельные ненумерованные каталоги foundations/theory/proofs; не перемещать каноническую теорию ради сокращения дерева; не выдавать finite verification или тесты за универсальное математическое доказательство.

## Критерий завершения

Навигация ведёт к одному источнику истины, вычисления воспроизводимы, а статус каждого математического утверждения и его evidence type видны читателю.