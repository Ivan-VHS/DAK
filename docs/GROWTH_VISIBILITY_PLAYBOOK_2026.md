# Duck — поисковая видимость, доверие и рост проекта

**Область:** публичное представление Duck OS, техническая документация, доверие разработчиков и измерение реального принятия. Это план оптимизации, а не заявление о достигнутом росте трафика или рейтинга.

## Позиционирование
A native operating-system engineering project combining a C11 kernel foundation, system contracts, native services and the Mora desktop environment.

**Аудитория:** systems programmers, kernel and driver developers, low-level toolchain engineers and technically advanced desktop users.

**Поисковые намерения:** understand the OS architecture, build the native foundation, inspect kernel and ABI progress, follow the Mora desktop roadmap and verify what is actually bootable.

**Тематические направления:** Duck operating system; native C11 kernel foundation; DABI64 ABI; Mora desktop environment; native systems toolchain.

**Точность статуса:** Keep the distinction between the DAK repository, the Duck operating-system product, the Mora desktop shell and the current maturity of each kernel, driver, graphics and boot subsystem. A successful CMake target build is not proof of a complete bootable or installable OS.

## SEO и Google Visibility
- Согласовать публичный сайт, README, руководство по сборке, архитектурные документы, карту подсистем и release notes: один и тот же статус boot, kernel, memory, graphics, drivers, DABI64 и Mora.
- Создавать полезные инженерные страницы по конкретным задачам: сборка нативной основы, описание ABI, загрузочный путь, контракты драйверов, память, диспетчер системных вызовов и запуск приложений — только когда соответствующая реализация подтверждена.
- Для каждой публичной страницы использовать отдельный title и description, семантические заголовки, один ясный H1, доступную навигацию и информативный alt у реальных схем/скриншотов.
- Не называть концепты реализованными подсистемами. Помечать экспериментальные, planned, host-tested и boot-tested возможности раздельно.
- Не добавлять canonical и sitemap с предполагаемым адресом. Сначала зафиксировать production domain, base path и redirects; затем подтвердить сайт в Google Search Console и отправить sitemap.
- Измерять запросы, показы, клики, CTR и индексируемость. Позиции и попадание в индекс не гарантируются.

## Поисковые роботы и границы индексации
Индексировать можно публичные объяснения архитектуры, руководства и release notes. Внутренние панели, Mora desktop shell, локальные файловые браузеры, диагностические консоли, отчёты сборки и приватные артефакты не должны попадать в поисковую выдачу. Корневая `index.html` с Mora workspace помечена `noindex,nofollow`; публичной точкой входа остаётся отдельный сайт и документация. `robots.txt` регулирует обход и сам по себе не гарантирует удаление URL из индекса. Не блокировать CSS/JS, необходимые для отображения публичного сайта.

## AMP
AMP не подходит как обязательный слой для ОС, desktop shell или интерактивных инструментов. Не переносить Mora или системные панели в AMP. В будущем AMP может быть рассмотрен только для отдельной редакционной статьи с эквивалентным содержанием и действиями, корректной canonical-связью и реальной потребностью в такой публикации. Сам по себе AMP не даёт гарантированного преимущества в ранжировании.

## SERM — репутация и поддержка
Использовать GitHub Issues, Discussions, changelog и проверяемые результаты CI как публичную историю доверия. При системной ошибке указывать SHA/версию, архитектуру, compiler/toolchain, шаги воспроизведения, ожидаемый и фактический результат, обходной путь и ссылку на исправление. Различать эмуляцию, host build, boot test и реальную аппаратную проверку. Не заявлять сертификацию, полную совместимость или успешную загрузку без соответствующего доказательства; не создавать фальшивые отзывы.

## SMM — инженерные демонстрации
Распространять проверяемые материалы: архитектурные схемы, сборку конкретного target, демонстрацию ABI/драйверного контракта и реальное состояние Mora. Связывать каждый пост с техническим руководством или релизом. Использовать UTM-метки и профильные сообщества системного программирования; не применять спам, накрутку и массовые сообщения.

## CRM и жизненный цикл
Не требовать аккаунт для чтения открытой документации или сборки локальной основы. Контактные данные собирать только по явному согласию для beta, поддержки, рассылки или совместной разработки. В Google Sheets использовать псевдонимные lead ID; персональные контакты хранить только в одобренной CRM с назначением, согласием, разграничением доступа и сроком хранения. Этапы: посетитель → подписавшийся разработчик → квалифицированный evaluator → активный tester/developer → contributor / sponsor.

## ROI и показатели
Для open-source OS проекта важны не только продажи: успешная сборка и загрузка, количество воспроизводимых отчётов, повторная проверка, время устранения ошибок, вклад контрибьюторов и снижение нагрузки на поддержку.
- CTR = clicks / impressions.
- Activation = successful documented build/test / eligible onboarding sessions.
- CAC = attributable marketing and sales spend / new customers.
- ROAS = attributed revenue / ad spend.
- ROI = (attributed gross profit − attributable campaign cost) / attributable campaign cost.
Не считать GitHub stars, клонирования или просмотры документации доходом. Для ROI использовать attributable gross profit и зафиксированное attribution window.

## Google Sheets
Скопировать `growth/google_sheets_dashboard.gs` в **Extensions → Apps Script** новой Google таблицы и запустить `setupGrowthWorkbook()`. Скрипт создаёт вкладки Campaigns, CRM, Reputation, Content и Dashboard, рассчитывает CTR, lead rate, CAC, ROAS и ROI на основе валовой прибыли. Он работает только с активной таблицей и не передаёт данные внешним сервисам. Использовать стабильные UTM-значения; не помещать в таблицу секреты, серийные номера устройств или лишние персональные данные.

## Проверка и порядок внедрения
Запустить `python growth/search_visibility_audit.py` из корня репозитория; `--strict` включает ошибку при найденных проблемах.

1. Сверить все публичные заявления с фактической зрелостью подсистем.
2. Опубликовать одно проверяемое руководство по сборке и одну схему реального контракта.
3. Подтвердить публичный домен, canonical, sitemap и Search Console.
4. Публиковать инженерные демонстрации с UTM-разметкой.
5. Ежемесячно оценивать успешные build/test, вклад сообщества и затраты поддержки.

**Основное целевое действие:** A systems developer follows the documented foundation build, verifies a specific subsystem contract and reports a reproducible result.


## 2027 market positioning, enterprise offer and competitive plan

### Market position
The public operating-system product name is **Duck**; DAK remains the repository slug. Position Duck as an **experimental x86_64 operating-system foundation with explicit native contracts and the Mora desktop experience**. The near-term audience is OS developers, systems engineers, hardware enthusiasts and technical contributors—not general-purpose enterprise desktop buyers.

The core story is integration with hard boundaries: boot and kernel, DABI64 contracts, system services, host-native Mora and application surfaces are parts of one traceable platform, but they do not share privilege or maturity by assumption. Make the experimental kernel status prominent.

### Competitive frame
The reference set includes established Linux distributions and immutable/atomic desktop approaches such as Fedora Atomic Desktops and NixOS, plus research operating systems such as Haiku and SerenityOS. Duck should not claim broad device support, application compatibility, security equivalence or daily-driver reliability. Its wedge is the explicitly versioned architecture, ABI/contracts and unified product roadmap from native kernel to Mora. References: [Fedora Atomic Desktops](https://fedoraproject.org/atomic-desktops/), [NixOS](https://nixos.org/), [Haiku](https://www.haiku-os.org/), [SerenityOS](https://serenityos.org/).

### Enterprise and commercial packaging
- **Developer Preview:** source, host-side contract builds, architecture maps, reproducible test instructions and boot evidence.
- **Platform Partner Preview (future):** pinned platform snapshots, hardware qualification sessions, integration workshops and engineering support.
- **Enterprise/Device OEM (gated):** long-term-support branches, signed boot/update chain, qualified hardware matrix, security response, SBOM/provenance, recovery process and contractual support.

No enterprise OS distribution, certified hardware platform or production security commitment should be marketed until the boot path, kernel services, update trust chain and supported hardware are qualified on real target devices.

### SaaS fit and revenue model
Duck is **not a SaaS product**. Keep the operating system local and independently bootable. Plausible commercial models are engineering support, OEM/platform integration, qualified device bundles and long-term-support agreements after maturity gates. A hosted developer portal may distribute builds, signatures, test evidence and issue status, but it must not become a required runtime dependency.

### SEO and conversion architecture
Build the primary page around experimental x86_64 operating system development, then supporting pages for native kernel architecture, Limine boot handoff, DABI64 ABI contracts, memory-management foundation, Mora desktop shell and current hardware-support matrix. Target phrases: experimental x86_64 OS, open-source operating system kernel, native OS ABI, x86_64 kernel development, custom desktop shell. Publish exact build commands, tested commit IDs, target hardware, serial/framebuffer evidence and known blockers. Conversion action: clone/build → run a named contract test → reproduce a boot/host test → submit evidence or contribute.

### Market activity: first 90 days
1. **Days 1–30:** publish a clear system-status matrix and a short real boot/host-test video with commit, target and test conditions visible.
2. **Days 31–60:** publish one deep technical article each for DABI64, boot handoff and Mora's host/kernel boundary; invite OSDev and low-level systems feedback.
3. **Days 61–90:** run a public developer-preview milestone, publish a hardware compatibility log and recruit a small group of repeat testers. Keep preview builds explicitly non-production.

### Growth scorecard
Track reproducible builds, successful host-contract checks, successful boots by hardware target, repeat testers, qualified external contributions, issue reproduction time, blocker closure time and documented hardware coverage. Stars and page views are not evidence of a working OS installation base.

### Proof gates
Separate host tests, emulator boots, real-hardware boots, kernel service integration and user-space desktop execution. Every platform claim must name the tested commit, machine/firmware, boot method, test result and known limitations.