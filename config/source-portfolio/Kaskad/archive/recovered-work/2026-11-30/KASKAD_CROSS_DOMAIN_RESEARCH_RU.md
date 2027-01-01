# Kaskad — исследовательское досье и план публикаций

**Версия:** 1.0.0-draft  
**Дата:** 28.11.2026  
**Назначение:** подготовка публикаций и экспериментов; не является отчётом о завершённой реализации.

## Карта подготовленных публикационных материалов

1. `K3_BASE1000_NOTATION_EN.md` — основная статья-спецификация о формальной записи и канонизации.
2. `PAPER_II_COMPILER_INTEGRATION_DRAFT_EN.md` — статья о маршруте K3 literal → exact constant → typed IR → обычный машинный integer в связке Reaper × Pytyliki.
3. `PAPER_III_CROSS_DOMAIN_STUDY_PROTOCOL_EN.md` — протокол воспроизводимого исследования по всем пяти проверенным репозиториям.

Все три материала — drafts/protocols. Они не содержат фиктивных результатов внедрения, измерений или пользовательских экспериментов.

## 1. Корректная исследовательская позиция

Kaskad следует позиционировать не как «открытие новой системы счисления», а как формальную инженерную спецификацию группированной целочисленной записи с основанием 1000, согласованную между компилятором, инструментами процессорного анализа, ОС, телеметрией и офлайн-медиапроцессингом.

Позиционная запись с основанием `b`, уникальность разложения и арифметика через остатки — известная математика. Публикационный вклад Kaskad может состоять в следующем:

1. точная текстовая грамматика `K3` с правилом одного неявного младшего нулевого блока при terminal `k`;
2. единственная каноническая форма и проверяемые инварианты преобразования;
3. типо-ориентированный путь `literal → exact constant → range check → target integer`;
4. межъязыковой conformance corpus для нескольких репозиториев;
5. ограничения безопасности и domain-specific профили, не позволяющие использовать нотацию там, где она неуместна.

Утверждения о превосходстве по производительности, удобству или ошибкоустойчивости должны быть проверены экспериментально, а не выводиться из компактности строки.

## 2. Публикация I — основная математическая спецификация

**Рабочее название:** «K3: каноническая группированная запись целых чисел с основанием 1000»  
**Рекомендуемый формат:** короткая техническая статья / systems note / language design paper.

### Аннотация

Предлагается K3 — текстовая запись знаковых целых чисел, основанная на конечных группах по основанию 1000. Определяются функция значения, грамматика, правило завершающего `k`, канонизация, арифметика вектора групп и свойства обратимости. Доказывается существование и единственность нормальной формы через евклидово деление. Отдельно фиксируются границы между текстовой записью, целевыми машинными типами и ABI. Основание 1000 и позиционная арифметика не претендуют на математическую новизну; вклад статьи — в точный формат и его проверяемый инженерный контракт.

### Основной тезис

Для каждого `N∈ℤ` существует единственная каноническая строка K3, а `parse(format(N))=N`. Строка `50k0k` имеет группы `[50,0,0]` и значение `50 000 000`.

### Структура статьи

1. Мотивация и границы применимости.
2. Формальная семантика `B=1000`.
3. Грамматика и terminal-`k` convention.
4. Каноническая форма и normalizing profile.
5. Доказательства существования, единственности и обратимости.
6. Арифметика групп, carry/borrow и divmod.
7. Точная типизация и ABI separation.
8. Conformance vectors и ограничения.
9. Выводы и открытые задачи.

### Что необходимо доказать/проверить до подачи

- независимый математический review доказательств;
- исчерпывающие контрпримеры для некорректных токенов;
- независимая реализация parser/formatter;
- roundtrip tests на больших и граничных значениях;
- сравнение нормализованных результатов двух реализаций.

## 3. Публикация II — компиляторная интеграция и точные константы

**Рабочее название:** «От группированного литерала к машинному целому: типобезопасная интеграция K3 в системный компилятор»  
**Формат:** language implementation report.

### Исследовательский вопрос

Как поддержать компактные большие целочисленные литералы в языке системного программирования так, чтобы точное значение сохранялось на этапе компиляции, переполнение было явным, а ABI и низкоуровневые runtime-контракты оставались неизменными?

### Гипотезы

- H1: exact constant evaluation + delayed type conversion предотвращает скрытое округление и усечение литералов.
- H2: единая canonicalization/conformance спецификация обеспечивает совпадение поведения front-end и native lowering.
- H3: K3 как source notation не требует изменения двоичного ABI, если после проверки выдаётся штатный целочисленный тип.

Это проверяемые гипотезы, а не установленные результаты.

### Предлагаемые эксперименты

| Эксперимент | Измерение | Сравнение |
|---|---|---|
| Lex/parse | время, allocs, bytes, группы/сек | decimal literal vs K3 |
| Constant folding | compile time, peak memory | одинаковые выражения в десятичной и K3 форме |
| Range checks | число корректных/ошибочных cases | `u32`, `u64`, `u128`, signed targets |
| Codegen | object bytes, assembly, runtime result | одинаковое числовое значение из двух форм |
| Diagnostics | точность span и error code | malformed/overflow literals |
| Runtime boundary | ABI layout and scalar value | до/после добавления K3 literal |

### Обязательные контрольные условия

- тот же числовой результат обязан породить тот же machine integer;
- K3 не должно менять структуру ABI;
- переполнение должно фиксироваться до narrowing;
- результаты следует публиковать вместе с compiler version, target triple, flags, commit SHA и reproducible commands.

## 4. Публикация III — междоменная инженерная оценка

**Рабочее название:** «Единая точная целочисленная нотация для аппаратных метрик, системных политик, телеметрии и офлайн-медиаданных»  
**Формат:** application / reproducibility study.

### Домены и переменные

- Pytyliki: количества samples/iterations, timer ticks, memory spans, arena sizes, queue limits, buffer capacities.
- Reaper: source literals, compile-time constants, typed IR, source diagnostics.
- DAK: boot/config policy values, memory map bounds, worker/task budgets, telemetry counts.
- OPlague: package entry counts, file-size limits, GPU integer counters, evidence report sequence values.
- VentuSample: audio frames, MIDI ticks, event counts, WAV lengths, chain lengths.

### Негативные/контрольные домены

K3 не применяется к PCM samples, float DSP parameters, статистическим вещественным метрикам, криптографическим hash values, hardware IDs или подписи publisher. Эти значения сохраняют свои исходные типы и форматы.

### Экспериментальный дизайн

1. Собрать равный corpus из 10^2, 10^3, 10^6, 10^9, предельных fixed-width значений и случайных последовательностей.
2. Сгенерировать decimal, K3, malformed, over-wide и Unicode-confusable формы.
3. Прогнать strict/normalize парсеры в Reaper и Pytyliki.
4. Прогнать policy/schema-boundary тесты DAK, OPlague и VentuSample.
5. Зафиксировать корректность, ошибки, latency, allocation count, peak memory, executable/code size и возможный downstream overhead.
6. Для аудиопайплайна отдельно подтвердить, что K3 parsing остаётся вне sample-processing loop.
7. Опубликовать сырые данные и scripts/commands, не ограничиваясь средними величинами.

### Метрики

- exact roundtrip ratio;
- canonicalization agreement ratio;
- overflow detection agreement;
- malformed input rejection rate;
- parser throughput by input length;
- allocation count and peak bytes;
- compiler build-time delta;
- binary output equivalence;
- UI text width and recognition task error rate (если заявляется usability benefit);
- audio render equivalence and no regression in DSP hot-path (проверяется профилированием).

Нельзя подменять результаты предположениями. Все значения для таблиц публикации должны поступить из реальных повторяемых запусков.

## 5. Предварительная таблица новизны и prior art

Первичный scoping-поиск смежных материалов выявил как минимум три соседние практики: Unicode CLDR описывает локализованные grouping separators и primary/secondary grouping sizes; .NET custom numeric format strings совмещает группировщик и scaling-коммы; SRFI 166 описывает compact SI-форматирование с суффиксами `k`, `M`, `G` при основании 1000. Эти решения не тождественны предложенной позиционной K3-семантике, но показывают, что группировка тысяч и компактные `k`-суффиксы сами по себе не являются новыми. Поиск был ограниченным и не заменяет систематический обзор литературы, патентный поиск или проверку названия.

| Компонент | Статус известности | Допустимая публикационная формулировка |
|---|---|---|
| Позиционная система с основанием 1000 | Следует из общих radix-b систем | «Используем основание 1000» |
| Уникальное разложение через quotient/remainder | Стандартный результат | «Доказываем применительно к K3»; не «открываем» |
| Блоки по 3 десятичных разряда | Обычная десятичная группировка | «Задаём машиночитаемый синтаксис» |
| `k` как разделитель групп | Предлагаемое соглашение K3 | «Предлагаем текстовую конвенцию» |
| Финальный `k` как один неявный нулевой блок | Специфическая конвенция K3 | «Формализуем и проверяем» |
| Межрепозиторный conformance corpus | Инженерное предложение | «Предлагаем единый профиль и тесты»; результат — только после реализации |
| Ускорение/снижение ошибок/лучшее UX | Не доказано | Не утверждать без экспериментов |

## 6. Требуемые публикационные артефакты

Для каждого submission подготовить:

- финальную спецификацию с номером версии;
- ссылку на публичный источник кода и immutable commit SHA;
- JSON conformance corpus с SHA-256;
- независимые реализации или минимум два независимых тестирующих пути;
- репродуцируемые команды и окружение;
- сырые результаты, не только графики;
- перечень ограничений и отрицательных результатов;
- contribution/author statement и license statement;
- проверку сходства названия K3 и related work.

## 7. Минимальный план реализации перед публикацией

| Этап | Результат | Публикационный gate |
|---|---|---|
| P0 | Утверждённая семантика K3 v1.0 | Нет разночтений по `50k0k` |
| P1 | Общий corpus и error codes | JSON проходит schema validation |
| P2 | Reaper strict parser + source spans | Compiler tests проходят |
| P3 | Pytyliki C11 parser/formatter | CTest + sanitizer checks проходят |
| P4 | DAK policy/config adaptation | ABI/boot boundary unchanged |
| P5 | OPlague and VentuSample adapters | Schema and domain-boundary tests pass |
| P6 | Cross-repo conformance evidence | Все репозитории показывают одинаковые corpus results |
| P7 | Measurements | Результаты повторяемы и опубликованы |
| P8 | Independent review | Математические и engineering claims подтверждены |

## 8. Рекомендуемые источники

1. NIST, *Guide to the SI, Chapter 4: The Two Classes of SI Units and the SI Prefixes*: <https://www.nist.gov/pml/special-publication-811/nist-guide-si-chapter-4-two-classes-si-units-and-si-prefixes>.
2. NIST, *Definitions of the SI units: The binary prefixes*: <https://physics.nist.gov/cuu/Units/binary.html>.
3. Rojo-Garibaldi et al. (2021), *Non-power positional number representation systems, bijective numeration, and the Mesoamerican discovery of zero*, Heliyon 7(3), e06580, DOI: <https://doi.org/10.1016/j.heliyon.2021.e06580>.
4. The Go Programming Language Specification, *Constants*: <https://go.dev/ref/spec#Constants>.
5. Unicode Consortium, *UTS #35 / LDML Part 3: Numbers*: <https://unicode.org/reports/tr35/tr35-numbers.html>.
6. Microsoft, *Custom numeric format strings*: <https://learn.microsoft.com/en-us/dotnet/standard/base-types/custom-numeric-format-strings>.
7. Scheme Requests for Implementation, *SRFI 166: Monadic Formatting*: <https://srfi.schemers.org/srfi-166/srfi-166.html>.
8. Repositories inspected for the engineering mapping: Pytyliki, Reaper, DAK, OPlague and VentuSample (source paths are listed in the repository matrix).

## 9. Publication risk register

| Риск | Последствие | Снижение риска |
|---|---|---|
| Позиционная база 1000 подаётся как новое открытие | Научная некорректность и отказ публикации | Явно признать известную radix-b математику |
| Разные толкования `50k0k` | Несовместимые реализации | Единственная формула и golden vectors |
| Конфликт `kk` и `k`-separator | Неоднозначная грамматика | Запрет `kk`; не вводить Mega suffix |
| Неограниченный BigInt parser | DoS/resource exhaustion | Max token/groups/steps; bounded allocation |
| Float fallback | Потеря точности | Exact constant + explicit range failure |
| ABI changes | Breaking integration | K3 stays source/display form; unchanged typed scalar ABI |
| DSP hot path regression | Audio performance / determinism risk | Parse once at boundary, never per sample |
| Неподтверждённые преимущества UX/performance | Недостоверные выводы | Controlled experiments and publish negative results |

---

## Итог

Первая публикация должна быть математически строгой и скромной в заявлении новизны. Вторая — показать, как запись попадает в язык и превращается в машинный тип без потери точности. Третья — подтвердить, что общий контракт полезен в нескольких прикладных доменах, не заставляя разные проекты использовать неправильные типы. До сбора экспериментальных данных все три работы должны оставаться помеченными как drafts/proposals.