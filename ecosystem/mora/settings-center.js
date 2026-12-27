export const SETTINGS_STORAGE_KEY = "dak.settings-center.v1";
export const SETTINGS_SCHEMA = "dak.settings-center.v1";
export const SETTINGS_PROFILE_SCHEMA = "dak.settings-center.profile.v1";
export const SETTINGS_MAX_BYTES = 256 * 1024;

export const SETTINGS_DOMAINS = Object.freeze([
  {
    id: "system",
    title: "Система и производительность",
    description: "Архитектура, процессы, память, службы и диагностика.",
    icon: "◈",
    settings: [
      { id: "system.mode", title: "Режим работы", description: "Назначение текущего профиля устройства.", type: "select", options: ["Десктоп / workstation", "Сервер / службы", "Киоск / выделенный узел", "Энергосберегающий терминал"], default: "Десктоп / workstation", scope: "system", impact: "Меняет желаемый набор системных служб только при наличии native policy service.", keywords: "режим устройство сервер киоск" },
      { id: "system.sessionRestore", title: "Восстановление сессии", description: "Выбор поведения после следующего входа.", type: "select", options: ["Восстанавливать окна", "Чистый старт"], default: "Восстанавливать окна", scope: "user", impact: "Влияет на приватность и время входа." },
      { id: "system.crashAction", title: "Действие при критической ошибке", description: "Желаемая реакция на panic или зависание драйвера.", type: "select", options: ["Сохранить журнал и остановиться", "Сохранить дамп и перезапустить", "Мягкий перезапуск подсистемы"], default: "Сохранить журнал и остановиться", scope: "system", impact: "Требует kernel crash handler и проверенного recovery path." },
      { id: "system.foregroundWeight", title: "Приоритет интерактивных задач", description: "Доля планирования, которую профиль предпочитает переднему плану.", type: "range", min: 0, max: 100, step: 5, unit: "%", default: 70, scope: "system", impact: "Может ухудшать пропускную способность фоновых задач.", keywords: "scheduler планировщик потоки cpu" },
      { id: "system.realtime", title: "Низкая задержка для мультимедиа", description: "Предпочитать стабильную задержку активным аудио-, видео- и игровым задачам.", type: "toggle", default: false, scope: "system", impact: "Не задаёт realtime-priority без native scheduler и capability broker.", keywords: "audio realtime latency джиттер" },
      { id: "system.swapMode", title: "Управление виртуальной памятью", description: "Желаемый режим swap / zram.", type: "select", options: ["Автоматически", "Фиксированный размер", "Сжатие памяти", "Отключено"], default: "Автоматически", scope: "system", impact: "Отключение swap может привести к завершению процессов при нехватке RAM." },
      { id: "system.swapMax", title: "Максимальный размер swap", description: "Целевой верхний предел для будущего системного провайдера.", type: "range", min: 0, max: 128, step: 1, unit: "GiB", default: 16, scope: "system", impact: "Фактическое выделение места на диске не выполняется.", keywords: "swap zram подкачка" },
      { id: "system.backgroundLimit", title: "Фоновая активность приложений", description: "Желаемый лимит фоновой активности.", type: "range", min: 0, max: 100, step: 5, unit: "%", default: 80, scope: "system", impact: "Агрессивное ограничение может задерживать синхронизацию и уведомления." },
      { id: "system.logLevel", title: "Уровень системных журналов", description: "Уровень подробности для системного журнала.", type: "select", options: ["Ошибки", "Предупреждения", "Информация", "Отладка"], default: "Информация", scope: "system", impact: "Отладочные журналы занимают больше места и могут содержать чувствительные сведения." }
    ]
  },
  {
    id: "power",
    title: "Питание и терморежим",
    description: "Профили энергии, батарея, сон, зарядка и охлаждение.",
    icon: "ϟ",
    settings: [
      { id: "power.profile", title: "Профиль питания", description: "Режим оболочки и желаемый системный профиль.", type: "select", options: ["saver", "balanced", "performance"], labels: ["Экономия энергии", "Сбалансированный", "Максимальная производительность"], default: "balanced", scope: "system", impact: "В Mora меняет только профиль оболочки; частоты CPU/GPU не регулируются.", applyKey: "powerProfile", maturity: "shell" },
      { id: "power.saverThreshold", title: "Порог энергосбережения", description: "Желаемый уровень автоматического перехода в экономичный режим.", type: "range", min: 5, max: 50, step: 5, unit: "%", default: 20, scope: "system", impact: "Без батарейного сервиса автоматическое переключение не выполняется." },
      { id: "power.chargeLimit", title: "Ограничение заряда батареи", description: "Целевой предел заряда для продления ресурса аккумулятора.", type: "range", min: 50, max: 100, step: 5, unit: "%", default: 80, scope: "system", impact: "Не изменяет контроллер зарядки или прошивку." },
      { id: "power.screenBattery", title: "Выключать экран от батареи", description: "Тайм-аут бездействия экрана при работе от батареи.", type: "range", min: 1, max: 60, step: 1, unit: "мин", default: 5, scope: "system", impact: "Требует native display power service." },
      { id: "power.screenAC", title: "Выключать экран от сети", description: "Тайм-аут экрана при подключённом питании.", type: "range", min: 1, max: 120, step: 1, unit: "мин", default: 15, scope: "system", impact: "Требует native display power service." },
      { id: "power.sleepBattery", title: "Переход в сон от батареи", description: "Желаемый тайм-аут сна от батареи.", type: "range", min: 1, max: 180, step: 1, unit: "мин", default: 20, scope: "system", impact: "Требует power manager и проверенного восстановления." },
      { id: "power.thermal", title: "Профиль охлаждения", description: "Предпочтение по шуму и производительности.", type: "select", options: ["Тихий", "Сбалансированный", "Производительность"], default: "Сбалансированный", scope: "system", impact: "Не управляет вентиляторами, PL1/PL2 или TDP." },
      { id: "power.wakeOnLan", title: "Пробуждение по сети", description: "Разрешать пробуждение устройства сетевым событием.", type: "toggle", default: false, scope: "system", impact: "Нужны поддержка NIC, firmware и привилегированный сервис." }
    ]
  },
  {
    id: "display",
    title: "Дисплеи и графика",
    description: "Мониторы, разрешение, частота, масштаб, цвет и композитор.",
    icon: "▣",
    settings: [
      { id: "display.primary", title: "Основной дисплей", description: "Выбранный дисплей для будущего display provider.", type: "select", options: ["Автоматически", "Дисплей 1", "Дисплей 2"], default: "Автоматически", scope: "system", impact: "Топология мониторов ещё не подключена к браузерной Mora." },
      { id: "display.resolution", title: "Разрешение", description: "Желаемое разрешение активного дисплея.", type: "select", options: ["Автоматически", "1280 × 720", "1920 × 1080", "2560 × 1440", "3840 × 2160"], default: "Автоматически", scope: "system", impact: "Не меняет display mode. Применение требует безопасного preview и auto-rollback." },
      { id: "display.refreshRate", title: "Частота обновления", description: "Целевая частота обновления дисплея.", type: "select", options: ["Автоматически", "60 Hz", "75 Hz", "120 Hz", "144 Hz", "165 Hz", "240 Hz"], default: "Автоматически", scope: "system", impact: "VRR и режимы дисплея требуют native compositor/display service." },
      { id: "display.scale", title: "Масштаб интерфейса", description: "Целевой масштаб пользовательского интерфейса.", type: "range", min: 75, max: 200, step: 5, unit: "%", default: 100, scope: "user", impact: "Глобальное DPI-масштабирование не включено в браузерной оболочке.", keywords: "DPI масштаб разрешение текста" },
      { id: "display.orientation", title: "Ориентация", description: "Целевая ориентация экрана.", type: "select", options: ["Альбомная", "Книжная", "Альбомная перевёрнутая", "Книжная перевёрнутая"], default: "Альбомная", scope: "system", impact: "Требует display provider." },
      { id: "display.hdr", title: "HDR", description: "Предпочитать HDR на совместимом дисплее.", type: "toggle", default: false, scope: "system", impact: "HDR не включается без проверки возможностей дисплея и безопасного отката." },
      { id: "display.vrr", title: "Переменная частота обновления", description: "Предпочитать VRR / Adaptive-Sync.", type: "toggle", default: false, scope: "system", impact: "Требует GPU и compositor integration.", keywords: "freesync gsync adaptive sync" },
      { id: "display.nightLight", title: "Ночной свет", description: "Предпочитать более тёплую цветовую температуру вечером.", type: "toggle", default: false, scope: "user", impact: "Реальная смена ICC / gamma требует цветового сервиса." },
      { id: "display.nightTemp", title: "Цветовая температура ночного света", description: "Целевая температура цветовой коррекции.", type: "range", min: 2500, max: 6500, step: 100, unit: "K", default: 4200, scope: "user", impact: "Применяется только после подключения color management." }
    ]
  },
  {
    id: "sound",
    title: "Звук, мультимедиа и камеры",
    description: "Входы/выходы, форматы, маршрутизация и захват.",
    icon: "♫",
    settings: [
      { id: "sound.output", title: "Устройство вывода", description: "Предпочитаемое устройство воспроизведения.", type: "select", options: ["По умолчанию", "Динамики", "Наушники", "HDMI / DisplayPort"], default: "По умолчанию", scope: "system", impact: "Выбор устройства не меняет системный аудиомаршрут без native audio service." },
      { id: "sound.input", title: "Устройство ввода", description: "Предпочитаемый микрофон.", type: "select", options: ["По умолчанию", "Встроенный микрофон", "USB-микрофон"], default: "По умолчанию", scope: "system", impact: "Маршрутизация микрофона не подключена." },
      { id: "sound.sampleRate", title: "Частота дискретизации", description: "Целевой системный аудиоформат.", type: "select", options: ["44100 Hz", "48000 Hz", "96000 Hz", "192000 Hz"], default: "48000 Hz", scope: "system", impact: "Настройка audio server / exclusive mode отсутствует." },
      { id: "sound.bitDepth", title: "Разрядность", description: "Целевая разрядность аудиопотока.", type: "select", options: ["16-bit", "24-bit", "32-bit"], default: "24-bit", scope: "system", impact: "Профиль не гарантирует bit-perfect вывод." },
      { id: "sound.masterVolume", title: "Основная громкость", description: "Желаемый уровень громкости.", type: "range", min: 0, max: 100, step: 1, unit: "%", default: 72, scope: "user", impact: "Не меняет громкость host audio device." },
      { id: "sound.inputGain", title: "Усиление микрофона", description: "Желаемый уровень усиления входа.", type: "range", min: 0, max: 100, step: 1, unit: "%", default: 50, scope: "user", impact: "AGC/AEC и физический gain не управляются." },
      { id: "sound.spatial", title: "Пространственный звук", description: "Предпочитать доступный пространственный аудиорежим.", type: "toggle", default: false, scope: "user", impact: "Требуются совместимый backend и лицензированный codec where applicable." },
      { id: "sound.cameraMode", title: "Режим камеры", description: "Предпочитаемое разрешение видеозахвата.", type: "select", options: ["Автоматически", "1280 × 720 · 30 fps", "1920 × 1080 · 30 fps", "1920 × 1080 · 60 fps"], default: "Автоматически", scope: "user", impact: "Перечень камер и их настройки пока не читаются." }
    ]
  },
  {
    id: "input",
    title: "Ввод и периферия",
    description: "Клавиатура, мышь, указатель, раскладки и сенсорный ввод.",
    icon: "⌨",
    keywords: "мышь mouse указатель курсор wheel scroll прокрутка кнопки",
    settings: [
      { id: "input.keyboardLayout", title: "Основная раскладка", description: "Предпочитаемая раскладка ввода.", type: "select", options: ["Українська", "Русская", "English (US)", "Автоматически"], default: "Українська", scope: "user", impact: "Не меняет системный input method." },
      { id: "input.switchShortcut", title: "Переключение раскладки", description: "Предпочитаемое сочетание клавиш.", type: "select", options: ["Alt + Shift", "Ctrl + Shift", "Win + Space"], default: "Win + Space", scope: "user", impact: "Глобальные горячие клавиши не перехватываются оболочкой." },
      { id: "input.repeatDelay", title: "Задержка повтора клавиш", description: "Интервал до начала автоповтора.", type: "range", min: 150, max: 1000, step: 50, unit: "мс", default: 500, scope: "user", impact: "Требует системного input provider." },
      { id: "input.repeatRate", title: "Скорость повтора клавиш", description: "Количество повторов в секунду.", type: "range", min: 2, max: 40, step: 1, unit: "симв./с", default: 25, scope: "user", impact: "Требует системного input provider." },
      { id: "input.pointerSpeed", title: "Скорость указателя", description: "Желаемая скорость перемещения мыши.", type: "range", min: 1, max: 20, step: 1, unit: "ур.", default: 10, scope: "user", impact: "Сохраняется в профиле; для изменения скорости host pointer нужен native input provider." },
      { id: "input.pointerAcceleration", title: "Ускорение мыши", description: "Предпочитаемый профиль ускорения указателя.", type: "select", options: ["Выключено", "Адаптивное", "Высокое"], default: "Адаптивное", scope: "user", impact: "Сохраняется в профиле; системный фильтр ускорения пока не подключён." },
      { id: "input.mousePrimaryButton", title: "Основная кнопка мыши", description: "Выбор ведущей кнопки для основного действия.", type: "select", options: ["Левая", "Правая"], default: "Левая", scope: "user", impact: "Сохраняется в профиле; глобальное переназначение кнопок требует native input provider." },
      { id: "input.scrollSpeed", title: "Скорость прокрутки", description: "Желаемая чувствительность колеса мыши.", type: "range", min: 1, max: 10, step: 1, unit: "ур.", default: 5, scope: "user", impact: "Сохраняется в профиле; глобальная скорость колеса пока не меняется." },
      { id: "input.doubleClickInterval", title: "Интервал двойного щелчка", description: "Максимальная пауза между двумя нажатиями.", type: "range", min: 200, max: 900, step: 50, unit: "мс", default: 400, scope: "user", impact: "Сохраняется в профиле; системный double-click provider не подключён." },
      { id: "input.pointerSize", title: "Размер указателя", description: "Желаемый размер курсора мыши.", type: "range", min: 16, max: 64, step: 2, unit: "px", default: 24, scope: "user", impact: "Нативная Mora применяет размер к своим окнам; системный compositor требует отдельный input provider." },
      { id: "input.pointerTheme", title: "Тема курсора", description: "Один из 16 визуальных пресетов DAK Nexus.", type: "select", options: ["Nexus", "Noir", "VHS", "Dipset", "Matrix", "Neon", "Philly", "Soviet", "Elbrus", "Minimal", "Cinema", "Kung-Fu", "Grime", "Drill", "Ukraine", "DAK Gold"], default: "Nexus", scope: "user", impact: "Сохраняется в профиле и применяется в нативной Mora; для всех процессов DAK нужен compositor/input provider." },
      { id: "input.naturalScroll", title: "Естественная прокрутка", description: "Предпочитать обратное направление прокрутки.", type: "toggle", default: false, scope: "user", impact: "Сохраняется в профиле; глобальный input driver не подключён." },
      { id: "input.touchpadGestures", title: "Жесты тачпада", description: "Предпочитать много-пальцевые жесты.", type: "toggle", default: true, scope: "user", impact: "Системный обработчик жестов не подключён." },
      { id: "input.bluetoothVisibility", title: "Видимость Bluetooth", description: "Предпочитаемое состояние обнаружения устройства.", type: "select", options: ["Скрыто", "Видимо 2 минуты", "Всегда видимо"], default: "Скрыто", scope: "system", impact: "Не включает радио и не выполняет pairing." },
      { id: "input.removableAction", title: "Действие при подключении носителя", description: "Что предложить при появлении внешнего накопителя.", type: "select", options: ["Спрашивать", "Открывать файловый менеджер", "Ничего не делать"], default: "Спрашивать", scope: "user", impact: "Автозапуск внешних программ запрещён." }
    ]
  },
  {
    id: "network",
    title: "Сеть и удалённый доступ",
    description: "Wi-Fi, Ethernet, DNS, proxy, VPN, firewall и SSH.",
    icon: "⌁",
    settings: [
      { id: "network.wifiAuto", title: "Автоподключение Wi-Fi", description: "Предпочитать автоматическое подключение к сохранённой сети.", type: "toggle", default: true, scope: "user", impact: "Радиосеть и список сохранённых сетей не доступны оболочке." },
      { id: "network.wifiBand", title: "Предпочитаемый диапазон Wi-Fi", description: "Предпочтение при выборе точки доступа.", type: "select", options: ["Автоматически", "2.4 GHz", "5 GHz", "6 GHz"], default: "Автоматически", scope: "system", impact: "Радиоадаптер не перенастраивается." },
      { id: "network.ipv4Mode", title: "IPv4", description: "Желаемый способ получения IPv4.", type: "select", options: ["DHCP", "Статический"], default: "DHCP", scope: "system", impact: "IP configuration не изменяется." },
      { id: "network.dnsMode", title: "DNS", description: "Выбрать автоматический или указанный resolver.", type: "select", options: ["Автоматически", "Пользовательский"], default: "Автоматически", scope: "system", impact: "Resolver host OS остаётся неизменным." },
      { id: "network.dnsPrimary", title: "Основной DNS", description: "IP-адрес основного DNS resolver.", type: "text", maxLength: 64, default: "", scope: "system", impact: "Значение валидируется как текст профиля; сетевой стек не перенастраивается.", keywords: "DNS resolver 1.1.1.1" },
      { id: "network.dnsSecondary", title: "Резервный DNS", description: "IP-адрес резервного DNS resolver.", type: "text", maxLength: 64, default: "", scope: "system", impact: "Значение валидируется как текст профиля; сетевой стек не перенастраивается." },
      { id: "network.doh", title: "Шифрованный DNS (DoH)", description: "HTTPS URL DNS-over-HTTPS resolver.", type: "text", maxLength: 512, default: "", scope: "system", impact: "Для применения понадобится доверенный network service.", keywords: "DoH https DNS" },
      { id: "network.proxy", title: "Прокси-сервер", description: "URL HTTP(S) или SOCKS proxy.", type: "text", maxLength: 512, default: "", scope: "user", impact: "Браузер не перенаправляет системный трафик." },
      { id: "network.vpnAutoconnect", title: "Автоподключение VPN", description: "Желаемая политика VPN для недоверенных сетей.", type: "toggle", default: false, scope: "system", impact: "VPN tunnels and kill switch are not provisioned." },
      { id: "network.firewall", title: "Сетевой брандмауэр", description: "Желаемое состояние системного firewall.", type: "toggle", default: true, scope: "system", impact: "Не меняет host firewall; проверяйте состояние средствами host OS." },
      { id: "network.ssh", title: "SSH-сервер", description: "Желаемое состояние удалённого доступа SSH.", type: "toggle", default: false, scope: "system", impact: "Не открывает порт и не запускает демон." }
    ]
  },
  {
    id: "storage",
    title: "Хранилище и резервные копии",
    description: "Папки, файлы, диски, очистка и резервные копии.",
    icon: "▤",
    keywords: "папка папки каталог каталогах проводник файлы скрытые сортировка file manager explorer",
    settings: [
      { id: "storage.cleanup", title: "Автоматическая очистка", description: "Периодичность удаления безопасных временных данных.", type: "select", options: ["Выключено", "Раз в неделю", "Раз в месяц"], default: "Выключено", scope: "user", impact: "Автоматическая очистка файлов не подключена." },
      { id: "storage.trashLimit", title: "Лимит корзины", description: "Предпочитаемый максимальный размер корзины.", type: "range", min: 1, max: 100, step: 1, unit: "GiB", default: 10, scope: "user", impact: "Не удаляет и не перемещает файлы." },
      { id: "storage.indexing", title: "Индексация файлов", description: "Желаемое поведение поиска содержимого.", type: "select", options: ["По запросу", "Индексировать выбранные папки", "Отключено"], default: "По запросу", scope: "user", impact: "Фоновый индексатор не подключён." },
      { id: "storage.compression", title: "Сжатие файлов", description: "Предпочитать сжатие поддерживаемых каталогов.", type: "toggle", default: false, scope: "system", impact: "Не изменяет атрибуты файловой системы." },
      { id: "storage.encryption", title: "Шифрование томов", description: "Желаемое состояние шифрования нового тома.", type: "select", options: ["Не менять", "Требовать шифрование", "Не требовать"], default: "Не менять", scope: "system", impact: "Ключи, TPM и шифрование диска не создаются и не меняются." },
      { id: "storage.backupSchedule", title: "Резервное копирование", description: "Желаемая частота резервного копирования.", type: "select", options: ["Вручную", "Ежедневно", "Еженедельно"], default: "Вручную", scope: "user", impact: "Backup scheduler and destination are not connected." },
      { id: "storage.snapshotRetention", title: "Хранение снимков", description: "Желаемое число версий для будущего snapshot service.", type: "range", min: 1, max: 100, step: 1, unit: "шт.", default: 10, scope: "user", impact: "Не создаёт файловые или блочные snapshots." },
      { id: "storage.folderView", title: "Вид папок", description: "Выбор компактного списка или подробной таблицы файлов.", type: "select", options: ["Список", "Подробности"], default: "Подробности", scope: "user", impact: "Применяется к таблице Mora Files после сохранения профиля." },
      { id: "storage.folderSort", title: "Сортировка папок", description: "Поле сортировки элементов файлового рабочего стола.", type: "select", options: ["Имя", "Дата изменения", "Размер", "Тип"], default: "Имя", scope: "user", impact: "Применяется к списку Mora Files после сохранения профиля." },
      { id: "storage.folderSortDirection", title: "Порядок сортировки", description: "Направление сортировки файлов.", type: "select", options: ["По возрастанию", "По убыванию"], default: "По возрастанию", scope: "user", impact: "Применяется к списку Mora Files после сохранения профиля." },
      { id: "storage.showHiddenFiles", title: "Показывать скрытые файлы", description: "Включать скрытые элементы в локальный список файлов.", type: "toggle", default: false, scope: "user", impact: "Применяется к инвентаризации Mora Files; не меняет права доступа." }
    ]
  },
  {
    id: "accounts",
    title: "Учётные записи и профили",
    description: "Пользователи, вход, блокировка и рабочие пространства.",
    icon: "◎",
    settings: [
      { id: "accounts.role", title: "Роль текущей учётной записи", description: "Ожидаемая роль для будущего account manager.", type: "select", options: ["Стандартный пользователь", "Администратор", "Гость", "Киоск"], default: "Стандартный пользователь", scope: "system", impact: "Не меняет реальные права host OS." },
      { id: "accounts.autoLogin", title: "Автоматический вход", description: "Предпочитать вход без ручного подтверждения.", type: "toggle", default: false, scope: "system", impact: "Нужны account service, защищённое хранилище и явное подтверждение риска." },
      { id: "accounts.lockTimeout", title: "Автоматическая блокировка", description: "Тайм-аут бездействия до блокировки сессии.", type: "range", min: 1, max: 120, step: 1, unit: "мин", default: 15, scope: "user", impact: "Экран блокировки и аутентификация DAK ещё не подключены." },
      { id: "accounts.lockOnSleep", title: "Запрашивать вход после сна", description: "Требовать повторную аутентификацию после пробуждения.", type: "toggle", default: true, scope: "user", impact: "Требует native session manager." },
      { id: "accounts.workspace", title: "Рабочее пространство по умолчанию", description: "Профиль, который Mora будет открывать первым.", type: "select", options: ["Работа", "Разработка", "Аудио", "Игры", "Дорога", "Презентация"], default: "Работа", scope: "profile", impact: "Изменяет только предпочтение профиля Mora." },
      { id: "accounts.sync", title: "Синхронизация категорий настроек", description: "Предпочтение для будущей синхронизации между устройствами.", type: "select", options: ["Не синхронизировать", "Тема и языки", "Все пользовательские настройки"], default: "Не синхронизировать", scope: "user", impact: "Облачная синхронизация и учётная запись не подключены." }
    ]
  },
  {
    id: "security",
    title: "Безопасность и идентификация",
    description: "Аутентификация, защита процессов, целостность и сертификаты.",
    icon: "◇",
    settings: [
      { id: "security.auth", title: "Способ входа", description: "Предпочитаемый механизм аутентификации.", type: "select", options: ["Пароль", "PIN", "Аппаратный ключ", "Биометрия"], default: "Пароль", scope: "system", impact: "Не создаёт credentials и не активирует биометрию." },
      { id: "security.lockoutAttempts", title: "Попытки входа до блокировки", description: "Желаемый порог неудачных попыток.", type: "range", min: 3, max: 20, step: 1, unit: "попыток", default: 5, scope: "system", impact: "Не блокирует реальные аккаунты." },
      { id: "security.realtimeProtection", title: "Защита в реальном времени", description: "Предпочитаемое состояние защитного сканирования.", type: "toggle", default: true, scope: "system", impact: "Существующий Beelzebub AV не становится kernel EDR автоматически." },
      { id: "security.scanSchedule", title: "Периодичность проверки", description: "Желаемый график локальной проверки файлов.", type: "select", options: ["Вручную", "Ежедневно", "Еженедельно"], default: "Еженедельно", scope: "user", impact: "Фоновый планировщик сканирования не включён." },
      { id: "security.appControl", title: "Контроль запуска приложений", description: "Предпочитать запуск только проверенных программ.", type: "select", options: ["Спрашивать", "Только доверенные", "Не ограничивать"], default: "Спрашивать", scope: "system", impact: "Не является enforced application control." },
      { id: "security.memoryIntegrity", title: "Целостность памяти ядра", description: "Желаемое состояние защиты kernel memory.", type: "toggle", default: true, scope: "system", impact: "Не включает HVCI, DEP или NX в host OS." },
      { id: "security.firewallAudit", title: "Журналирование сетевых блокировок", description: "Предпочитать аудит отброшенных сетевых пакетов.", type: "toggle", default: true, scope: "system", impact: "Не меняет firewall audit policy." },
      { id: "security.certificates", title: "Хранилище сертификатов", description: "Политика доверия новых системных сертификатов.", type: "select", options: ["Только системное доверие", "Системное + пользовательское"], default: "Только системное доверие", scope: "user", impact: "Запись сертификатов и ключей не выполняется." }
    ]
  },
  {
    id: "privacy",
    title: "Приватность и разрешения",
    description: "Доступ приложений к устройствам, данным и фоновой активности.",
    icon: "◉",
    settings: [
      { id: "privacy.camera", title: "Доступ к камере", description: "Разрешение камеры внутри профиля Mora.", type: "toggle", default: false, scope: "user", impact: "Не заменяет системный индикатор и разрешение ОС.", applyKey: "permission:camera", maturity: "shell" },
      { id: "privacy.microphone", title: "Доступ к микрофону", description: "Разрешение микрофона внутри профиля Mora.", type: "toggle", default: false, scope: "user", impact: "Не отключает микрофон аппаратно.", applyKey: "permission:microphone", maturity: "shell" },
      { id: "privacy.location", title: "Доступ к геолокации", description: "Разрешение геолокации для будущих приложений Mora.", type: "toggle", default: false, scope: "user", impact: "Не включает GPS и не запрашивает точное местоположение." , applyKey: "permission:location", maturity: "shell" },
      { id: "privacy.files", title: "Доступ к файлам", description: "Разрешение файлового доступа внутри профиля.", type: "toggle", default: false, scope: "user", impact: "Не выдаёт приложению права на весь диск.", applyKey: "permission:files", maturity: "shell" },
      { id: "privacy.network", title: "Сетевой доступ приложений", description: "Предпочтение сетевого доступа внутри профиля.", type: "toggle", default: false, scope: "user", impact: "Браузерная оболочка не может создать сетевой firewall rule.", applyKey: "permission:network", maturity: "shell" },
      { id: "privacy.clipboard", title: "Доступ к буферу обмена", description: "Разрешение функций буфера обмена внутри профиля.", type: "toggle", default: false, scope: "user", impact: "Не меняет системные clipboard permissions.", applyKey: "permission:clipboard", maturity: "shell" },
      { id: "privacy.telemetry", title: "Диагностические данные", description: "Предпочитаемый уровень диагностики DAK.", type: "select", options: ["Минимальный", "Расширенный", "Отключено"], default: "Минимальный", scope: "user", impact: "Не является глобальным управлением телеметрией host OS." },
      { id: "privacy.advertisingId", title: "Рекламный идентификатор", description: "Разрешать рекламную персонализацию в будущих сервисах.", type: "toggle", default: false, scope: "user", impact: "Mora не использует рекламный идентификатор." },
      { id: "privacy.background", title: "Фоновая активность приложений", description: "Разрешение длительной фоновой работы приложений в профиле.", type: "toggle", default: false, scope: "user", impact: "Не является системным process capability enforcement." }
    ]
  },
  {
    id: "personalization",
    title: "Персонализация и уведомления",
    description: "Внешний вид, окна, панели, звук событий и фокусировка.",
    icon: "✦",
    settings: [
      { id: "personalization.theme", title: "Палитра DAK", description: "Единая палитра оболочки: чёрный, белый и жёлтый.", type: "select", options: ["DAK · чёрный / белый / жёлтый"], default: "DAK · чёрный / белый / жёлтый", scope: "policy", impact: "Палитра зафиксирована дизайн-контрактом и не редактируется.", readOnly: true },
      { id: "personalization.locale", title: "Язык интерфейса Mora", description: "Русский или упрощённый китайский интерфейс.", type: "select", options: ["ru-RU", "zh-CN"], labels: ["Русский", "简体中文"], default: "ru-RU", scope: "user", impact: "Меняет локализацию оболочки Mora.", applyKey: "locale", maturity: "shell" },
      { id: "personalization.density", title: "Плотность интерфейса", description: "Комфортное или компактное расположение элементов.", type: "select", options: ["comfortable", "compact"], labels: ["Комфортная", "Компактная"], default: "comfortable", scope: "user", impact: "Влияет на плотность оболочки.", applyKey: "density", maturity: "shell" },
      { id: "personalization.focusMode", title: "Режим фокуса", description: "Приглушить второстепенные элементы рабочего стола.", type: "toggle", default: false, scope: "user", impact: "Применяется к текущей оболочке Mora.", applyKey: "focusMode", maturity: "shell" },
      { id: "personalization.reducedMotion", title: "Уменьшение движения", description: "Уменьшить декоративную анимацию оболочки.", type: "toggle", default: false, scope: "user", impact: "Применяется в Mora; системные анимации host OS не меняются.", applyKey: "reducedMotion", maturity: "shell" },
      { id: "personalization.reducedTransparency", title: "Уменьшение прозрачности", description: "Предпочитать плотные поверхности без фонового размытия.", type: "toggle", default: false, scope: "user", impact: "Применяется к материалам оболочки Mora.", applyKey: "reducedTransparency", maturity: "shell" },
      { id: "personalization.notifications", title: "Уведомления", description: "Желаемое поведение системных уведомлений.", type: "select", options: ["Все уведомления", "Только важные", "Выключено"], default: "Все уведомления", scope: "user", impact: "Notification daemon host OS не управляется." },
      { id: "personalization.quietSchedule", title: "Режим «Не беспокоить»", description: "Планировать тишину в указанный период.", type: "select", options: ["Выключено", "22:00–08:00", "23:00–07:00", "По расписанию профиля"], default: "Выключено", scope: "user", impact: "Фоновый планировщик уведомлений не подключён." },
      { id: "personalization.windowMotion", title: "Анимации окон", description: "Предпочитаемая скорость переходов.", type: "select", options: ["Без анимации", "Быстро", "Стандартно"], default: "Стандартно", scope: "user", impact: "Управляет только будущей настройкой Mora; системный compositor не меняется." }
    ]
  },
  {
    id: "accessibility",
    title: "Специальные возможности",
    description: "Зрение, слух, моторика, речь и когнитивная поддержка.",
    icon: "◌",
    settings: [
      { id: "accessibility.textScale", title: "Размер текста", description: "Предпочитаемый масштаб текстовых элементов.", type: "range", min: 80, max: 200, step: 5, unit: "%", default: 100, scope: "user", impact: "Глобальный text scaling потребует полного accessibility theme pass." },
      { id: "accessibility.highContrast", title: "Высокая контрастность", description: "Предпочитать усиленное разделение контента и фона.", type: "toggle", default: false, scope: "user", impact: "Нужны проверка контрастности и согласованная тема." },
      { id: "accessibility.colorFilter", title: "Цветовой фильтр", description: "Предпочитаемый фильтр восприятия цвета.", type: "select", options: ["Выключено", "Оттенки серого", "Инверсия", "Красно-зелёный", "Сине-жёлтый"], default: "Выключено", scope: "user", impact: "Не применяется к системному compositor output." },
      { id: "accessibility.screenReader", title: "Экранный диктор", description: "Предпочитаемый режим чтения интерфейса.", type: "toggle", default: false, scope: "user", impact: "Полноценный screen reader bridge ещё не реализован." },
      { id: "accessibility.captions", title: "Субтитры в реальном времени", description: "Предпочитать live captions для медиа.", type: "toggle", default: false, scope: "user", impact: "Speech recognition и системный audio capture не подключены." },
      { id: "accessibility.monoAudio", title: "Моно-звук", description: "Сводить левый и правый каналы в один.", type: "toggle", default: false, scope: "user", impact: "Нужен системный аудиомикшер." },
      { id: "accessibility.stickyKeys", title: "Залипание клавиш", description: "Разрешать последовательное нажатие модификаторов.", type: "toggle", default: false, scope: "user", impact: "Требуется глобальный input service." },
      { id: "accessibility.reduceFlashing", title: "Уменьшить мигание и резкие эффекты", description: "Предпочитать спокойные переходы и отсутствие вспышек.", type: "toggle", default: true, scope: "user", impact: "Не фильтрует внешнее видео или системный output." }
    ]
  },
  {
    id: "applications",
    title: "Приложения, обновления и язык",
    description: "Установленные приложения, ассоциации, автозапуск, языки и восстановление.",
    icon: "▦",
    settings: [
      { id: "applications.updateChannel", title: "Канал обновлений DAK", description: "Предпочитаемый канал получения обновлений.", type: "select", options: ["Стабильный", "Предварительный", "Корпоративный"], default: "Стабильный", scope: "system", impact: "Updater не загружает и не устанавливает пакеты." },
      { id: "applications.autoUpdate", title: "Автоматическая установка обновлений", description: "Предпочтение автоматического обновления ОС.", type: "toggle", default: false, scope: "system", impact: "Нужны подписанный updater, слот восстановления и система approvals." },
      { id: "applications.activeHours", title: "Активные часы", description: "Не перезагружать во время выбранного диапазона.", type: "text", maxLength: 32, default: "09:00–21:00", scope: "user", impact: "Системное расписание обновлений не меняется." },
      { id: "applications.defaultBrowser", title: "Браузер по умолчанию", description: "Предпочитаемое приложение для HTTP(S).", type: "select", options: ["Po", "Другой браузер host OS"], default: "Po", scope: "user", impact: "File/protocol associations host OS не переназначаются." },
      { id: "applications.startupDelay", title: "Задержка автозапуска", description: "Желаемая задержка после входа.", type: "range", min: 0, max: 120, step: 5, unit: "с", default: 10, scope: "user", impact: "Mora не меняет системные startup tasks." },
      { id: "applications.interfaceLanguage", title: "Языки интерфейса", description: "Предпочитаемые языки пользовательской среды.", type: "select", options: ["Русский", "Українська", "English", "简体中文"], default: "Українська", scope: "user", impact: "Mora поддерживает ru-RU и zh-CN для текущего shell; другие языки требуют локализации." },
      { id: "applications.dateFormat", title: "Формат даты", description: "Желаемый формат отображения дат.", type: "select", options: ["DD.MM.YYYY", "YYYY-MM-DD", "MM/DD/YYYY"], default: "DD.MM.YYYY", scope: "user", impact: "Настройка относится к профилю, а не к системным часам." },
      { id: "applications.timeFormat", title: "Формат времени", description: "12- или 24-часовое отображение.", type: "select", options: ["24 часа", "12 часов"], default: "24 часа", scope: "user", impact: "Не меняет системное время и NTP." },
      { id: "applications.timezone", title: "Часовой пояс", description: "IANA timezone для будущих системных сервисов.", type: "text", maxLength: 64, default: "Europe/Kyiv", scope: "system", impact: "Host timezone и системные часы не изменяются." },
      { id: "applications.recovery", title: "Точки восстановления", description: "Желаемая политика хранения точек восстановления ОС.", type: "select", options: ["Перед обновлением", "Еженедельно", "Вручную"], default: "Перед обновлением", scope: "system", impact: "Не создаёт snapshot системного раздела." }
    ]
  }
]);

const PROFILE_PRESETS = Object.freeze([
  { id: "home", title: "Дом" },
  { id: "work", title: "Работа" },
  { id: "development", title: "Разработка" },
  { id: "audio", title: "Аудио" },
  { id: "games", title: "Игры" },
  { id: "travel", title: "Дорога" },
  { id: "presentation", title: "Презентация" }
]);
const SCOPE_LABELS = Object.freeze({
  policy: "Политика",
  system: "Система / оборудование",
  user: "Пользователь / сессия",
  profile: "Приложение / профиль"
});
const SCOPE_PRIORITY = Object.freeze({ policy: 0, system: 1, user: 2, profile: 3 });
const MAX_PROFILES = 12;
const MAX_SNAPSHOTS = 20;
const MAX_EVENTS = 100;
const instances = new WeakMap();
const SETTINGS = SETTINGS_DOMAINS.flatMap((domain) => domain.settings.map((item) => ({
  ...item,
  domainId: domain.id,
  domainTitle: domain.title,
  maturity: item.maturity || (item.scope === "policy" ? "policy" : "profile")
})));
const SETTINGS_BY_ID = new Map(SETTINGS.map((item) => [item.id, item]));

function clone(value) {
  return JSON.parse(JSON.stringify(value));
}

function storageTarget(storage) {
  if (storage) return storage;
  try { return globalThis.localStorage || null; } catch { return null; }
}

function isPlainObject(value) {
  if (!value || typeof value !== "object" || Array.isArray(value)) return false;
  const proto = Object.getPrototypeOf(value);
  return proto === Object.prototype || proto === null;
}

function validIpAddress(value) {
  const parts = value.split(".");
  if (parts.length === 4 && parts.every((part) => /^\d{1,3}$/u.test(part))) {
    return parts.every((part) => Number(part) >= 0 && Number(part) <= 255 &&
      (part === "0" || !part.startsWith("0")));
  }
  if (!value.includes(":") || !/^[0-9a-f:]+$/iu.test(value) ||
      (value.match(/::/gu) || []).length > 1) return false;
  const compressed = value.includes("::");
  const groups = value.split(":").filter(Boolean);
  return compressed ? groups.length < 8 && groups.every((group) => group.length <= 4)
    : groups.length === 8 && groups.every((group) => group.length <= 4);
}

function migratePortableValue(id, value) {
  if (id === "power.profile") {
    return ({
      "Экономия энергии": "saver",
      "Сбалансированный": "balanced",
      "Максимальная производительность": "performance"
    })[value] || value;
  }
  if (id === "personalization.locale") {
    return ({ "Русский": "ru-RU", "简体中文": "zh-CN" })[value] || value;
  }
  if (id === "personalization.density") {
    return ({ "Комфортная": "comfortable", "Компактная": "compact" })[value] || value;
  }
  return value;
}

function validSettingValue(setting, value) {
  if (setting.readOnly) return value === setting.default;
  if (setting.type === "toggle") return typeof value === "boolean";
  if (setting.type === "range") {
    return Number.isInteger(value) && value >= setting.min && value <= setting.max &&
      (value - setting.min) % setting.step === 0;
  }
  if (setting.type === "select") return setting.options.includes(value);
  if (setting.type === "text") {
    if (typeof value !== "string" || value.length > (setting.maxLength || 512) ||
        /[\u0000-\u0008\u000B\u000C\u000E-\u001F]/u.test(value)) return false;
    if (setting.id === "network.dnsPrimary" || setting.id === "network.dnsSecondary") {
      return value === "" || validIpAddress(value);
    }
    if (setting.id === "network.doh") {
      if (!value) return true;
      try { return new URL(value).protocol === "https:"; } catch { return false; }
    }
    if (setting.id === "network.proxy") {
      if (!value) return true;
      try { return ["http:", "https:", "socks5:"].includes(new URL(value).protocol); } catch { return false; }
    }
    if (setting.id === "applications.activeHours") {
      return /^(?:[01]\d|2[0-3]):[0-5]\d[–-](?:[01]\d|2[0-3]):[0-5]\d$/u.test(value);
    }
    if (setting.id === "applications.timezone") {
      try { new Intl.DateTimeFormat("en-US", { timeZone: value }).format(0); return true; }
      catch { return false; }
    }
    return true;
  }
  return false;
}

function defaultValues() {
  return Object.fromEntries(SETTINGS.map((setting) => [setting.id, clone(setting.default)]));
}

export function createDefaultSettingsDocument() {
  const defaults = defaultValues();
  const profiles = {};
  for (const profile of PROFILE_PRESETS) profiles[profile.id] = clone(defaults);

  Object.assign(profiles.development, {
    "power.profile": "performance",
    "system.foregroundWeight": 85,
    "system.logLevel": "Отладка",
    "applications.startupDelay": 5
  });
  Object.assign(profiles.audio, {
    "power.profile": "performance",
    "system.realtime": true,
    "system.foregroundWeight": 90,
    "system.backgroundLimit": 30,
    "sound.sampleRate": "96000 Hz",
    "sound.bitDepth": "24-bit"
  });
  Object.assign(profiles.games, {
    "power.profile": "performance",
    "power.thermal": "Производительность",
    "system.foregroundWeight": 90,
    "system.backgroundLimit": 35,
    "personalization.windowMotion": "Быстро"
  });
  Object.assign(profiles.travel, {
    "power.profile": "saver",
    "power.saverThreshold": 30,
    "power.chargeLimit": 80,
    "power.screenBattery": 3,
    "power.sleepBattery": 10,
    "network.vpnAutoconnect": true
  });
  Object.assign(profiles.presentation, {
    "personalization.focusMode": true,
    "personalization.reducedMotion": true,
    "personalization.notifications": "Только важные",
    "personalization.quietSchedule": "По расписанию профиля",
    "accounts.workspace": "Презентация"
  });
  return {
    schema: SETTINGS_SCHEMA,
    version: 1,
    activeProfile: "work",
    profiles,
    snapshots: [],
    events: []
  };
}

export function validateSettingsDocument(value) {
  if (!isPlainObject(value) || value.schema !== SETTINGS_SCHEMA || value.version !== 1 ||
      typeof value.activeProfile !== "string" || !isPlainObject(value.profiles) ||
      !Object.hasOwn(value.profiles, value.activeProfile) ||
      Object.keys(value.profiles).length < 1 || Object.keys(value.profiles).length > MAX_PROFILES ||
      !Array.isArray(value.snapshots) || value.snapshots.length > MAX_SNAPSHOTS ||
      !Array.isArray(value.events) || value.events.length > MAX_EVENTS) return false;

  for (const [profileId, values] of Object.entries(value.profiles)) {
    if (!/^[a-z0-9][a-z0-9_-]{0,31}$/u.test(profileId) || !isPlainObject(values)) return false;
    const keys = Object.keys(values);
    if (keys.length !== SETTINGS.length || keys.some((key) => !SETTINGS_BY_ID.has(key))) return false;
    for (const setting of SETTINGS) {
      if (!validSettingValue(setting, values[setting.id])) return false;
    }
  }

  for (const snapshot of value.snapshots) {
    if (!isPlainObject(snapshot) || typeof snapshot.id !== "string" ||
        typeof snapshot.profileId !== "string" || typeof snapshot.createdAt !== "string" ||
        !isPlainObject(snapshot.values)) return false;
    if (Object.keys(snapshot.values).some((key) => !SETTINGS_BY_ID.has(key))) return false;
    for (const [key, item] of Object.entries(snapshot.values)) {
      if (!validSettingValue(SETTINGS_BY_ID.get(key), item)) return false;
    }
  }
  for (const event of value.events) {
    if (!isPlainObject(event) || typeof event.action !== "string" ||
        typeof event.profileId !== "string" || typeof event.createdAt !== "string") return false;
  }
  return true;
}

export function normalizeSettingsDocument(value) {
  const defaults = createDefaultSettingsDocument();
  if (!isPlainObject(value) || value.schema !== SETTINGS_SCHEMA || value.version !== 1 ||
      !isPlainObject(value.profiles)) return defaults;

  const profiles = {};
  for (const [profileId, values] of Object.entries(value.profiles).slice(0, MAX_PROFILES)) {
    if (!/^[a-z0-9][a-z0-9_-]{0,31}$/u.test(profileId) || !isPlainObject(values)) continue;
    const normalized = defaultValues();
    for (const setting of SETTINGS) {
      if (Object.hasOwn(values, setting.id) && validSettingValue(setting, values[setting.id])) {
        normalized[setting.id] = clone(values[setting.id]);
      }
    }
    profiles[profileId] = normalized;
  }
  if (!Object.keys(profiles).length) return defaults;
  const activeProfile = Object.hasOwn(profiles, value.activeProfile) ? value.activeProfile : Object.keys(profiles)[0];
  const document = {
    schema: SETTINGS_SCHEMA,
    version: 1,
    activeProfile,
    profiles,
    snapshots: Array.isArray(value.snapshots) ? value.snapshots.slice(-MAX_SNAPSHOTS).filter((item) =>
      isPlainObject(item) && typeof item.id === "string" && isPlainObject(item.values)
    ).map((item) => ({
      id: item.id.slice(0, 64),
      profileId: String(item.profileId || activeProfile).slice(0, 32),
      createdAt: String(item.createdAt || "").slice(0, 40),
      values: Object.fromEntries(Object.entries(item.values).filter(([key, itemValue]) =>
        SETTINGS_BY_ID.has(key) && validSettingValue(SETTINGS_BY_ID.get(key), itemValue)
      ).map(([key, itemValue]) => [key, clone(itemValue)]))
    })) : [],
    events: Array.isArray(value.events) ? value.events.slice(-MAX_EVENTS).filter((item) =>
      isPlainObject(item) && typeof item.action === "string"
    ).map((item) => ({
      action: item.action.slice(0, 48),
      profileId: String(item.profileId || activeProfile).slice(0, 32),
      createdAt: String(item.createdAt || "").slice(0, 40)
    })) : []
  };
  return document;
}

export function searchSettings(query, domainId) {
  const needle = String(query || "").trim().toLocaleLowerCase("ru-RU");
  return SETTINGS.filter((setting) => (!domainId || setting.domainId === domainId) &&
    (!needle || [
      setting.id, setting.title, setting.description, setting.domainTitle,
      setting.scope, SCOPE_LABELS[setting.scope], setting.unit || "",
      setting.impact || "", setting.keywords || ""
    ].join(" ").toLocaleLowerCase("ru-RU").includes(needle)));
}

export function resolveSettingsScopes(candidates) {
  if (!Array.isArray(candidates) || candidates.length > 4) return null;
  const seen = new Set();
  for (const candidate of candidates) {
    if (!isPlainObject(candidate) || !Object.hasOwn(SCOPE_PRIORITY, candidate.scope) || seen.has(candidate.scope)) return null;
    seen.add(candidate.scope);
    if (candidate.present === true && candidate.valid !== true) return null;
  }
  const available = candidates.filter((candidate) => candidate.present === true);
  available.sort((left, right) => SCOPE_PRIORITY[left.scope] - SCOPE_PRIORITY[right.scope]);
  return available.length ? available[0] : null;
}

export function createSettingsCenterStore(storage) {
  const target = storageTarget(storage);

  function load() {
    if (!target) return createDefaultSettingsDocument();
    try {
      const raw = target.getItem(SETTINGS_STORAGE_KEY);
      if (!raw || raw.length > SETTINGS_MAX_BYTES) return createDefaultSettingsDocument();
      const parsed = JSON.parse(raw);
      return validateSettingsDocument(parsed) ? clone(parsed) : normalizeSettingsDocument(parsed);
    } catch {
      return createDefaultSettingsDocument();
    }
  }

  function save(value) {
    if (!target) return false;
    if (!validateSettingsDocument(value)) return false;
    const raw = JSON.stringify(value);
    if (new TextEncoder().encode(raw).byteLength > SETTINGS_MAX_BYTES) return false;
    try {
      target.setItem(SETTINGS_STORAGE_KEY, raw);
      return true;
    } catch {
      return false;
    }
  }

  function importDocument(text) {
    if (typeof text !== "string" || new TextEncoder().encode(text).byteLength > SETTINGS_MAX_BYTES) {
      throw new RangeError("Файл настроек превышает предел 256 KiB.");
    }
    let parsed;
    try { parsed = JSON.parse(text); } catch { throw new TypeError("Файл не является корректным JSON."); }

    let nextDocument;
    if (validateSettingsDocument(parsed)) {
      nextDocument = clone(parsed);
    } else if (isPlainObject(parsed) && parsed.schema === SETTINGS_PROFILE_SCHEMA &&
        parsed.version === 1 && typeof parsed.profile === "string" &&
        /^[a-z0-9][a-z0-9_-]{0,31}$/u.test(parsed.profile) && isPlainObject(parsed.values)) {
      nextDocument = load();
      if (!Object.hasOwn(nextDocument.profiles, parsed.profile)) {
        if (Object.keys(nextDocument.profiles).length >= MAX_PROFILES) {
          throw new RangeError("Достигнут лимит профилей настроек.");
        }
        nextDocument.profiles[parsed.profile] = defaultValues();
      }
      const target = nextDocument.profiles[parsed.profile];
      for (const [id, rawValue] of Object.entries(parsed.values)) {
        const setting = SETTINGS_BY_ID.get(id);
        if (!setting) continue;
        const value = migratePortableValue(id, rawValue);
        if (!validSettingValue(setting, value)) {
          throw new TypeError("Значение " + id + " не прошло проверку.");
        }
        target[id] = clone(value);
      }
      nextDocument.activeProfile = parsed.profile;
    } else {
      throw new TypeError("Версия, профиль или значения настроек не прошли проверку.");
    }

    if (!validateSettingsDocument(nextDocument)) throw new TypeError("Импортированный профиль не прошёл проверку.");
    if (!save(nextDocument)) throw new Error("Не удалось сохранить импортированный профиль.");
    return clone(nextDocument);
  }

  return Object.freeze({ load, save, importDocument });
}

function escapeHtml(value) {
  return String(value).replace(/[&<>"']/gu, (character) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  })[character]);
}

function settingValueMarkup(setting, value, draft) {
  const id = escapeHtml(setting.id);
  const label = escapeHtml(setting.title);
  const disabled = setting.readOnly ? " disabled" : "";
  if (setting.type === "toggle") {
    return '<label class="settings-toggle"><span>' + label + '</span><input type="checkbox" data-setting-id="' + id + '"' +
      (value ? " checked" : "") + disabled + '><i aria-hidden="true"></i></label>';
  }
  if (setting.type === "select") {
    return '<label class="settings-field"><span>' + label + '</span><select data-setting-id="' + id + '"' + disabled + '>' +
      setting.options.map((option, index) => {
        const selected = option === value ? " selected" : "";
        const title = setting.labels ? setting.labels[index] : option;
        return '<option value="' + escapeHtml(option) + '"' + selected + '>' + escapeHtml(title) + '</option>';
      }).join("") + '</select></label>';
  }
  if (setting.type === "range") {
    return '<label class="settings-field"><span class="settings-range-head"><span>' + label +
      '</span><output data-value-for="' + id + '">' + escapeHtml(value) + " " + escapeHtml(setting.unit || "") +
      '</output></span><input type="range" data-setting-id="' + id + '" min="' + setting.min +
      '" max="' + setting.max + '" step="' + setting.step + '" value="' + value + '"' + disabled + '></label>';
  }
  return '<label class="settings-field"><span>' + label + '</span><input type="text" data-setting-id="' +
    id + '" maxlength="' + (setting.maxLength || 512) + '" value="' + escapeHtml(value) + '"' + disabled + '></label>';
}

function statusLabel(setting) {
  if (setting.readOnly) return "Задано политикой";
  if (setting.maturity === "shell") return "Работает в Mora";
  if (setting.scope === "system") return "Нужен native service";
  return "Сохраняется в профиле";
}

function settingCard(setting, value) {
  const source = setting.readOnly ? "Источник: системная политика" :
    JSON.stringify(value) === JSON.stringify(setting.default) ? "Источник: значение по умолчанию" : "Источник: профиль пользователя";
  return '<article class="settings-item" data-settings-item="' + escapeHtml(setting.id) + '">' +
    '<div class="settings-item-head"><div><h3>' + escapeHtml(setting.title) + '</h3><p>' +
    escapeHtml(setting.description) + '</p></div><span class="settings-status" data-status="' +
    escapeHtml(setting.maturity) + '">' + escapeHtml(statusLabel(setting)) + '</span></div>' +
    '<div class="settings-control">' + settingValueMarkup(setting, value) + '</div>' +
    '<div class="settings-meta"><span>' + escapeHtml(SCOPE_LABELS[setting.scope]) +
    '</span><span>' + escapeHtml(source) + '</span><span>' + escapeHtml(setting.impact || "Локальное значение профиля.") + '</span></div></article>';
}

function settingsWarnings(values) {
  const warnings = [];
  if (values["power.profile"] === "performance" && values["power.thermal"] === "Тихий") {
    warnings.push("Профиль максимальной производительности конфликтует с тихим охлаждением. Реальное управление вентиляторами пока не подключено.");
  }
  if (values["display.hdr"] === true && values["accessibility.highContrast"] === true) {
    warnings.push("HDR и высококонтрастная схема могут конфликтовать по гамме и цветопередаче; проверьте результат после подключения display service.");
  }
  if (values["network.dnsMode"] === "Пользовательский" &&
      !values["network.dnsPrimary"] && !values["network.dnsSecondary"]) {
    warnings.push("Выбран пользовательский DNS, но адреса resolver не заполнены.");
  }
  if (values["network.doh"] && values["network.dnsMode"] !== "Пользовательский") {
    warnings.push("DoH URL указан, но выбран автоматический DNS. В текущем профиле этот адрес не будет считаться активным resolver.");
  }
  if (values["system.swapMode"] === "Отключено" && values["system.swapMax"] > 0) {
    warnings.push("Swap отключён, но задан его ненулевой размер. Значение размера будет проигнорировано до согласования режима.");
  }
  return warnings;
}

function renderSettingsMarkup(state) {
  const selected = SETTINGS_DOMAINS.find((domain) => domain.id === state.domainId) || SETTINGS_DOMAINS[0];
  const profile = state.document.profiles[state.document.activeProfile];
  const activePreset = PROFILE_PRESETS.find((profileItem) => profileItem.id === state.document.activeProfile);
  const profileOptions = Object.entries(state.document.profiles).map(([id]) => {
    const preset = PROFILE_PRESETS.find((item) => item.id === id);
    const title = preset ? preset.title : id;
    return '<option value="' + escapeHtml(id) + '"' + (id === state.document.activeProfile ? " selected" : "") +
      '>' + escapeHtml(title) + '</option>';
  }).join("");
  const dirty = JSON.stringify(profile) !== JSON.stringify(state.savedValues);
  const query = state.query.trim();
  const filtered = searchSettings(query, query ? null : selected.id);
  const results = filtered.map((setting) => settingCard(setting, state.draft[setting.id])).join("");
  const warnings = settingsWarnings(state.draft);
  const warningMarkup = warnings.length
    ? '<div class="settings-dependencies" role="status"><strong>Зависимости и конфликты</strong>' +
      warnings.map((warning) => '<p>' + escapeHtml(warning) + '</p>').join("") + '</div>'
    : "";
  const nav = SETTINGS_DOMAINS.map((domain) => {
    const count = domain.settings.filter((setting) => !query || searchSettings(query).some((match) => match.id === setting.id)).length;
    return '<button type="button" class="settings-nav-item' + (domain.id === state.domainId && !query ? " active" : "") +
      '" data-settings-domain="' + domain.id + '" aria-pressed="' + String(domain.id === state.domainId && !query) +
      '"><span class="settings-nav-icon">' + escapeHtml(domain.icon) + '</span><span>' +
      escapeHtml(domain.title) + '</span><small>' + count + '</small></button>';
  }).join("");
  const title = query ? "Результаты поиска" : selected.title;
  const description = query ? "Найдено параметров: " + filtered.length : selected.description;
  return '<section class="settings-center" aria-label="Центр настроек DAK">' +
    '<div class="settings-center-head"><div><p class="window-kicker">DAK SETTINGS · 13 ДОМЕНОВ</p>' +
    '<h2 class="window-heading">Настройки системы</h2><p class="settings-intro">Единая конфигурация оболочки, пользовательских профилей и системных намерений.</p></div>' +
    '<div class="settings-profile"><label for="settings-profile-select">Активный профиль</label><select id="settings-profile-select" data-settings-profile>' +
    profileOptions + '</select><span>' + (activePreset ? "Профиль DAK" : "Пользовательский профиль") + '</span></div></div>' +
    '<label class="settings-search"><span aria-hidden="true">⌕</span><input type="search" data-settings-search placeholder="Поиск: DNS, DPI, сон, микрофон, шрифты…" value="' +
    escapeHtml(state.query) + '" aria-label="Поиск параметров настроек"></label>' +
    '<div class="settings-scope-legend"><span><i data-scope="policy"></i>Политика</span><span><i data-scope="system"></i>Система</span>' +
    '<span><i data-scope="user"></i>Пользователь</span><span><i data-scope="profile"></i>Профиль</span></div>' +
    '<div class="settings-layout"><nav class="settings-navigation" aria-label="Разделы настроек">' + nav + '</nav>' +
    '<div class="settings-content"><div class="settings-content-head"><div><h3>' + escapeHtml(title) +
    '</h3><p>' + escapeHtml(description) + '</p></div><span class="settings-count">' + filtered.length + ' / ' +
    SETTINGS.length + '</span></div>' + warningMarkup + '<div class="settings-items">' + (results ||
    '<div class="settings-empty">По этому запросу ничего не найдено.</div>') + '</div>' +
    '<div class="settings-footer"><p data-settings-feedback aria-live="polite">' +
    (dirty ? "Есть несохранённые изменения." : "Все изменения сохранены в текущем профиле.") + '</p>' +
    '<div class="settings-actions"><button type="button" class="subtle-button" data-settings-action="cancel"' +
    (dirty ? "" : " disabled") + '>Отменить</button><button type="button" class="subtle-button" data-settings-action="reset">Сбросить раздел</button>' +
    '<button type="button" class="action-button" data-settings-action="apply"' + (dirty ? "" : " disabled") +
    '>Применить</button></div></div>' +
    '<div class="settings-utility"><button type="button" class="subtle-button" data-settings-action="reset-all">Заводские значения</button>' +
    '<button type="button" class="subtle-button" data-settings-action="export">Экспорт JSON</button>' +
    '<button type="button" class="subtle-button" data-settings-action="import">Импорт JSON</button>' +
    '<button type="button" class="subtle-button" data-settings-action="history">История (' + state.document.snapshots.length + ')</button>' +
    '<input type="file" data-settings-import accept="application/json,.json" hidden></div>' +
    '<div class="settings-history" data-settings-history hidden></div>' +
    '<p class="settings-boundary">Профиль сохраняет намерения и пользовательские параметры. Значения уровня системы/оборудования не изменяют ядро, драйверы, прошивку, host OS, сетевые интерфейсы или питание без отдельного native provider и разрешения.</p>' +
    '</div></div></section>';
}

export function initializeSettingsCenter(appWindow, options = {}) {
  if (!appWindow || !appWindow.querySelector) return null;
  const owner = appWindow.querySelector(".window-body");
  if (!owner) return null;
  const store = createSettingsCenterStore(options.storage);
  const document = store.load();
  const active = document.profiles[document.activeProfile];
  const applied = typeof options.getApplied === "function" ? options.getApplied() : {};
  for (const setting of SETTINGS) {
    if (setting.applyKey && Object.hasOwn(applied, setting.applyKey) &&
        validSettingValue(setting, applied[setting.applyKey])) {
      active[setting.id] = clone(applied[setting.applyKey]);
    }
  }
  store.save(document);

  const state = {
    document,
    domainId: "system",
    query: "",
    draft: clone(active),
    savedValues: clone(active)
  };

  function refresh() {
    const oldScroll = owner.querySelector(".settings-items")?.scrollTop || 0;
    owner.innerHTML = renderSettingsMarkup(state);
    const items = owner.querySelector(".settings-items");
    if (items) items.scrollTop = oldScroll;
  }

  function feedback(message, error = false) {
    const element = owner.querySelector("[data-settings-feedback]");
    if (element) {
      element.textContent = message;
      element.dataset.state = error ? "error" : "success";
    }
  }

  function updateDirtyActions() {
    const dirty = JSON.stringify(state.draft) !== JSON.stringify(state.savedValues);
    const applyButton = owner.querySelector('[data-settings-action="apply"]');
    const cancelButton = owner.querySelector('[data-settings-action="cancel"]');
    if (applyButton) applyButton.disabled = !dirty;
    if (cancelButton) cancelButton.disabled = !dirty;
  }

  function record(action) {
    state.document.events.push({
      action,
      profileId: state.document.activeProfile,
      createdAt: new Date().toISOString()
    });
    state.document.events = state.document.events.slice(-MAX_EVENTS);
  }

  function currentProfile() {
    return state.document.profiles[state.document.activeProfile];
  }

  function validateDraft() {
    const errors = [];
    for (const setting of SETTINGS) {
      const value = state.draft[setting.id];
      if (!validSettingValue(setting, value)) errors.push(setting.title);
      if (setting.readOnly && value !== setting.default) errors.push(setting.title + " (политика)");
    }
    return errors;
  }

  async function applyDraft() {
    const errors = validateDraft();
    if (errors.length) {
      feedback("Проверьте параметры: " + errors.slice(0, 4).join(", "), true);
      return false;
    }
    const changed = {};
    for (const setting of SETTINGS) {
      if (JSON.stringify(state.draft[setting.id]) !== JSON.stringify(state.savedValues[setting.id])) {
        changed[setting.id] = clone(state.draft[setting.id]);
      }
    }
    if (!Object.keys(changed).length) return true;

    const before = clone(currentProfile());
    const snapshot = {
      id: "settings-" + Date.now().toString(36) + "-" + Math.random().toString(36).slice(2, 8),
      profileId: state.document.activeProfile,
      createdAt: new Date().toISOString(),
      values: before
    };
    state.document.snapshots.push(snapshot);
    state.document.snapshots = state.document.snapshots.slice(-MAX_SNAPSHOTS);
    Object.assign(currentProfile(), clone(state.draft));
    record("profile.apply");
    if (!store.save(state.document)) {
      state.document.profiles[state.document.activeProfile] = before;
      state.document.snapshots = state.document.snapshots.filter((item) => item.id !== snapshot.id);
      state.document.events = state.document.events.slice(0, -1);
      feedback("Не удалось сохранить настройки: хранилище недоступно или заполнено.", true);
      return false;
    }

    const shellChanges = {};
    for (const setting of SETTINGS) {
      if (!Object.hasOwn(changed, setting.id) || !setting.applyKey) continue;
      shellChanges[setting.applyKey] = clone(changed[setting.id]);
    }
    try {
      if (typeof options.onApply === "function" && Object.keys(shellChanges).length) {
        await options.onApply(shellChanges, changed);
      }
    } catch (error) {
      state.document.profiles[state.document.activeProfile] = before;
      state.document.snapshots = state.document.snapshots.filter((item) => item.id !== snapshot.id);
      record("profile.apply-failed");
      store.save(state.document);
      state.draft = clone(before);
      state.savedValues = clone(before);
      refresh();
      feedback(error && error.message ? error.message : "Применение настроек оболочки не удалось.", true);
      return false;
    }

    state.savedValues = clone(state.draft);
    refresh();
    feedback("Изменения сохранены. Системные параметры без провайдера остались значениями профиля.");
    return true;
  }

  function setDraftValue(id, rawValue) {
    const setting = SETTINGS_BY_ID.get(id);
    if (!setting || setting.readOnly) return false;
    let value = rawValue;
    if (setting.type === "toggle") value = rawValue === true;
    if (setting.type === "range") value = Number(rawValue);
    if (!validSettingValue(setting, value)) return false;
    state.draft[id] = value;
    return true;
  }

  function exportDocument() {
    const data = JSON.stringify(state.document, null, 2);
    const blob = new Blob([data], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const link = globalThis.document.createElement("a");
    link.href = url;
    link.download = "dak-settings-" + state.document.activeProfile + ".json";
    link.click();
    URL.revokeObjectURL(url);
    feedback("Экспортирован профиль " + state.document.activeProfile + ".");
  }

  async function importFile(file) {
    if (!file) return;
    if (file.size > SETTINGS_MAX_BYTES) {
      feedback("Файл превышает лимит 256 KiB.", true);
      return;
    }
    try {
      const imported = store.importDocument(await file.text());
      state.document = imported;
      state.draft = clone(currentProfile());
      state.savedValues = clone(currentProfile());
      record("profile.import");
      store.save(state.document);
      const shellValues = {};
      for (const setting of SETTINGS) {
        if (setting.applyKey) shellValues[setting.applyKey] = clone(currentProfile()[setting.id]);
      }
      if (typeof options.onApply === "function" && Object.keys(shellValues).length) {
        await options.onApply(shellValues, currentProfile());
      }
      refresh();
      feedback("Профиль импортирован, проверен и применён к поддерживаемым параметрам Mora. Остальные значения сохранены как профиль.");
    } catch (error) {
      feedback(error && error.message ? error.message : "Импорт отклонён.", true);
    }
  }

  function showHistory() {
    const panel = owner.querySelector("[data-settings-history]");
    if (!panel) return;
    const snapshots = state.document.snapshots.slice().reverse();
    const events = state.document.events.slice().reverse();
    panel.hidden = !panel.hidden;
    if (panel.hidden) return;
    panel.innerHTML = '<h4>Снимки настроек</h4>' +
      (snapshots.length ? snapshots.map((item) =>
        '<div class="settings-history-row"><span>' + escapeHtml(new Date(item.createdAt).toLocaleString()) +
        ' · ' + escapeHtml(item.profileId) + '</span><button type="button" class="subtle-button" data-settings-rollback="' +
        escapeHtml(item.id) + '">Восстановить</button></div>'
      ).join("") : '<p>Снимков пока нет.</p>') +
      '<h4>Последние события</h4>' +
      (events.length ? events.slice(0, 12).map((item) =>
        '<p class="settings-event">' + escapeHtml(item.action) + ' · ' +
        escapeHtml(new Date(item.createdAt).toLocaleString()) + '</p>'
      ).join("") : '<p>Событий пока нет.</p>');
  }

  function rollback(id) {
    const snapshot = state.document.snapshots.find((item) => item.id === id);
    if (!snapshot || snapshot.profileId !== state.document.activeProfile) {
      feedback("Снимок относится к другому профилю или отсутствует.", true);
      return;
    }
    state.draft = clone(snapshot.values);
    refresh();
    feedback("Предпросмотр восстановления готов. Проверьте параметры и нажмите «Применить»; до этого профиль не изменён.");
  }

  async function switchProfile(profileId) {
    if (!Object.hasOwn(state.document.profiles, profileId)) return;
    if (JSON.stringify(state.draft) !== JSON.stringify(state.savedValues) &&
        typeof globalThis.confirm === "function" &&
        !globalThis.confirm("Отменить несохранённые изменения и переключить профиль?")) {
      refresh();
      return;
    }
    const previousProfile = state.document.activeProfile;
    state.document.activeProfile = profileId;
    const nextValues = clone(currentProfile());
    record("profile.switch");
    if (!store.save(state.document)) {
      state.document.activeProfile = previousProfile;
      state.document.events = state.document.events.slice(0, -1);
      feedback("Не удалось переключить профиль: хранилище недоступно.", true);
      refresh();
      return;
    }
    const shellValues = {};
    for (const setting of SETTINGS) {
      if (setting.applyKey) shellValues[setting.applyKey] = clone(nextValues[setting.id]);
    }
    try {
      if (typeof options.onApply === "function" && Object.keys(shellValues).length) {
        await options.onApply(shellValues, nextValues);
      }
    } catch (error) {
      state.document.activeProfile = previousProfile;
      record("profile.switch-failed");
      store.save(state.document);
      state.draft = clone(currentProfile());
      state.savedValues = clone(currentProfile());
      refresh();
      feedback(error && error.message ? error.message : "Не удалось активировать настройки выбранного профиля.", true);
      return;
    }
    state.draft = clone(nextValues);
    state.savedValues = clone(nextValues);
    refresh();
    feedback("Профиль переключён. Поддерживаемые предпочтения Mora применены; аппаратные параметры ожидают native provider.");
  }

  owner.addEventListener("input", (event) => {
    const search = event.target.closest("[data-settings-search]");
    if (search) {
      state.query = search.value.slice(0, 120);
      refresh();
      const next = owner.querySelector("[data-settings-search]");
      if (next) { next.focus(); next.setSelectionRange(state.query.length, state.query.length); }
      return;
    }
    const field = event.target.closest("[data-setting-id]");
    if (field && field.type !== "checkbox" && field.tagName !== "SELECT") {
      const setting = SETTINGS_BY_ID.get(field.dataset.settingId);
      if (!setting || setting.readOnly) return;
      if (field.type === "range") {
        if (!setDraftValue(field.dataset.settingId, field.value)) return;
        const output = owner.querySelector('[data-value-for="' + field.dataset.settingId + '"]');
        if (output) output.textContent = field.value + " " + (setting.unit || "");
      } else if (field.type === "text") {
        // Keep intermediate text editable; full DNS/URL/time validation runs on Apply.
        state.draft[field.dataset.settingId] = field.value;
      }
      updateDirtyActions();
      feedback("Есть несохранённые изменения.");
    }
  });

  owner.addEventListener("change", (event) => {
    const field = event.target.closest("[data-setting-id]");
    if (field) {
      const value = field.type === "checkbox" ? field.checked : field.value;
      if (field.type === "text") {
        const setting = SETTINGS_BY_ID.get(field.dataset.settingId);
        if (!setting || setting.readOnly || !validSettingValue(setting, value)) {
          feedback("Проверьте формат значения перед применением.", true);
          updateDirtyActions();
          return;
        }
        state.draft[field.dataset.settingId] = value;
      } else if (!setDraftValue(field.dataset.settingId, value)) {
        feedback("Недопустимое значение параметра.", true);
        refresh();
        return;
      }
      refresh();
      feedback("Есть несохранённые изменения.");
      return;
    }
    const profileSelect = event.target.closest("[data-settings-profile]");
    if (profileSelect) void switchProfile(profileSelect.value);
    const importInput = event.target.closest("[data-settings-import]");
    if (importInput && importInput.files && importInput.files[0]) {
      importFile(importInput.files[0]);
      importInput.value = "";
    }
  });

  owner.addEventListener("click", async (event) => {
    const domainButton = event.target.closest("[data-settings-domain]");
    if (domainButton) {
      state.domainId = domainButton.dataset.settingsDomain;
      state.query = "";
      refresh();
      return;
    }
    const action = event.target.closest("[data-settings-action]");
    if (action) {
      switch (action.dataset.settingsAction) {
        case "apply": await applyDraft(); return;
        case "cancel":
          state.draft = clone(state.savedValues);
          refresh();
          feedback("Несохранённые изменения отменены.");
          return;
        case "reset": {
          const domain = SETTINGS_DOMAINS.find((item) => item.id === state.domainId);
          if (!domain || !globalThis.confirm("Вернуть значения раздела по умолчанию?")) return;
          for (const setting of domain.settings) state.draft[setting.id] = clone(setting.default);
          refresh();
          feedback("Раздел сброшен в черновике. Нажмите «Применить» для сохранения.");
          return;
        }
        case "reset-all":
          if (!globalThis.confirm("Вернуть все параметры активного профиля к значениям по умолчанию?")) return;
          state.draft = defaultValues();
          refresh();
          feedback("Все параметры сброшены в черновике. Нажмите «Применить».");
          return;
        case "export": exportDocument(); return;
        case "import": owner.querySelector("[data-settings-import]")?.click(); return;
        case "history": showHistory(); return;
      }
    }
    const rollbackButton = event.target.closest("[data-settings-rollback]");
    if (rollbackButton) rollback(rollbackButton.dataset.settingsRollback);
  });

  refresh();
  instances.set(appWindow, Object.freeze({
    apply: applyDraft,
    cancel: () => { state.draft = clone(state.savedValues); refresh(); },
    getState: () => clone(state),
    setDraftValue
  }));
  return instances.get(appWindow);
}

export function getSettingsCatalog() {
  return SETTINGS.map((setting) => clone(setting));
}

export function settingsCatalogSummary() {
  return {
    domains: SETTINGS_DOMAINS.length,
    settings: SETTINGS.length,
    scopes: clone(SCOPE_LABELS),
    profilePresets: clone(PROFILE_PRESETS)
  };
}
