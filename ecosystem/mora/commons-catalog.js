export const MORA_COMMONS_CATEGORIES = [
  { id: "system", title: "Система", description: "Рабочая среда, настройки и состояние DuckOS." },
  { id: "files", title: "Файлы", description: "Выбор, организация и локальный учёт файлов." },
  { id: "productivity", title: "Продуктивность", description: "Задачи, планы, приоритеты и рабочие процессы." },
  { id: "documents", title: "Документы", description: "Текст, заметки, редактирование и экспорт." },
  { id: "communication", title: "Коммуникации", description: "Контакты и личная информация для связи." },
  { id: "internet", title: "Интернет", description: "Закладки, веб-адреса и материалы для чтения." },
  { id: "finance", title: "Финансы", description: "Личный учёт денег, доходов и расходов." },
  { id: "multimedia", title: "Мультимедиа", description: "Изображения, визуальные коллекции и медиафайлы." },
  { id: "development", title: "Разработка", description: "Инструменты для кода, данных и форматов." },
  { id: "education", title: "Обучение", description: "Карточки, повторение и личные учебные материалы." },
  { id: "utilities", title: "Утилиты", description: "Калькуляторы, справочники и прикладные инструменты." },
  { id: "health", title: "Активность и здоровье", description: "Личные записи движения, тренировок и восстановления." },
  { id: "travel", title: "Путешествия", description: "Маршруты, остановки, поездки и автономные планы." }
];

export const MORA_COMMONS_APPS = [
  {
    id: "deskline", name: "Deskline", category: "system", glyph: "⌘",
    subtitle: "Пульт рабочего пространства",
    description: "Стартовая панель DuckOS с быстрыми переходами к приложениям и понятным обзором возможностей текущей оболочки.",
    capabilities: ["Быстрые переходы к системным инструментам", "Обзор доступных модулей Mora", "Понятные границы браузерных и нативных функций", "Работа без учётной записи"],
    keywords: ["система", "рабочий стол", "настройки", "оболочка", "панель"], runtime: "local_browser"
  },
  {
    id: "nuvault", name: "Nuvault", category: "files", glyph: "▤",
    subtitle: "Локальный каталог файлов",
    description: "Личный индекс выбранных файлов с именами, форматами, размерами и датами изменения без копирования их содержимого.",
    capabilities: ["Выбор нескольких файлов", "Каталог метаданных", "Локальный список и удаление записей", "Ограничение размера выбора"],
    keywords: ["файлы", "каталог", "папки", "размер", "формат"], runtime: "local_browser"
  },
  {
    id: "daymark", name: "Daymark", category: "productivity", glyph: "✓",
    subtitle: "Задачи и приоритеты",
    description: "Минималистичный планировщик на день: быстрый ввод задач, отметка выполнения и локальное сохранение списка.",
    capabilities: ["Быстрое добавление задач", "Отметка выполнения", "Удаление устаревших пунктов", "Локальное хранение до 200 записей"],
    keywords: ["задачи", "план", "сегодня", "приоритеты", "список"], runtime: "local_browser"
  },
  {
    id: "lexora", name: "Lexora", category: "documents", glyph: "¶",
    subtitle: "Текстовый редактор",
    description: "Локальный редактор документов с подсчётом слов и символов, сохранением черновика и экспортом в TXT.",
    capabilities: ["Редактирование текста", "Подсчёт слов и символов", "Автономный черновик в профиле", "Экспорт в TXT"],
    keywords: ["текст", "документ", "редактор", "писать", "экспорт"], runtime: "local_browser"
  },
  {
    id: "voxera", name: "Voxera", category: "communication", glyph: "↗",
    subtitle: "Локальная адресная книга",
    description: "Персональный список контактов и заметок о способах связи. Приложение не отправляет сообщения и не подключается к мессенджерам.",
    capabilities: ["Карточки контактов", "Заметки о каналах связи", "Локальное редактирование и удаление", "Без передачи данных в сеть"],
    keywords: ["контакты", "связь", "адресная книга", "телефон", "email"], runtime: "local_browser"
  },
  {
    id: "wayline", name: "Wayline", category: "internet", glyph: "⌖",
    subtitle: "Закладки и веб-адреса",
    description: "Личная библиотека веб-страниц с подписями и открытием сохранённых HTTP/HTTPS-адресов в новой вкладке.",
    capabilities: ["Добавление веб-адресов", "Подписи к закладкам", "Проверка протокола ссылки", "Открытие во внешней вкладке"],
    keywords: ["интернет", "браузер", "ссылки", "закладки", "страницы"], runtime: "local_browser"
  },
  {
    id: "sumora", name: "Sumora", category: "finance", glyph: "₴",
    subtitle: "Личный учёт доходов и расходов",
    description: "Простой журнал денежных поступлений и затрат с автоматическим подсчётом итогов и остатка.",
    capabilities: ["Запись доходов и расходов", "Суммирование по типу операции", "Расчёт текущего остатка", "Локальное хранение без банковского доступа"],
    keywords: ["деньги", "бюджет", "расходы", "доходы", "учёт"], runtime: "local_browser"
  },
  {
    id: "pixora", name: "Pixora", category: "multimedia", glyph: "▧",
    subtitle: "Галерея выбранных изображений",
    description: "Просмотр изображений, выбранных пользователем, и локальный каталог их метаданных без загрузки оригиналов на сервер.",
    capabilities: ["Выбор изображений", "Локальный предпросмотр", "Список имён и форматов", "Ограничение размера и количества файлов"],
    keywords: ["изображения", "фото", "галерея", "медиа", "визуальное"], runtime: "local_browser"
  },
  {
    id: "nexcode", name: "Nexcode", category: "development", glyph: "⌘",
    subtitle: "Инструменты разработчика",
    description: "Небольшая рабочая среда для проверки синтаксиса JSON, форматирования структуры и локального сохранения исходного текста.",
    capabilities: ["Проверка JSON", "Форматирование с отступами", "Локальное сохранение", "Без исполнения кода и сетевой передачи"],
    keywords: ["разработка", "код", "json", "форматирование", "программист"], runtime: "local_browser"
  },
  {
    id: "mnemo", name: "Mnemo", category: "education", glyph: "◇",
    subtitle: "Карточки для обучения",
    description: "Локальные учебные карточки с вопросом и ответом для самостоятельного повторения и запоминания материала.",
    capabilities: ["Создание вопроса и ответа", "Просмотр ответа по нажатию", "Локальный набор карточек", "Удаление и обновление записей"],
    keywords: ["обучение", "карточки", "память", "повторение", "учёба"], runtime: "local_browser"
  },
  {
    id: "calcora", name: "Calcora", category: "utilities", glyph: "∑",
    subtitle: "Калькулятор выражений",
    description: "Безопасный калькулятор арифметических выражений со скобками, дробями, приоритетом операций и обработкой ошибок.",
    capabilities: ["Сложение и вычитание", "Умножение и деление", "Скобки и десятичные числа", "Модульное деление и защита от деления на ноль"],
    keywords: ["калькулятор", "математика", "вычисления", "проценты", "арифметика"], runtime: "local_browser"
  },
  {
    id: "paceforge", name: "Paceforge", category: "health", glyph: "↗",
    subtitle: "Дневник физической активности",
    description: "Личный журнал движения и тренировок с длительностью занятий и суммарным временем активности.",
    capabilities: ["Запись вида активности", "Учёт длительности", "Подсчёт суммарного времени", "Локальный журнал без медицинских выводов"],
    keywords: ["активность", "тренировка", "движение", "спорт", "время"], runtime: "local_browser"
  },
  {
    id: "trailmark", name: "Trailmark", category: "travel", glyph: "➤",
    subtitle: "Планировщик поездок и маршрутов",
    description: "Последовательный список остановок с заметками и порядком следования для личного плана поездки.",
    capabilities: ["Добавление точек маршрута", "Заметки к остановкам", "Удаление и перестройка списка", "Офлайн-план без GPS и онлайн-карт"],
    keywords: ["путешествия", "маршрут", "остановки", "поездка", "путь"], runtime: "local_browser"
  },
  {
    id: "torquespec",
    name: "TorqueSpec",
    category: "utilities",
    glyph: "N·m",
    subtitle: "Моменты затяжки и допуски",
    description: "Справочник моментов затяжки, типоразмеров резьбы, допусков и схем обтяжки для обслуживания автомобилей, мотоциклов и бытовой техники.",
    capabilities: ["Таблицы моментов Н·м и ft-lb", "Поиск по резьбе и типу соединения", "Офлайн-калькулятор пересчёта", "Чек-листы сборки и обслуживания"],
    keywords: ["автомобиль", "мотоцикл", "механика", "крепёж", "резьба"]
  },
  {
    id: "bore-thread",
    name: "Bore & Thread",
    category: "utilities",
    glyph: "Ø",
    subtitle: "Резьбы, сверловка и посадки",
    description: "Инженерный справочник по метрическим и дюймовым резьбам, отверстиям под метчик, посадкам, допускам и распространённым маркам материалов.",
    capabilities: ["Таблицы метрических и дюймовых резьб", "Диаметры сверления под метчик", "Подбор посадок и допусков", "Справочник материалов"],
    keywords: ["штангенциркуль", "сверло", "метчик", "сталь", "измерения"]
  },
  {
    id: "garagebay-log",
    name: "GarageBay Log",
    category: "productivity",
    glyph: "⌁",
    subtitle: "Журнал обслуживания техники",
    description: "История обслуживания техники и мастерской с пробегом, моточасами, расходниками, партномерами и плановыми работами.",
    capabilities: ["Карточки автомобилей и оборудования", "Пробег и моточасы", "История замен и ремонтов", "Напоминания по регламенту и сезону"],
    keywords: ["гараж", "масло", "фильтр", "ремонт", "техника"]
  },
  {
    id: "blade-edge",
    name: "Blade & Edge",
    category: "utilities",
    glyph: "◢",
    subtitle: "Заточка и уход за инструментом",
    description: "Журнал заточки и ухода за режущим и ручным инструментом с параметрами абразивов, геометрии и состояния кромки.",
    capabilities: ["Профили материалов и инструмента", "Углы и параметры заточки", "История абразивов и правки", "Напоминания об уходе"],
    keywords: ["инструмент", "заточка", "абразив", "камень", "сталь"]
  },
  {
    id: "rigcheck",
    name: "RigCheck",
    category: "system",
    glyph: "✓",
    subtitle: "Проверка техники и снаряжения",
    description: "Предрейсовые и полевые контрольные списки для прицепов, багажников, лебёдок, генераторов и экспедиционного оснащения.",
    capabilities: ["Настраиваемые чек-листы", "Фотофиксация состояния узлов", "Отметки неисправностей", "История осмотров и ответственных"],
    keywords: ["прицеп", "лебёдка", "генератор", "выезд", "проверка"]
  },
  {
    id: "iron-cadence",
    name: "IronCadence",
    category: "health",
    glyph: "↗",
    subtitle: "Силовой тренировочный дневник",
    description: "Планирование силовых занятий с расчётом рабочих весов, объёма, времени отдыха и динамики прогрессии.",
    capabilities: ["Расчёт рабочих весов от ПМ", "Учёт подходов и повторений", "Таймер отдыха", "Графики объёма и прогрессии"],
    keywords: ["силовая", "штанга", "тренировка", "вес", "прогресс"]
  },
  {
    id: "roundtimer-pro",
    name: "RoundTimer Pro",
    category: "health",
    glyph: "◷",
    subtitle: "Интервалы и раунды",
    description: "Гибкий интервальный таймер для бокса, единоборств, круговых комплексов и кондиционной подготовки.",
    capabilities: ["Длина раундов и пауз", "Сигнал последних секунд", "Голосовые и вибросигналы", "Счётчик раундов и протоколы"],
    keywords: ["бокс", "кикбоксинг", "борьба", "интервалы", "таймер"]
  },
  {
    id: "ruckledger",
    name: "RuckLedger",
    category: "health",
    glyph: "▣",
    subtitle: "Ходьба с нагрузкой",
    description: "Дневник ходовых тренировок с грузом: дистанция, масса рюкзака, рельеф, темп и субъективная нагрузка.",
    capabilities: ["Учёт веса снаряжения", "Дистанция и высотный профиль", "Темп и длительность", "История тренировочной нагрузки"],
    keywords: ["рюкзак", "ходьба", "поход", "дистанция", "нагрузка"]
  },
  {
    id: "grip-hang",
    name: "Grip & Hang",
    category: "health",
    glyph: "Ⅱ",
    subtitle: "Хват, висы и изометрия",
    description: "Учёт изометрических упражнений, висов, силы хвата и предплечий с постепенным изменением времени и нагрузки.",
    capabilities: ["Секундомер подходов", "Протоколы по времени и весу", "Учёт хвата и упражнений", "История нагрузок по сессиям"],
    keywords: ["предплечья", "турник", "изометрия", "хват", "вис"]
  },
  {
    id: "recoveryledger",
    name: "RecoveryLedger",
    category: "health",
    glyph: "≈",
    subtitle: "Восстановление и самочувствие",
    description: "Личный дневник сна, субъективной усталости, мышечной болезненности, гидратации и готовности к очередной нагрузке.",
    capabilities: ["Записи о сне и отдыхе", "Самооценка усталости", "Отслеживание гидратации", "Мягкие подсказки по снижению нагрузки"],
    keywords: ["сон", "восстановление", "отдых", "готовность", "самочувствие"]
  },
  {
    id: "deadreckon",
    name: "DeadReckon",
    category: "travel",
    glyph: "⌖",
    subtitle: "Офлайн-навигация и маршрут",
    description: "Планирование и запись маршрутов на местности с заранее сохранёнными картами, контрольными точками и профилем высот.",
    capabilities: ["Кэшированные карты", "Треки и контрольные точки", "Запасные точки схода", "Работа без мобильной связи"],
    keywords: ["карта", "лес", "горы", "маршрут", "координаты"]
  },
  {
    id: "campload",
    name: "CampLoad",
    category: "travel",
    glyph: "▤",
    subtitle: "Вес и баланс снаряжения",
    description: "Калькулятор массы и распределения походного или экспедиционного груза с учётом воды, еды и расходников на каждый день.",
    capabilities: ["Каталог предметов и массы", "Базовый вес комплекта", "Расчёт еды и воды по дням", "Контроль перегруза и баланса"],
    keywords: ["рюкзак", "поход", "экспедиция", "вода", "снаряжение"]
  },
  {
    id: "watchdesk",
    name: "WatchDesk",
    category: "productivity",
    glyph: "◴",
    subtitle: "Смены, дежурства и журнал",
    description: "Локальный планировщик смен и дежурств с ротацией, напоминаниями и временными отметками событий.",
    capabilities: ["График смен и ротаций", "Интервальные напоминания", "Журнал событий с отметками времени", "Экспорт сменного отчёта"],
    keywords: ["вахта", "смена", "дежурство", "журнал", "расписание"]
  },
  {
    id: "marginline",
    name: "MarginLine",
    category: "finance",
    glyph: "₴",
    subtitle: "Себестоимость и реальная ставка",
    description: "Калькулятор маржи и стоимости работ для услуг, ремонта и небольшого бизнеса с учётом времени, простоев, налогов и расходников.",
    capabilities: ["Себестоимость заказа", "Учёт рабочего и потерянного времени", "Расходники и налоговые допущения", "Фактическая ставка за час"],
    keywords: ["бизнес", "фриланс", "ремонт", "прибыль", "расходы"]
  },
  {
    id: "coldstart",
    name: "ColdStart",
    category: "productivity",
    glyph: "03",
    subtitle: "Приоритеты и дисциплина дня",
    description: "Минималистичный планировщик ключевых задач без навязчивой геймификации, рейтингов и перегруженных уведомлений.",
    capabilities: ["Три главные задачи дня", "Время старта", "Краткий итог недели", "Локальные напоминания по выбору пользователя"],
    keywords: ["задачи", "план", "приоритеты", "фокус", "дисциплина"]
  },
  {
    id: "seamvault", name: "Seamvault", category: "productivity", glyph: "⟐",
    subtitle: "Запечатанные обязательства",
    description: "Контракты личных обязательств с печатью, инвариантами, доказательствами исполнения, причинными зависимостями и переносом проверяемых .svl-капсул вручную.",
    capabilities: [
      "Создание и необратимое запечатывание условий пакта",
      "Проверка дедлайна и явный отказ при нарушении инвариантов",
      "Фиксация результата PactResult с доказательством",
      "Детерминированный журнал и причинный DAG без циклов",
      "Импорт и экспорт локальных .svl-капсул с проверкой SHA-256"
    ],
    keywords: ["обязательство", "пакт", "контракт", "доказательство", "печать", "причинность"],
    boundaries: [
      "Local browser prototype only; one profile on one device.",
      "Manual tick advancement; no background reminders or scheduler.",
      "SHA-256 checks integrity but does not authenticate the author.",
      "No peer sync, cloud sync or native service provider."
    ]
  }

];

export const MORA_COMMONS_POLICY = {
  audience: "everyone",
  genderSegmentation: false,
  maturity: "13_local_first_apps_16_specialist_specs",
  principles: [
    "Equal access to every application regardless of gender.",
    "No male-only or female-only application categories.",
    "No gender-based ranking, pricing, permissions or recommendations.",
    "Respect individual choice, privacy, accessibility and personal autonomy."
  ]
};

const LEGACY_CATEGORY_FILTERS = {
  workshop: ["torquespec", "bore-thread", "garagebay-log", "blade-edge", "rigcheck"],
  training: ["iron-cadence", "roundtimer-pro", "ruckledger", "grip-hang", "recoveryledger"],
  outdoors: ["deadreckon", "campload", "watchdesk"],
  business: ["marginline", "coldstart"]
};

export function filterCommonsApps(query = "", category = "all") {
  const normalizedQuery = String(query).trim().toLocaleLowerCase("ru-RU");
  const legacyMembers = LEGACY_CATEGORY_FILTERS[category];

  return MORA_COMMONS_APPS.filter((app) => {
    if (category !== "all") {
      if (legacyMembers && !legacyMembers.includes(app.id)) return false;
      if (!legacyMembers && app.category !== category) return false;
    }
    if (!normalizedQuery) return true;

    const categoryTitle = MORA_COMMONS_CATEGORIES.find((item) => item.id === app.category)?.title || "";
    const searchableText = [
      app.name, app.subtitle, app.description, categoryTitle,
      ...app.capabilities, ...app.keywords
    ].join(" ").toLocaleLowerCase("ru-RU");

    return searchableText.includes(normalizedQuery);
  });
}
