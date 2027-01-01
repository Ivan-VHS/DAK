# DAK Ecosystem — Application Suite Consolidation v1

The launcher is consolidated into **20 domain suites**. Legacy application identifiers remain stable as nested module routes; existing local storage keys are preserved.

## Suite launchers

- **DAK System Center** (`dak-system`) — Один центр настроек, состояния, обновлений, восстановления, доверия и системных инструментов. (15 modules)
- **DAK Files & Archive** (`dak-files`) — Файлы, архивы, PE/ELF-инспекция, метаданные, целостность и provenance. (8 modules)
- **Mora Office & Workspace** (`mora-office`) — Документы, заметки, календарь, задачи, контакты, журнал, знания, проекты и локальные записи. (16 modules)
- **DAK Connect** (`dak-connect`) — Браузер, почта, новости, обмен, подключённые устройства и сценарии автоматизации. (8 modules)
- **Mora Navigator** (`mora-navigator`) — Компас, точки, ручные маршруты и поездки с отдельными разрешёнными датчиками и геосервисами. (3 modules)
- **Kavun Media** (`kavun-media`) — Фото, галерея, медиатека и визуальные материалы. (5 modules)
- **VentuSample Workstation** (`ventusample-workstation`) — Единая профессиональная среда аудио/DSP, сэмплов, синтеза, эффектов, маршрутизации и рендера. (12 modules)
- **DAK Play** (`dak-play`) — Игровая библиотека, профили и игры; движки и игровые проекты остаются отдельными владельцами. (7 modules)
- **DAK Security Center** (`dak-security`) — Права, отчёты безопасности, локальная защита и подтверждаемые действия через доверенные провайдеры. (6 modules)
- **Mora Creative Studio** (`mora-creative`) — Творческие проекты, Red Sparrow, кино, анимация и медиаревью. (7 modules)
- **Mora AI Studio** (`mora-ai-studio`) — Mora AI, Jora, генеративные инструменты и локальные AI-провайдеры. (5 modules)
- **Ka-bon Finance** (`kabon-finance`) — Бюджет, расходы, квитанции и сверка локальных финансовых записей. (3 modules)
- **Mora Belle** (`mora-belle`) — Гардероб, стиль, уход, привычки, быт и персональное планирование. (16 modules)
- **Reaper Studio** (`reaper-studio`) — Язык Reaper, IDE, CLI, Studio, toolchain и внутренние прикладные утилиты. (23 modules)
- **Pytyliki Workbench** (`pytyliki-workbench`) — Процессоры, диагностика, измерения, hardware evidence и системные утилиты. (8 modules)
- **OPlague Workbench** (`oplague-workbench`) — Граф устройств, пакеты, совместимость, планы драйверов и receipts. (8 modules)
- **Kaskad Workbench** (`kaskad-workbench`) — Математические исследования, доказательства, точные вычисления и контрпримеры. (9 modules)
- **SAM Gatehouse** (`sam-gatehouse`) — Приём PR, merge gate, граф изменений, очередь и audit receipts. (8 modules)
- **Kungen Handbook** (`kungen-handbook`) — Техника, kata, bunkai, renkei, безопасность и учебные материалы. (8 modules)
- **Builder-UPT** (`builder-upt-workbench`) — Манифесты, планы сборки, зависимости, упаковка и release receipts. (6 modules)

## Safe cleanup policy

Only duplicated registry records and old standalone launcher tiles may be removed now. Application implementations, PWA/build/test/service-worker sources, `.from_py.rpr` adapters, generated/vendor files and owner snapshots are retained until migration parity, dependency migration and reproducible packaging have evidence.

- Reaper owns language/toolchain, orchestration and typed cross-domain contracts.
- Domain implementations stay in the owner repository.
- VentuSample exclusively owns audio/DSP production and rendering.
- HopeYouRise remains a reusable game engine, not a game.
- Potreby remains a separate game; its Android port is still required.
- PePe, Pomni and MEMENTO are nested modules; Reaper source files and tests remain in Reaper until a tested move exists.
