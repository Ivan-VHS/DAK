#include "settings_center.h"

#include "settings_contract.h"
#include "cursor_theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QTimeZone>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariant>
#include <QHash>
#include <QStringList>
#include <QWidget>

#include <algorithm>
#include <utility>

#if defined(Q_OS_LINUX)
#include <signal.h>
#include <limits>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace {

enum class ValueKind { Toggle, Choice, Integer, Text };

struct SettingSpec {
    QString id;
    QString title;
    QString description;
    QString scope;
    QString impact;
    ValueKind kind;
    QVariant defaultValue;
    QStringList options;
    int minimum = 0;
    int maximum = 100;
    int step = 1;
    bool policyLocked = false;
};

struct DomainSpec {
    QString id;
    QString title;
    QString description;
    QStringList keywords;
    QList<SettingSpec> settings;
};

SettingSpec toggle(QString id, QString title, QString description, bool value,
                   QString scope, QString impact)
{
    return { std::move(id), std::move(title), std::move(description), std::move(scope),
             std::move(impact), ValueKind::Toggle, value, {}, 0, 1, 1, false };
}

SettingSpec choice(QString id, QString title, QString description, QStringList options,
                   QString value, QString scope, QString impact, bool locked = false)
{
    return { std::move(id), std::move(title), std::move(description), std::move(scope),
             std::move(impact), ValueKind::Choice, value, std::move(options), 0, 0, 1, locked };
}


QString cursorThemeId(const QString &displayName)
{
    static const QPair<QString, QString> themes[] = {
        { "Nexus", "nexus" }, { "Noir", "noir" }, { "VHS", "vhs" },
        { "Dipset", "dipset" }, { "Matrix", "matrix" }, { "Neon", "neon" },
        { "Philly", "philly" }, { "Soviet", "soviet" }, { "Elbrus", "elbrus" },
        { "Minimal", "minimal" }, { "Cinema", "cinema" }, { "Kung-Fu", "kung-fu" },
        { "Grime", "grime" }, { "Drill", "drill" }, { "Ukraine", "ukraine" },
        { "DAK Gold", "dak-gold" }
    };
    for (const auto &theme : themes) {
        if (displayName == theme.first) return theme.second;
    }
    return QStringLiteral("nexus");
}

QString cursorThemeDirectory(const QString &themeId)
{
    static const QHash<QString, QString> directories{
        { "nexus", "DAK-Nexus" }, { "noir", "DAK-Noir" }, { "vhs", "DAK-VHS" },
        { "dipset", "DAK-Dipset" }, { "matrix", "DAK-Matrix" }, { "neon", "DAK-Neon" },
        { "philly", "DAK-Philly" }, { "soviet", "DAK-Soviet" }, { "elbrus", "DAK-Elbrus" },
        { "minimal", "DAK-Minimal" }, { "cinema", "DAK-Cinema" }, { "kung-fu", "DAK-Kung-Fu" },
        { "grime", "DAK-Grime" }, { "drill", "DAK-Drill" }, { "ukraine", "DAK-Ukraine" },
        { "dak-gold", "DAK-Gold" }
    };
    return directories.value(themeId, QStringLiteral("DAK-Nexus"));
}

bool writeCursorPreferenceFile(const QString &path, const QByteArray &contents)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    if (file.write(contents) != contents.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

void signalCursorCompositors()
{
#if defined(Q_OS_LINUX)
    const QString runtimeDirectory = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtimeDirectory.isEmpty()) return;

    const QStringList pidFiles{
        QDir(runtimeDirectory).filePath(QStringLiteral("dak-mora-x11.pid")),
        QDir(runtimeDirectory).filePath(QStringLiteral("dak-wayland-compositor.pid"))
    };
    for (const QString &path : pidFiles) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) continue;
        bool validPid = false;
        const qlonglong value = QString::fromUtf8(file.readAll()).trimmed().toLongLong(&validPid);
        if (!validPid || value <= 1 || value > std::numeric_limits<int>::max() ||
            value == static_cast<qlonglong>(getpid())) {
            continue;
        }
        QFile processCommand(QDir(QStringLiteral("/proc"))
            .filePath(QString::number(value) + QStringLiteral("/cmdline")));
        if (!processCommand.open(QIODevice::ReadOnly)) continue;
        const QByteArray command = processCommand.readAll();
        if (!command.contains("duckos-mora-x11") && !command.contains("dak-compositor")) {
            continue;
        }
        (void)kill(static_cast<pid_t>(value), SIGHUP);
    }
#endif
}

void publishCursorSettings(const QVariant &themeValue, const QVariant &sizeValue)
{
    const QString themeId = cursorThemeId(themeValue.toString());
    const QString themeDirectory = cursorThemeDirectory(themeId);
    const int size = std::clamp(sizeValue.toInt(), 16, 64);

    const QString configRoot =
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString configDirectory = QDir(configRoot).filePath(QStringLiteral("dak"));
    const QString homeDirectory =
        QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    const QString serviceDirectory =
        QDir(homeDirectory).filePath(QStringLiteral(".config/dak"));
    if (!QDir().mkpath(configDirectory) || !QDir().mkpath(serviceDirectory)) return;

    const QByteArray homeIcons =
        QDir(homeDirectory).filePath(QStringLiteral(".icons")).toUtf8();
    const QByteArray cursorPath = homeIcons + ":/usr/share/icons:/usr/share/pixmaps";
    const QByteArray settingsContents =
        QStringLiteral("theme=%1\nsize=%2\n").arg(themeId).arg(size).toUtf8();
    const QByteArray environmentContents =
        QStringLiteral("XCURSOR_THEME=%1\nXCURSOR_SIZE=%2\nXCURSOR_PATH=%3\n")
            .arg(themeDirectory).arg(size).arg(QString::fromUtf8(cursorPath)).toUtf8();

    const bool configSaved = writeCursorPreferenceFile(
        QDir(configDirectory).filePath(QStringLiteral("cursor.conf")), settingsContents);
    const bool environmentSaved = writeCursorPreferenceFile(
        QDir(serviceDirectory).filePath(QStringLiteral("cursor.env")), environmentContents);
    if (!configSaved) return;

    const QByteArray themeBytes = themeDirectory.toUtf8();
    const QByteArray sizeBytes = QByteArray::number(size);
    (void)qputenv("XCURSOR_THEME", themeBytes);
    (void)qputenv("XCURSOR_SIZE", sizeBytes);
    (void)qputenv("XCURSOR_PATH", cursorPath);

#if defined(Q_OS_LINUX)
    (void)QProcess::startDetached(QStringLiteral("systemctl"),
        { QStringLiteral("--user"), QStringLiteral("set-environment"),
          QStringLiteral("XCURSOR_THEME=") + themeDirectory,
          QStringLiteral("XCURSOR_SIZE=") + QString::number(size),
          QStringLiteral("XCURSOR_PATH=") + QString::fromUtf8(cursorPath) });

    if (environmentSaved) signalCursorCompositors();
#else
    Q_UNUSED(environmentSaved);
#endif
}

SettingSpec integer(QString id, QString title, QString description, int value,
                    int minimum, int maximum, int step, QString unit,
                    QString scope, QString impact)
{
    return { std::move(id), std::move(title), std::move(description), std::move(scope),
             std::move(impact) + QStringLiteral(" Единица: ") + unit + QStringLiteral("."),
             ValueKind::Integer, value, {}, minimum, maximum, step, false };
}

SettingSpec text(QString id, QString title, QString description, QString value,
                 QString scope, QString impact)
{
    return { std::move(id), std::move(title), std::move(description), std::move(scope),
             std::move(impact), ValueKind::Text, value, {}, 0, 0, 1, false };
}

DomainSpec domain(QString id, QString title, QString description, QStringList keywords,
                  QList<SettingSpec> settings)
{
    return { std::move(id), std::move(title), std::move(description),
             std::move(keywords), std::move(settings) };
}

QList<DomainSpec> makeSettingsCatalog()
{
    return {
        domain("system", "Система и производительность",
            "Архитектура, процессы, память, службы и диагностика.",
            { "ядро", "cpu", "ram", "процессы", "планировщик" }, {
            choice("system.mode", "Режим работы", "Назначение устройства.", { "Десктоп / workstation", "Сервер / службы", "Киоск / выделенный узел", "Энергосберегающий терминал" }, "Десктоп / workstation", "system", "Нужен системный policy provider."),
            integer("system.foregroundWeight", "Приоритет интерактивных задач", "Предпочитаемая доля планирования переднего плана.", 70, 0, 100, 5, "%", "system", "Не меняет планировщик ядра."),
            toggle("system.realtime", "Низкая задержка мультимедиа", "Предпочитать стабильный тайминг активному аудио и видео.", false, "system", "Нужен native realtime scheduler."),
            choice("system.swapMode", "Режим виртуальной памяти", "Желаемая политика swap и сжатия памяти.", { "Автоматически", "Фиксированный размер", "Сжатие памяти", "Отключено" }, "Автоматически", "system", "Не изменяет swap host OS."),
            integer("system.swapMax", "Максимальный размер swap", "Целевой верхний предел.", 16, 0, 128, 1, "GiB", "system", "Не выделяет место на диске."),
            integer("system.backgroundLimit", "Фоновая активность", "Желаемый лимит фоновых задач.", 80, 0, 100, 5, "%", "system", "Нужен process manager."),
            choice("system.logLevel", "Уровень журналов", "Подробность системного журнала.", { "Ошибки", "Предупреждения", "Информация", "Отладка" }, "Информация", "system", "Не меняет конфигурацию host logging.")
        }),
        domain("power", "Питание и терморежим",
            "Энергопрофили, батарея, зарядка, сон и охлаждение.",
            { "энергия", "батарея", "сон", "thermal", "вентилятор" }, {
            choice("power.profile", "Профиль питания", "Профиль предпочтений рабочего режима.", { "Экономия энергии", "Сбалансированный", "Максимальная производительность" }, "Сбалансированный", "system", "Не задаёт частоты CPU/GPU."),
            integer("power.saverThreshold", "Порог энергосбережения", "Порог автоматического перехода в экономичный режим.", 20, 5, 50, 5, "%", "system", "Нужен battery service."),
            integer("power.chargeLimit", "Предел заряда батареи", "Целевой уровень ограничения зарядки.", 80, 50, 100, 5, "%", "system", "Не изменяет firmware charging policy."),
            integer("power.screenBattery", "Тайм-аут экрана от батареи", "Отключение дисплея при бездействии.", 5, 1, 60, 1, "мин", "system", "Нужен native display power service."),
            integer("power.sleepBattery", "Переход в сон от батареи", "Желаемый тайм-аут сна.", 20, 1, 180, 1, "мин", "system", "Не вызывает host sleep."),
            choice("power.thermal", "Профиль охлаждения", "Предпочитаемый баланс шума и производительности.", { "Тихий", "Сбалансированный", "Производительность" }, "Сбалансированный", "system", "Не управляет вентиляторами и TDP."),
            toggle("power.wakeOnLan", "Пробуждение по сети", "Разрешать пробуждение сетевым событием.", false, "system", "Нужны NIC, firmware и privileged service.")
        }),
        domain("display", "Дисплеи и графика",
            "Мониторы, разрешение, частота, масштаб, цвет и композитор.",
            { "монитор", "dpi", "hdr", "vrr", "частота" }, {
            choice("display.resolution", "Разрешение", "Целевой видеорежим.", { "Автоматически", "1280 × 720", "1920 × 1080", "2560 × 1440", "3840 × 2160" }, "Автоматически", "system", "Не меняет видеорежим; нужен preview и auto-rollback."),
            choice("display.refreshRate", "Частота обновления", "Целевая частота дисплея.", { "Автоматически", "60 Hz", "75 Hz", "120 Hz", "144 Hz", "165 Hz", "240 Hz" }, "Автоматически", "system", "Нужен display service."),
            integer("display.scale", "Масштаб интерфейса", "Целевой масштаб и DPI.", 100, 75, 200, 5, "%", "user", "Глобальный DPI provider отсутствует."),
            choice("display.orientation", "Ориентация", "Предпочитаемая ориентация монитора.", { "Альбомная", "Книжная", "Альбомная перевёрнутая", "Книжная перевёрнутая" }, "Альбомная", "system", "Не меняет display mode."),
            toggle("display.hdr", "HDR", "Предпочитать HDR на совместимых дисплеях.", false, "system", "Требуется проверка возможностей дисплея."),
            toggle("display.vrr", "Переменная частота обновления", "Предпочитать VRR / Adaptive-Sync.", false, "system", "Нужна GPU/compositor integration."),
            toggle("display.nightLight", "Ночной свет", "Предпочитать тёплую цветовую температуру.", false, "user", "Не меняет ICC и gamma.")
        }),
        domain("sound", "Звук, мультимедиа и камеры",
            "Устройства ввода/вывода, аудиоформат, маршрутизация и захват.",
            { "микрофон", "камера", "audio", "частота дискретизации" }, {
            choice("sound.output", "Устройство вывода", "Предпочитаемое устройство воспроизведения.", { "По умолчанию", "Динамики", "Наушники", "HDMI / DisplayPort" }, "По умолчанию", "system", "Не меняет host audio route."),
            choice("sound.input", "Устройство ввода", "Предпочитаемый микрофон.", { "По умолчанию", "Встроенный микрофон", "USB-микрофон" }, "По умолчанию", "system", "Не меняет input route."),
            choice("sound.sampleRate", "Частота дискретизации", "Целевой системный аудиоформат.", { "44100 Hz", "48000 Hz", "96000 Hz", "192000 Hz" }, "48000 Hz", "system", "Audio server не подключён."),
            choice("sound.bitDepth", "Разрядность аудио", "Целевая разрядность потока.", { "16-bit", "24-bit", "32-bit" }, "24-bit", "system", "Bit-perfect не гарантируется."),
            integer("sound.masterVolume", "Основная громкость", "Желаемый уровень громкости.", 72, 0, 100, 1, "%", "user", "Не меняет громкость host device."),
            integer("sound.inputGain", "Усиление микрофона", "Желаемый gain входного сигнала.", 50, 0, 100, 1, "%", "user", "AGC/AEC и физический gain не управляются."),
            toggle("sound.spatial", "Пространственный звук", "Предпочитать поддерживаемый spatial audio.", false, "user", "Нужен совместимый audio backend.")
        }),
        domain("input", "Ввод и периферия",
            "Клавиатура, раскладки, указатель, сенсорный ввод и шины.",
            { "клавиатура", "мышь", "трекпад", "bluetooth", "usb" }, {
            choice("input.keyboardLayout", "Основная раскладка", "Предпочитаемая раскладка ввода.", { "Українська", "Русская", "English (US)", "Автоматически" }, "Українська", "user", "Не меняет host input method."),
            choice("input.switchShortcut", "Переключение раскладки", "Желаемое сочетание клавиш.", { "Alt + Shift", "Ctrl + Shift", "Win + Space" }, "Win + Space", "user", "Глобальные клавиши не перехватываются."),
            integer("input.repeatDelay", "Задержка повтора клавиш", "Интервал перед автоповтором.", 500, 150, 1000, 50, "мс", "user", "Нужен input provider."),
            integer("input.repeatRate", "Скорость повтора", "Количество повторов в секунду.", 25, 2, 40, 1, "симв./с", "user", "Нужен input provider."),
            integer("input.pointerSpeed", "Скорость указателя", "Желаемая скорость перемещения мыши.", 10, 1, 20, 1, "ур.", "user", "Нужен native input provider для изменения host pointer."),
            choice("input.pointerAcceleration", "Ускорение мыши", "Предпочитаемый профиль ускорения указателя.", { "Выключено", "Адаптивное", "Высокое" }, "Адаптивное", "user", "Системный фильтр ускорения не подключён."),
            choice("input.mousePrimaryButton", "Основная кнопка мыши", "Выбор ведущей кнопки для основного действия.", { "Левая", "Правая" }, "Левая", "user", "Глобальное переназначение требует native input provider."),
            integer("input.scrollSpeed", "Скорость прокрутки", "Желаемая чувствительность колеса мыши.", 5, 1, 10, 1, "ур.", "user", "Глобальная скорость колеса пока не меняется."),
            integer("input.doubleClickInterval", "Интервал двойного щелчка", "Максимальная пауза между двумя нажатиями.", 400, 200, 900, 50, "мс", "user", "System double-click provider не подключён."),
            integer("input.pointerSize", "Размер указателя", "Единый размер курсора Mora/DAK в логических пикселях.", 32, 16, 96, 2, "px", "user", "Хранится в общем профиле cursor.sizePx; реальное применение требует compositor adapter."),
            choice("input.pointerTheme", "Тема курсора", "Единый идентификатор темы курсора для Mora и системных настроек DAK.", {
                "mono-signal", "citrus-pulse", "carbon-glass", "neon-circuit", "vapor-wave",
                "frostline", "solar-edge", "chrome-dot", "pixel-pilot", "soft-outline",
                "orbit", "kinetic-dash", "paper-ink", "cyber-lime", "scarlet-vector",
                "deep-violet", "aqua-motion", "amber-core", "minimal-ghost", "aurora-grid"
            }, "mono-signal", "user", "Хранится в общем профиле cursor.themeId; native cursor provider пока не подключён."),
            choice("cursor.scaleMode", "Масштаб курсора", "Системный DPI/scale factor или фиксированный размер.", { "system", "fixed" }, "system", "user", "Общее поле cursor.scaleMode; требует compositor adapter."),
            toggle("cursor.animationEnabled", "Анимация курсора", "Разрешить короткие анимации состояния курсора.", true, "user", "Профильное предпочтение; compositor adapter пока не подключён."),
            integer("cursor.animationSpeedPercent", "Скорость анимации курсора", "Множитель скорости анимации темы.", 100, 25, 200, 5, "%", "user", "Значение 100 соответствует базовой скорости."),
            toggle("cursor.reducedMotion", "Уменьшить движение курсора", "Отключает анимации и след курсора.", false, "user", "Объединяется с системным reduced-motion."),
            toggle("cursor.highContrast", "Высокая контрастность курсора", "Усилить различимость курсора на сложном фоне.", true, "user", "Требует native cursor renderer."),
            toggle("cursor.outlineEnabled", "Контур курсора", "Сохранять контрастную обводку указателя.", true, "user", "Требует native cursor renderer."),
            toggle("cursor.trailEnabled", "След курсора", "Необязательный визуальный след; выключен по умолчанию.", false, "user", "Эффект должен отключаться при reduced-motion."),
            toggle("input.naturalScroll", "Естественная прокрутка", "Предпочитать обратное направление прокрутки.", false, "user", "Глобальный input driver не подключён."),
            toggle("input.touchpadGestures", "Жесты тачпада", "Предпочитать много-пальцевые жесты.", true, "user", "Глобальный gesture service отсутствует.")
        }),
        domain("network", "Сеть и удалённый доступ",
            "Wi-Fi, Ethernet, DNS, прокси, VPN, firewall и SSH.",
            { "wifi", "ethernet", "dns", "vpn", "proxy", "firewall", "ssh" }, {
            toggle("network.wifiAuto", "Автоподключение Wi-Fi", "Предпочитать автоподключение к сохранённым сетям.", true, "user", "Не управляет радиоадаптером."),
            choice("network.ipv4Mode", "Режим IPv4", "Желаемый способ получения адреса.", { "DHCP", "Статический" }, "DHCP", "system", "IP configuration не изменяется."),
            choice("network.dnsMode", "DNS", "Автоматический или пользовательский resolver.", { "Автоматически", "Пользовательский" }, "Автоматически", "system", "Host resolver не изменяется."),
            text("network.dnsPrimary", "Основной DNS", "IP-адрес основного resolver.", "", "system", "Только значение профиля; не меняет сетевой стек."),
            text("network.dnsSecondary", "Резервный DNS", "IP-адрес резервного resolver.", "", "system", "Только значение профиля; не меняет сетевой стек."),
            text("network.doh", "DoH URL", "HTTPS endpoint DNS-over-HTTPS.", "", "system", "Требуется доверенный network service."),
            text("network.proxy", "Прокси URL", "HTTP(S) или SOCKS5 proxy.", "", "user", "Системный трафик не перенаправляется."),
            toggle("network.vpnAutoconnect", "Автоподключение VPN", "Желаемая политика подключения туннеля.", false, "system", "VPN и kill switch не provisioned."),
            toggle("network.firewall", "Сетевой брандмауэр", "Желаемое состояние системного firewall.", true, "system", "Host firewall не изменяется."),
            toggle("network.ssh", "SSH-сервер", "Желаемое состояние удалённого доступа.", false, "system", "Не запускает SSH daemon.")
        }),
        domain("storage", "Хранилище и резервные копии",
            "Диски, файловые системы, очистка, шифрование и snapshots.",
            { "папка", "папки", "каталог", "проводник", "файлы", "диск", "ssd", "backup", "snapshot", "шифрование" }, {
            choice("storage.cleanup", "Автоматическая очистка", "Периодичность безопасной очистки временных данных.", { "Выключено", "Раз в неделю", "Раз в месяц" }, "Выключено", "user", "Фоновая очистка не подключена."),
            integer("storage.trashLimit", "Лимит корзины", "Желаемый предел объёма корзины.", 10, 1, 100, 1, "GiB", "user", "Файлы не удаляются автоматически."),
            choice("storage.indexing", "Индексация файлов", "Предпочитаемое поведение поиска содержимого.", { "По запросу", "Индексировать выбранные папки", "Отключено" }, "По запросу", "user", "Индексатор не подключён."),
            toggle("storage.compression", "Сжатие файлов", "Предпочитать сжатие поддерживаемых каталогов.", false, "system", "Файловая система не перенастраивается."),
            choice("storage.encryption", "Шифрование тома", "Желаемое требование для новых томов.", { "Не менять", "Требовать шифрование", "Не требовать" }, "Не менять", "system", "Ключи, TPM и шифрование не создаются."),
            choice("storage.backupSchedule", "Расписание резервного копирования", "Желаемая частота backup.", { "Вручную", "Ежедневно", "Еженедельно" }, "Вручную", "user", "Backup service не подключён."),
            integer("storage.snapshotRetention", "Хранение снимков", "Желаемое число версий.", 10, 1, 100, 1, "шт.", "user", "Filesystem snapshots не создаются."),
            choice("storage.folderView", "Вид папок", "Выбор компактного списка или подробной таблицы файлов.", { "Список", "Подробности" }, "Подробности", "user", "Применяется к Mora Files после сохранения профиля."),
            choice("storage.folderSort", "Сортировка папок", "Поле сортировки элементов файлового рабочего стола.", { "Имя", "Дата изменения", "Размер", "Тип" }, "Имя", "user", "Применяется к Mora Files после сохранения профиля."),
            choice("storage.folderSortDirection", "Порядок сортировки", "Направление сортировки файлов.", { "По возрастанию", "По убыванию" }, "По возрастанию", "user", "Применяется к Mora Files после сохранения профиля."),
            toggle("storage.showHiddenFiles", "Показывать скрытые файлы", "Включать скрытые элементы в локальный список файлов.", false, "user", "Применяется к инвентаризации Mora Files; не меняет права доступа.")
        }),
        domain("accounts", "Учётные записи и профили",
            "Роли, вход, блокировка, синхронизация и рабочие пространства.",
            { "пользователь", "аккаунт", "роль", "сессия", "профиль" }, {
            choice("accounts.role", "Роль текущей учётной записи", "Ожидаемая роль для account manager.", { "Стандартный пользователь", "Администратор", "Гость", "Киоск" }, "Стандартный пользователь", "system", "Права host OS не меняются."),
            toggle("accounts.autoLogin", "Автоматический вход", "Предпочитать вход без ручного подтверждения.", false, "system", "Не меняет host account policy."),
            integer("accounts.lockTimeout", "Автоматическая блокировка", "Тайм-аут блокировки после бездействия.", 15, 1, 120, 1, "мин", "user", "Нужен native session manager."),
            toggle("accounts.lockOnSleep", "Запрашивать вход после сна", "Требовать аутентификацию после пробуждения.", true, "user", "Экран блокировки DAK не подключён."),
            choice("accounts.workspace", "Рабочее пространство", "Профиль задач по умолчанию.", { "Работа", "Разработка", "Аудио", "Игры", "Дорога", "Презентация" }, "Работа", "profile", "Меняется локальное предпочтение."),
            choice("accounts.sync", "Синхронизация настроек", "Категории будущей синхронизации устройств.", { "Не синхронизировать", "Тема и языки", "Все пользовательские настройки" }, "Не синхронизировать", "user", "Облачная синхронизация не подключена.")
        }),
        domain("security", "Безопасность и идентификация",
            "Аутентификация, целостность, контроль запуска и сертификаты.",
            { "пароль", "биометрия", "антивирус", "edr", "сертификат", "целостность" }, {
            choice("security.auth", "Способ входа", "Предпочитаемый механизм аутентификации.", { "Пароль", "PIN", "Аппаратный ключ", "Биометрия" }, "Пароль", "system", "Не создаёт credentials."),
            integer("security.lockoutAttempts", "Попытки входа до блокировки", "Желаемый порог неудачных попыток.", 5, 3, 20, 1, "попыток", "system", "Реальная блокировка не применяется."),
            toggle("security.realtimeProtection", "Защита в реальном времени", "Желаемое состояние фонового защитного контроля.", true, "system", "Не является kernel EDR."),
            choice("security.scanSchedule", "График проверки файлов", "Желаемая периодичность проверки.", { "Вручную", "Ежедневно", "Еженедельно" }, "Еженедельно", "user", "Планировщик сканирования не включён."),
            choice("security.appControl", "Контроль запуска приложений", "Предпочитаемая политика запуска.", { "Спрашивать", "Только доверенные", "Не ограничивать" }, "Спрашивать", "Kernel application control отсутствует."),
            toggle("security.memoryIntegrity", "Целостность памяти", "Желаемое состояние kernel memory protection.", true, "system", "Не включает HVCI/DEP/NX в host OS."),
            toggle("security.firewallAudit", "Аудит сетевых блокировок", "Предпочитать журнал отброшенных соединений.", true, "system", "Не меняет firewall audit policy.")
        }),
        domain("privacy", "Приватность и разрешения",
            "Разрешения приложений на устройства, данные и фоновые процессы.",
            { "камера", "микрофон", "геолокация", "файлы", "буфер", "телеметрия" }, {
            toggle("privacy.camera", "Доступ к камере в Mora", "Разрешение для приложений внутри оболочки.", false, "user", "Не заменяет системные permissions."),
            toggle("privacy.microphone", "Доступ к микрофону в Mora", "Разрешение для приложений внутри оболочки.", false, "user", "Не отключает аппаратный микрофон."),
            toggle("privacy.location", "Доступ к геолокации", "Разрешение будущим приложениям Mora.", false, "user", "Не включает GPS."),
            toggle("privacy.files", "Доступ к файлам", "Разрешение файлового доступа внутри профиля.", false, "user", "Не выдаёт права на весь диск."),
            toggle("privacy.network", "Сетевой доступ приложений", "Предпочтение сетевого доступа.", false, "user", "Не создаёт firewall rule."),
            toggle("privacy.clipboard", "Доступ к буферу обмена", "Разрешение для функций clipboard.", false, "user", "Не меняет системное разрешение."),
            choice("privacy.telemetry", "Диагностические данные", "Уровень диагностики DAK.", { "Минимальный", "Расширенный", "Отключено" }, "Минимальный", "user", "Не управляет телеметрией host OS.")
        }),
        domain("personalization", "Персонализация и уведомления",
            "Палитра, язык, плотность, панели, окна и режимы фокуса.",
            { "тема", "цвет", "шрифт", "уведомления", "фокус", "язык" }, {
            choice("personalization.theme", "Палитра DAK", "Единая палитра: чёрный, белый и жёлтый.", { "DAK · чёрный / белый / жёлтый" }, "DAK · чёрный / белый / жёлтый", "policy", "Палитра зафиксирована дизайн-контрактом.", true),
            choice("personalization.locale", "Язык интерфейса", "Предпочитаемый язык Mora.", { "Русский", "简体中文" }, "Русский", "user", "Локализация оболочки частичная."),
            choice("personalization.density", "Плотность интерфейса", "Комфортная или компактная сетка.", { "Комфортная", "Компактная" }, "Комфортная", "user", "Предпочтение текущей оболочки."),
            toggle("personalization.focusMode", "Режим фокуса", "Приглушить второстепенные элементы.", false, "user", "Поддерживается Mora shell."),
            toggle("personalization.reducedMotion", "Уменьшение движения", "Снизить декоративные переходы.", false, "user", "Поддерживается Mora shell."),
            toggle("personalization.reducedTransparency", "Уменьшение прозрачности", "Предпочитать плотные поверхности.", false, "user", "Поддерживается Mora shell."),
            choice("personalization.notifications", "Уведомления", "Желаемая политика уведомлений.", { "Все уведомления", "Только важные", "Выключено" }, "Все уведомления", "user", "Notification daemon не подключён.")
        }),
        domain("accessibility", "Специальные возможности",
            "Зрение, слух, моторика, речь и когнитивная поддержка.",
            { "доступность", "экранный диктор", "субтитры", "контраст", "клавиши" }, {
            integer("accessibility.textScale", "Размер текста", "Целевой масштаб текста интерфейса.", 100, 80, 200, 5, "%", "user", "Полный global text scaling не подключён."),
            toggle("accessibility.highContrast", "Высокая контрастность", "Усиленное разделение текста и фона.", false, "user", "Нужен отдельный accessibility audit."),
            choice("accessibility.colorFilter", "Цветовой фильтр", "Предпочитаемый цветовой режим.", { "Выключено", "Оттенки серого", "Инверсия", "Красно-зелёный", "Сине-жёлтый" }, "Выключено", "user", "Не меняет системный compositor output."),
            toggle("accessibility.screenReader", "Экранный диктор", "Предпочитать озвучивание интерфейса.", false, "user", "Native screen-reader bridge отсутствует."),
            toggle("accessibility.captions", "Субтитры в реальном времени", "Предпочитать live captions.", false, "user", "Speech recognition не подключён."),
            toggle("accessibility.monoAudio", "Моно-звук", "Сводить левый и правый каналы.", false, "user", "Нужен системный аудиомикшер."),
            toggle("accessibility.stickyKeys", "Залипание клавиш", "Последовательное нажатие модификаторов.", false, "user", "Нужен global input service.")
        }),
        domain("applications", "Приложения, обновления и язык",
            "Каталог программ, ассоциации, автозапуск, регион и восстановление.",
            { "приложение", "пакет", "обновление", "часовой пояс", "автозапуск" }, {
            choice("applications.updateChannel", "Канал обновлений DAK", "Стабильный, предварительный или корпоративный.", { "Стабильный", "Предварительный", "Корпоративный" }, "Стабильный", "system", "Подписанный updater не подключён."),
            toggle("applications.autoUpdate", "Автоматическая установка обновлений", "Предпочитать автоматическую установку.", false, "system", "Updater и recovery slots отсутствуют."),
            text("applications.activeHours", "Активные часы", "Интервал, в который не следует перезагружать систему.", "09:00–21:00", "user", "Не управляет host update scheduler."),
            choice("applications.defaultBrowser", "Браузер по умолчанию", "Предпочитаемое приложение HTTP(S).", { "Po", "Другой браузер host OS" }, "Po", "user", "Host protocol associations не меняются."),
            integer("applications.startupDelay", "Задержка автозапуска", "Желаемая задержка запуска приложений.", 10, 0, 120, 5, "с", "user", "Системные startup tasks не меняются."),
            text("applications.timezone", "Часовой пояс", "IANA timezone для будущих системных сервисов.", "Europe/Kyiv", "system", "Системное время и NTP не меняются."),
            choice("applications.dateFormat", "Формат даты", "Предпочитаемый формат отображения.", { "DD.MM.YYYY", "YYYY-MM-DD", "MM/DD/YYYY" }, "DD.MM.YYYY", "user", "Только формат профиля.")
        })
    };
}

QString scopeTitle(const QString &scope)
{
    if (scope == QStringLiteral("policy")) return QStringLiteral("Политика / Managed");
    if (scope == QStringLiteral("system")) return QStringLiteral("Система / оборудование");
    if (scope == QStringLiteral("user")) return QStringLiteral("Пользователь / сессия");
    return QStringLiteral("Приложение / профиль");
}

bool validIpAddress(const QString &value)
{
    static const QRegularExpression ipv4(
        QStringLiteral("^(?:[0-9]{1,3}\\.){3}[0-9]{1,3}$"));
    if (ipv4.match(value).hasMatch()) {
        const QStringList octets = value.split(QLatin1Char('.'));
        for (const QString &octet : octets) {
            if (octet.size() > 1 && octet.startsWith(QLatin1Char('0'))) return false;
            bool ok = false;
            const int number = octet.toInt(&ok);
            if (!ok || number < 0 || number > 255) return false;
        }
        return true;
    }

    static const QRegularExpression ipv6Chars(QStringLiteral("^[0-9A-Fa-f:]+$"));
    if (!value.contains(QLatin1Char(':')) || !ipv6Chars.match(value).hasMatch() ||
        value.count(QStringLiteral("::")) > 1) return false;
    const bool compressed = value.contains(QStringLiteral("::"));
    const QStringList groups = value.split(QLatin1Char(':'), Qt::SkipEmptyParts);
    if (compressed ? groups.size() >= 8 : groups.size() != 8) return false;
    return std::all_of(groups.cbegin(), groups.cend(), [](const QString &group) {
        return !group.isEmpty() && group.size() <= 4;
    });
}

bool validateValue(const SettingSpec &spec, const QVariant &value)
{
    switch (spec.kind) {
    case ValueKind::Toggle:
        return value.metaType().id() == QMetaType::Bool;
    case ValueKind::Choice:
        return value.metaType().id() == QMetaType::QString && spec.options.contains(value.toString());
    case ValueKind::Integer:
        return (value.metaType().id() == QMetaType::Int ||
                value.metaType().id() == QMetaType::LongLong ||
                value.metaType().id() == QMetaType::Double) &&
            value.toDouble() == static_cast<double>(value.toLongLong()) &&
            dak_settings_integer_in_range(value.toLongLong(), spec.minimum, spec.maximum) &&
            (value.toLongLong() - spec.minimum) % spec.step == 0;
    case ValueKind::Text:
        if (value.metaType().id() != QMetaType::QString || value.toString().size() > 512) return false;
        if (spec.id == QStringLiteral("network.dnsPrimary") ||
            spec.id == QStringLiteral("network.dnsSecondary")) {
            if (value.toString().isEmpty()) return true;
            return validIpAddress(value.toString());
        }
        if (spec.id == QStringLiteral("network.doh")) {
            if (value.toString().isEmpty()) return true;
            const QUrl url(value.toString());
            return url.isValid() && url.scheme() == QStringLiteral("https");
        }
        if (spec.id == QStringLiteral("network.proxy")) {
            if (value.toString().isEmpty()) return true;
            const QUrl url(value.toString());
            return url.isValid() && (url.scheme() == QStringLiteral("http") ||
                url.scheme() == QStringLiteral("https") || url.scheme() == QStringLiteral("socks5"));
        }
        if (spec.id == QStringLiteral("applications.activeHours")) {
            static const QRegularExpression expression(
                QStringLiteral("^(?:[01]\\d|2[0-3]):[0-5]\\d[–-](?:[01]\\d|2[0-3]):[0-5]\\d$"));
            return expression.match(value.toString()).hasMatch();
        }
        if (spec.id == QStringLiteral("applications.timezone")) {
            return QTimeZone(value.toString().toUtf8()).isValid();
        }
        return true;
    }
    return false;
}

QJsonObject valuesToJson(const QHash<QString, QVariant> &values)
{
    QJsonObject result;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        result.insert(it.key(), QJsonValue::fromVariant(it.value()));
    }
    return result;
}

} // namespace

struct SettingsCenterDialog::Impl {
    explicit Impl(SettingsCenterDialog *dialog)
        : dialog(dialog), settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Mora")),
          domains(makeSettingsCatalog())
    {
        buildUi();
        loadProfile();
        rebuildDomainList();
    }

    SettingsCenterDialog *dialog;
    QSettings settings;
    QList<DomainSpec> domains;
    QComboBox *profileSelect = nullptr;
    QLineEdit *search = nullptr;
    QListWidget *domainList = nullptr;
    QVBoxLayout *detailLayout = nullptr;
    QWidget *detailBody = nullptr;
    QScrollArea *scroll = nullptr;
    QLabel *status = nullptr;
    QLabel *warnings = nullptr;
    QHash<QString, QWidget *> controls;
    QHash<QString, QVariant> savedValues;
    QHash<QString, QVariant> draftValues;
    QString activeProfile = QStringLiteral("work");
    QString activeDomain = QStringLiteral("system");

    QString valueKey(const QString &profile, const QString &id) const
    {
        return QStringLiteral("SettingsCenter/profiles/") + profile + QLatin1Char('/') + id;
    }

    QString historyKey(const QString &profile) const
    {
        return QStringLiteral("SettingsCenter/history/") + profile;
    }

    QStringList profileIds() const
    {
        return { "home", "work", "development", "audio", "games", "travel", "presentation" };
    }

    QString profileTitle(const QString &id) const
    {
        if (id == QStringLiteral("home")) return QStringLiteral("Дом");
        if (id == QStringLiteral("work")) return QStringLiteral("Работа");
        if (id == QStringLiteral("development")) return QStringLiteral("Разработка");
        if (id == QStringLiteral("audio")) return QStringLiteral("Аудио");
        if (id == QStringLiteral("games")) return QStringLiteral("Игры");
        if (id == QStringLiteral("travel")) return QStringLiteral("Дорога");
        return QStringLiteral("Презентация");
    }

    void buildUi()
    {
        dialog->setWindowTitle(QStringLiteral("Настройки системы · DAK"));
        dialog->resize(1080, 760);
        auto *root = new QVBoxLayout(dialog);
        auto *header = new QHBoxLayout();
        auto *heading = new QLabel(QStringLiteral("Настройки DAK"), dialog);
        QFont headingFont = heading->font();
        headingFont.setPointSize(20);
        headingFont.setBold(true);
        heading->setFont(headingFont);
        auto *profileLabel = new QLabel(QStringLiteral("Профиль:"), dialog);
        profileSelect = new QComboBox(dialog);
        for (const QString &id : profileIds()) profileSelect->addItem(profileTitle(id), id);
        const QString storedProfile = settings.value(QStringLiteral("SettingsCenter/activeProfile"),
            QStringLiteral("work")).toString();
        activeProfile = profileIds().contains(storedProfile) ? storedProfile : QStringLiteral("work");
        const int activeIndex = profileSelect->findData(activeProfile);
        profileSelect->setCurrentIndex(activeIndex);
        auto *headerInfo = new QLabel(QStringLiteral("13 доменов · локальный профиль"), dialog);
        headerInfo->setStyleSheet(QStringLiteral("color:#A6A6A6;"));
        header->addWidget(heading);
        header->addStretch(1);
        header->addWidget(profileLabel);
        header->addWidget(profileSelect);
        header->addWidget(headerInfo);
        root->addLayout(header);

        auto *searchRow = new QHBoxLayout();
        search = new QLineEdit(dialog);
        search->setPlaceholderText(QStringLiteral("Поиск параметров: DNS, DPI, сон, микрофон, шрифты…"));
        search->setClearButtonEnabled(true);
        searchRow->addWidget(search);
        root->addLayout(searchRow);

        auto *splitter = new QSplitter(Qt::Horizontal, dialog);
        domainList = new QListWidget(splitter);
        domainList->setMinimumWidth(220);
        detailBody = new QWidget(splitter);
        detailLayout = new QVBoxLayout(detailBody);
        detailLayout->setAlignment(Qt::AlignTop);
        scroll = new QScrollArea(splitter);
        scroll->setWidgetResizable(true);
        scroll->setWidget(detailBody);
        splitter->addWidget(domainList);
        splitter->addWidget(scroll);
        splitter->setStretchFactor(1, 1);
        root->addWidget(splitter, 1);

        warnings = new QLabel(dialog);
        warnings->setWordWrap(true);
        warnings->setStyleSheet(QStringLiteral("color:#FFD700; padding:7px;"));
        root->addWidget(warnings);
        status = new QLabel(QStringLiteral("Настройки хранятся в пользовательском профиле DAK."), dialog);
        status->setWordWrap(true);
        status->setStyleSheet(QStringLiteral("color:#A6A6A6;"));
        root->addWidget(status);

        auto *footer = new QHBoxLayout();
        auto *resetDomain = new QPushButton(QStringLiteral("Сбросить раздел"), dialog);
        auto *resetProfile = new QPushButton(QStringLiteral("Значения по умолчанию"), dialog);
        auto *history = new QPushButton(QStringLiteral("История / откат"), dialog);
        auto *exportButton = new QPushButton(QStringLiteral("Экспорт JSON"), dialog);
        auto *importButton = new QPushButton(QStringLiteral("Импорт JSON"), dialog);
        auto *cancel = new QPushButton(QStringLiteral("Закрыть"), dialog);
        auto *apply = new QPushButton(QStringLiteral("Применить"), dialog);
        apply->setDefault(true);
        footer->addWidget(resetDomain);
        footer->addWidget(resetProfile);
        footer->addWidget(history);
        footer->addStretch(1);
        footer->addWidget(exportButton);
        footer->addWidget(importButton);
        footer->addWidget(cancel);
        footer->addWidget(apply);
        root->addLayout(footer);

        QObject::connect(search, &QLineEdit::textChanged, dialog, [this]() {
            rebuildDomainList();
            renderDomain();
        });
        QObject::connect(domainList, &QListWidget::currentRowChanged, dialog, [this](int row) {
            if (row < 0) return;
            activeDomain = domainList->item(row)->data(Qt::UserRole).toString();
            renderDomain();
        });
        QObject::connect(profileSelect, &QComboBox::currentIndexChanged, dialog, [this](int) {
            const QString next = profileSelect->currentData().toString();
            if (next == activeProfile) return;
            if (isDirty()) {
                const QMessageBox::StandardButton answer = QMessageBox::question(
                    dialog, QStringLiteral("Несохранённые изменения"),
                    QStringLiteral("Применить изменения перед переключением профиля?"),
                    QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                    QMessageBox::Yes);
                if (answer == QMessageBox::Cancel) {
                    const int oldIndex = profileSelect->findData(activeProfile);
                    profileSelect->blockSignals(true);
                    profileSelect->setCurrentIndex(oldIndex);
                    profileSelect->blockSignals(false);
                    return;
                }
                if (answer == QMessageBox::Yes && !applyDraft()) {
                    profileSelect->blockSignals(true);
                    profileSelect->setCurrentIndex(profileSelect->findData(activeProfile));
                    profileSelect->blockSignals(false);
                    return;
                }
            }
            activeProfile = next;
            settings.setValue(QStringLiteral("SettingsCenter/activeProfile"), activeProfile);
            loadProfile();
            rebuildDomainList();
            renderDomain();
        });
        QObject::connect(resetDomain, &QPushButton::clicked, dialog, [this]() { resetCurrentDomain(); });
        QObject::connect(resetProfile, &QPushButton::clicked, dialog, [this]() { resetCurrentProfile(); });
        QObject::connect(history, &QPushButton::clicked, dialog, [this]() { restorePreviousSnapshot(); });
        QObject::connect(exportButton, &QPushButton::clicked, dialog, [this]() { exportProfile(); });
        QObject::connect(importButton, &QPushButton::clicked, dialog, [this]() { importProfile(); });
        QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
        QObject::connect(apply, &QPushButton::clicked, dialog, [this]() { applyDraft(); });
    }

    QVariant profileDefaultValue(const QString &profile, const QString &id,
                                  const QVariant &fallback) const
    {
        if (profile == QStringLiteral("development")) {
            if (id == QStringLiteral("power.profile")) return QStringLiteral("Максимальная производительность");
            if (id == QStringLiteral("system.foregroundWeight")) return 85;
            if (id == QStringLiteral("system.logLevel")) return QStringLiteral("Отладка");
            if (id == QStringLiteral("applications.startupDelay")) return 5;
        } else if (profile == QStringLiteral("audio")) {
            if (id == QStringLiteral("power.profile")) return QStringLiteral("Максимальная производительность");
            if (id == QStringLiteral("system.realtime")) return true;
            if (id == QStringLiteral("system.foregroundWeight")) return 90;
            if (id == QStringLiteral("system.backgroundLimit")) return 30;
            if (id == QStringLiteral("sound.sampleRate")) return QStringLiteral("96000 Hz");
            if (id == QStringLiteral("sound.bitDepth")) return QStringLiteral("24-bit");
        } else if (profile == QStringLiteral("games")) {
            if (id == QStringLiteral("power.profile")) return QStringLiteral("Максимальная производительность");
            if (id == QStringLiteral("power.thermal")) return QStringLiteral("Производительность");
            if (id == QStringLiteral("system.foregroundWeight")) return 90;
            if (id == QStringLiteral("system.backgroundLimit")) return 35;
        } else if (profile == QStringLiteral("travel")) {
            if (id == QStringLiteral("power.profile")) return QStringLiteral("Экономия энергии");
            if (id == QStringLiteral("power.saverThreshold")) return 30;
            if (id == QStringLiteral("power.chargeLimit")) return 80;
            if (id == QStringLiteral("power.screenBattery")) return 3;
            if (id == QStringLiteral("power.sleepBattery")) return 10;
            if (id == QStringLiteral("network.vpnAutoconnect")) return true;
        } else if (profile == QStringLiteral("presentation")) {
            if (id == QStringLiteral("personalization.focusMode")) return true;
            if (id == QStringLiteral("personalization.reducedMotion")) return true;
            if (id == QStringLiteral("personalization.notifications")) return QStringLiteral("Только важные");
            if (id == QStringLiteral("personalization.quietSchedule")) return QStringLiteral("По расписанию профиля");
            if (id == QStringLiteral("accounts.workspace")) return QStringLiteral("Презентация");
        }
        return fallback;
    }

    void loadProfile()
    {
        savedValues.clear();
        draftValues.clear();
        for (const DomainSpec &domainSpec : domains) {
            for (const SettingSpec &spec : domainSpec.settings) {
                const QVariant profileDefault = profileDefaultValue(activeProfile, spec.id, spec.defaultValue);
                QVariant value = settings.value(valueKey(activeProfile, spec.id), profileDefault);
                if (!validateValue(spec, value)) value = spec.defaultValue;
                if (spec.policyLocked) value = spec.defaultValue;
                savedValues.insert(spec.id, value);
                draftValues.insert(spec.id, value);
            }
        }
        settings.setValue(QStringLiteral("SettingsCenter/activeProfile"), activeProfile);
        settings.sync();
        publishCursorSettings(
            draftValues.value(QStringLiteral("input.pointerTheme")),
            draftValues.value(QStringLiteral("input.pointerSize")));
        dak::mora::applyCursorTheme(
            draftValues.value(QStringLiteral("input.pointerTheme")).toString(),
            draftValues.value(QStringLiteral("input.pointerSize")).toInt());
    }

    bool matchesSearch(const DomainSpec &domainSpec, const SettingSpec *spec = nullptr) const
    {
        const QString query = search->text().trimmed();
        if (query.isEmpty()) return true;
        const Qt::CaseSensitivity cs = Qt::CaseInsensitive;
        if (domainSpec.title.contains(query, cs) || domainSpec.description.contains(query, cs)) return true;
        for (const QString &keyword : domainSpec.keywords) {
            if (keyword.contains(query, cs)) return true;
        }
        if (spec) {
            return spec->title.contains(query, cs) || spec->description.contains(query, cs) ||
                spec->id.contains(query, cs) || spec->impact.contains(query, cs);
        }
        for (const SettingSpec &item : domainSpec.settings) {
            if (matchesSearch(domainSpec, &item)) return true;
        }
        return false;
    }

    void rebuildDomainList()
    {
        const QString previous = activeDomain;
        domainList->clear();
        int selectedRow = 0;
        for (const DomainSpec &domainSpec : domains) {
            if (!matchesSearch(domainSpec)) continue;
            auto *item = new QListWidgetItem(domainSpec.title, domainList);
            item->setData(Qt::UserRole, domainSpec.id);
            if (domainSpec.id == previous) selectedRow = domainList->count() - 1;
        }
        if (domainList->count() > 0) domainList->setCurrentRow(selectedRow);
    }

    QString sourceLabel(const SettingSpec &spec) const
    {
        const dak_settings_candidate_t candidates[] = {
            { DAK_SETTINGS_SCOPE_POLICY, spec.policyLocked, spec.policyLocked },
            { DAK_SETTINGS_SCOPE_SYSTEM, false, true },
            { DAK_SETTINGS_SCOPE_USER_SESSION, false, true },
            { DAK_SETTINGS_SCOPE_APP_PROFILE, true, true }
        };
        dak_settings_resolution_t resolution{};
        if (!dak_settings_resolve(candidates, 4U, &resolution) || !resolution.found) {
            return QStringLiteral("Источник не определён");
        }
        if (resolution.scope == DAK_SETTINGS_SCOPE_POLICY) return QStringLiteral("Источник: политика DAK");
        const QVariant current = draftValues.value(spec.id, spec.defaultValue);
        if (current == spec.defaultValue) return QStringLiteral("Источник: значение по умолчанию");
        return QStringLiteral("Источник: профиль пользователя");
    }

    QWidget *makeControl(const SettingSpec &spec)
    {
        QWidget *control = nullptr;
        const QVariant value = draftValues.value(spec.id, spec.defaultValue);
        if (spec.kind == ValueKind::Toggle) {
            auto *box = new QCheckBox(dialog);
            box->setChecked(value.toBool());
            control = box;
            QObject::connect(box, &QCheckBox::toggled, dialog, [this, id = spec.id](bool next) {
                draftValues.insert(id, next);
                updateDirtyState();
            });
        } else if (spec.kind == ValueKind::Choice) {
            auto *combo = new QComboBox(dialog);
            combo->addItems(spec.options);
            combo->setCurrentText(value.toString());
            combo->setEnabled(!spec.policyLocked);
            control = combo;
            QObject::connect(combo, &QComboBox::currentTextChanged, dialog, [this, id = spec.id](const QString &next) {
                draftValues.insert(id, next);
                updateDirtyState();
            });
        } else if (spec.kind == ValueKind::Integer) {
            auto *spin = new QSpinBox(dialog);
            spin->setRange(spec.minimum, spec.maximum);
            spin->setSingleStep(spec.step);
            spin->setValue(value.toInt());
            control = spin;
            QObject::connect(spin, &QSpinBox::valueChanged, dialog, [this, id = spec.id](int next) {
                draftValues.insert(id, next);
                updateDirtyState();
            });
        } else {
            auto *line = new QLineEdit(value.toString(), dialog);
            line->setMaxLength(512);
            control = line;
            QObject::connect(line, &QLineEdit::textEdited, dialog, [this, id = spec.id](const QString &next) {
                draftValues.insert(id, next);
                updateDirtyState();
            });
        }
        if (spec.policyLocked) control->setEnabled(false);
        controls.insert(spec.id, control);
        return control;
    }

    void renderDomain()
    {
        controls.clear();
        while (QLayoutItem *item = detailLayout->takeAt(0)) {
            if (QWidget *widget = item->widget()) widget->deleteLater();
            delete item;
        }
        const auto found = std::find_if(domains.begin(), domains.end(), [this](const DomainSpec &item) {
            return item.id == activeDomain;
        });
        if (found == domains.end()) {
            auto *empty = new QLabel(QStringLiteral("Нет разделов по этому запросу."), detailBody);
            detailLayout->addWidget(empty);
            return;
        }

        auto *title = new QLabel(found->title, detailBody);
        QFont font = title->font();
        font.setPointSize(15);
        font.setBold(true);
        title->setFont(font);
        detailLayout->addWidget(title);
        auto *description = new QLabel(found->description, detailBody);
        description->setWordWrap(true);
        description->setStyleSheet(QStringLiteral("color:#A6A6A6;"));
        detailLayout->addWidget(description);

        int visible = 0;
        for (const SettingSpec &spec : found->settings) {
            if (!search->text().trimmed().isEmpty() && !matchesSearch(*found, &spec)) continue;
            ++visible;
            auto *card = new QGroupBox(spec.title, detailBody);
            auto *cardLayout = new QVBoxLayout(card);
            auto *descriptionLabel = new QLabel(spec.description, card);
            descriptionLabel->setWordWrap(true);
            descriptionLabel->setStyleSheet(QStringLiteral("color:#A6A6A6;"));
            cardLayout->addWidget(descriptionLabel);
            cardLayout->addWidget(makeControl(spec));
            auto *meta = new QLabel(
                scopeTitle(spec.scope) + QStringLiteral(" · ") + sourceLabel(spec) +
                QStringLiteral(" · ") + spec.impact, card);
            meta->setWordWrap(true);
            meta->setStyleSheet(QStringLiteral("color:#B9B9B9; font-size:10px;"));
            cardLayout->addWidget(meta);
            detailLayout->addWidget(card);
        }
        if (visible == 0) {
            auto *empty = new QLabel(QStringLiteral("В этом разделе нет параметров по вашему запросу."), detailBody);
            detailLayout->addWidget(empty);
        }
        detailLayout->addStretch(1);
        updateWarnings();
        updateDirtyState();
    }

    void updateWarnings()
    {
        QStringList messages;
        if (draftValues.value(QStringLiteral("power.profile")).toString() ==
                QStringLiteral("Максимальная производительность") &&
            draftValues.value(QStringLiteral("power.thermal")).toString() == QStringLiteral("Тихий")) {
            messages << QStringLiteral("Профиль производительности конфликтует с тихим охлаждением.");
        }
        if (draftValues.value(QStringLiteral("display.hdr")).toBool() &&
            draftValues.value(QStringLiteral("accessibility.highContrast")).toBool()) {
            messages << QStringLiteral("HDR и высокая контрастность могут конфликтовать по гамме и цветопередаче.");
        }
        if (!draftValues.value(QStringLiteral("network.doh")).toString().isEmpty() &&
            draftValues.value(QStringLiteral("network.dnsMode")).toString() == QStringLiteral("Автоматически")) {
            messages << QStringLiteral("DoH URL задан при автоматическом DNS; resolver не будет считаться активным.");
        }
        if (draftValues.value(QStringLiteral("system.swapMode")).toString() == QStringLiteral("Отключено") &&
            draftValues.value(QStringLiteral("system.swapMax")).toInt() > 0) {
            messages << QStringLiteral("Swap отключён, но указан ненулевой размер.");
        }
        warnings->setText(messages.join(QStringLiteral("\n")));
        warnings->setVisible(!messages.isEmpty());
    }

    bool isDirty() const
    {
        return draftValues != savedValues;
    }

    void updateDirtyState()
    {
        status->setText(isDirty()
            ? QStringLiteral("Есть несохранённые изменения · значения пока не применены.")
            : QStringLiteral("Профиль сохранён локально · системные провайдеры не задействованы."));
        updateWarnings();
    }

    void resetCurrentDomain()
    {
        const auto found = std::find_if(domains.begin(), domains.end(), [this](const DomainSpec &item) {
            return item.id == activeDomain;
        });
        if (found == domains.end()) return;
        for (const SettingSpec &spec : found->settings) draftValues.insert(spec.id, spec.defaultValue);
        renderDomain();
        status->setText(QStringLiteral("Раздел сброшен в черновике. Нажмите «Применить»."));
    }

    void resetCurrentProfile()
    {
        if (QMessageBox::question(dialog, QStringLiteral("Сброс профиля"),
            QStringLiteral("Вернуть все параметры текущего профиля к значениям по умолчанию?")) != QMessageBox::Yes) return;
        for (const DomainSpec &domainSpec : domains) {
            for (const SettingSpec &spec : domainSpec.settings) draftValues.insert(spec.id, spec.defaultValue);
        }
        renderDomain();
        status->setText(QStringLiteral("Все параметры сброшены в черновике. Нажмите «Применить»."));
    }

    bool validateDraft(QString *error) const
    {
        for (const DomainSpec &domainSpec : domains) {
            for (const SettingSpec &spec : domainSpec.settings) {
                const QVariant value = draftValues.value(spec.id, spec.defaultValue);
                if (!validateValue(spec, value)) {
                    if (error) *error = QStringLiteral("Недопустимое значение: ") + spec.title;
                    return false;
                }
                if (spec.policyLocked && value != spec.defaultValue) {
                    if (error) *error = QStringLiteral("Параметр заблокирован политикой: ") + spec.title;
                    return false;
                }
            }
        }
        return true;
    }

    bool applyDraft()
    {
        QString error;
        if (!validateDraft(&error)) {
            QMessageBox::warning(dialog, QStringLiteral("Проверка настроек"), error);
            return false;
        }
        if (!isDirty()) {
            status->setText(QStringLiteral("Нет изменений для сохранения."));
            return true;
        }

        QJsonArray history;
        const QByteArray oldHistory = settings.value(historyKey(activeProfile)).toByteArray();
        if (!oldHistory.isEmpty()) {
            const QJsonDocument parsed = QJsonDocument::fromJson(oldHistory);
            if (parsed.isArray()) history = parsed.array();
        }
        QJsonObject snapshot;
        snapshot.insert(QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
        snapshot.insert(QStringLiteral("values"), valuesToJson(savedValues));
        history.append(snapshot);
        while (history.size() > 20) history.removeAt(0);
        settings.setValue(historyKey(activeProfile), QJsonDocument(history).toJson(QJsonDocument::Compact));

        for (auto it = draftValues.constBegin(); it != draftValues.constEnd(); ++it) {
            settings.setValue(valueKey(activeProfile, it.key()), it.value());
        }
        settings.setValue(QStringLiteral("SettingsCenter/activeProfile"), activeProfile);
        settings.sync();
        if (settings.status() != QSettings::NoError) {
            QMessageBox::critical(dialog, QStringLiteral("Сохранение настроек"),
                QStringLiteral("Не удалось записать профиль. Проверьте права пользователя и свободное место."));
            return false;
        }
        savedValues = draftValues;
        publishCursorSettings(
            draftValues.value(QStringLiteral("input.pointerTheme")),
            draftValues.value(QStringLiteral("input.pointerSize")));
        dak::mora::applyCursorTheme(
            draftValues.value(QStringLiteral("input.pointerTheme")).toString(),
            draftValues.value(QStringLiteral("input.pointerSize")).toInt());
        renderDomain();
        status->setText(QStringLiteral("Профиль сохранён. Тема и размер курсора применены внутри нативной Mora; системные драйверы и compositor не изменялись."));
        return true;
    }

    void restorePreviousSnapshot()
    {
        const QByteArray raw = settings.value(historyKey(activeProfile)).toByteArray();
        const QJsonDocument parsed = QJsonDocument::fromJson(raw);
        if (!parsed.isArray() || parsed.array().isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("История настроек"), QStringLiteral("Для этого профиля нет сохранённых снимков."));
            return;
        }
        QStringList choices;
        for (int index = 0; index < parsed.array().size(); ++index) {
            const QJsonObject item = parsed.array().at(index).toObject();
            const QString createdAt = item.value(QStringLiteral("createdAt")).toString();
            choices.append(QStringLiteral("%1 · %2").arg(index + 1).arg(createdAt));
        }
        bool accepted = false;
        const QString selected = QInputDialog::getItem(dialog, QStringLiteral("История настроек"),
            QStringLiteral("Выберите снимок для предпросмотра:"), choices,
            choices.size() - 1, false, &accepted);
        if (!accepted) return;
        const int snapshotIndex = choices.indexOf(selected);
        if (snapshotIndex < 0) return;
        const QJsonObject snapshot = parsed.array().at(snapshotIndex).toObject();
        const QJsonObject values = snapshot.value(QStringLiteral("values")).toObject();
        for (const DomainSpec &domainSpec : domains) {
            for (const SettingSpec &spec : domainSpec.settings) {
                if (!values.contains(spec.id)) continue;
                const QVariant next = values.value(spec.id).toVariant();
                if (!validateValue(spec, next)) {
                    QMessageBox::warning(dialog, QStringLiteral("История настроек"), QStringLiteral("Снимок содержит некорректное значение: ") + spec.title);
                    return;
                }
                draftValues.insert(spec.id, next);
            }
        }
        renderDomain();
        status->setText(QStringLiteral("Предпросмотр восстановления загружен. Нажмите «Применить», чтобы сохранить его."));
    }

    void exportProfile()
    {
        const QString path = QFileDialog::getSaveFileName(dialog, QStringLiteral("Экспорт настроек"),
            QStringLiteral("dak-settings-") + activeProfile + QStringLiteral(".json"),
            QStringLiteral("JSON (*.json)"));
        if (path.isEmpty()) return;
        QJsonObject document;
        document.insert(QStringLiteral("schema"), QStringLiteral("dak.settings-center.profile.v1"));
        document.insert(QStringLiteral("version"), 1);
        document.insert(QStringLiteral("profile"), activeProfile);
        document.insert(QStringLiteral("values"), valuesToJson(draftValues));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            QMessageBox::warning(dialog, QStringLiteral("Экспорт"), file.errorString());
            return;
        }
        file.write(QJsonDocument(document).toJson(QJsonDocument::Indented));
        file.close();
        status->setText(QStringLiteral("Экспортирован переносимый JSON-профиль: ") + path);
    }

    void importProfile()
    {
        const QString path = QFileDialog::getOpenFileName(dialog, QStringLiteral("Импорт настроек"),
            QString(), QStringLiteral("JSON (*.json)"));
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(dialog, QStringLiteral("Импорт"), file.errorString());
            return;
        }
        if (file.size() > 256 * 1024) {
            QMessageBox::warning(dialog, QStringLiteral("Импорт"), QStringLiteral("Файл превышает лимит 256 KiB."));
            return;
        }
        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            QMessageBox::warning(dialog, QStringLiteral("Импорт"), QStringLiteral("Файл не является корректным JSON."));
            return;
        }

        const QJsonObject root = document.object();
        const QString schema = root.value(QStringLiteral("schema")).toString();
        QString importedProfile = activeProfile;
        QJsonObject values;
        if (schema == QStringLiteral("dak.settings-center.profile.v1") &&
            root.value(QStringLiteral("version")).toInt() == 1 &&
            root.value(QStringLiteral("values")).isObject()) {
            importedProfile = root.value(QStringLiteral("profile")).toString();
            values = root.value(QStringLiteral("values")).toObject();
        } else if (schema == QStringLiteral("dak.settings-center.v1") &&
                   root.value(QStringLiteral("version")).toInt() == 1 &&
                   root.value(QStringLiteral("profiles")).isObject()) {
            importedProfile = root.value(QStringLiteral("activeProfile")).toString();
            const QJsonObject profiles = root.value(QStringLiteral("profiles")).toObject();
            if (!profiles.value(importedProfile).isObject()) {
                QMessageBox::warning(dialog, QStringLiteral("Импорт"), QStringLiteral("В файле нет активного профиля."));
                return;
            }
            values = profiles.value(importedProfile).toObject();
        } else {
            QMessageBox::warning(dialog, QStringLiteral("Импорт"),
                QStringLiteral("Схема файла не поддерживается. Используйте переносимый DAK Settings JSON."));
            return;
        }

        if (!profileIds().contains(importedProfile)) {
            QMessageBox::warning(dialog, QStringLiteral("Импорт"),
                QStringLiteral("Идентификатор профиля не поддерживается: ") + importedProfile);
            return;
        }

        QHash<QString, QVariant> imported;
        for (const DomainSpec &domainSpec : domains) {
            for (const SettingSpec &spec : domainSpec.settings) {
                QVariant value = settings.value(valueKey(importedProfile, spec.id),
                    profileDefaultValue(importedProfile, spec.id, spec.defaultValue));
                if (!validateValue(spec, value) || spec.policyLocked) value = spec.defaultValue;
                imported.insert(spec.id, value);
            }
        }
        int skipped = 0;
        for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
            const auto spec = std::find_if(domains.cbegin(), domains.cend(), [&it](const DomainSpec &domainSpec) {
                return std::any_of(domainSpec.settings.cbegin(), domainSpec.settings.cend(),
                    [&it](const SettingSpec &item) { return item.id == it.key(); });
            });
            if (spec == domains.cend()) {
                ++skipped;
                continue;
            }
            const auto setting = std::find_if(spec->settings.cbegin(), spec->settings.cend(),
                [&it](const SettingSpec &item) { return item.id == it.key(); });
            QVariant value = it.value().toVariant();
            if (it.key() == QStringLiteral("power.profile")) {
                const QString source = value.toString();
                if (source == QStringLiteral("saver")) value = QStringLiteral("Экономия энергии");
                else if (source == QStringLiteral("balanced")) value = QStringLiteral("Сбалансированный");
                else if (source == QStringLiteral("performance")) value = QStringLiteral("Максимальная производительность");
            } else if (it.key() == QStringLiteral("personalization.locale")) {
                const QString source = value.toString();
                if (source == QStringLiteral("ru-RU")) value = QStringLiteral("Русский");
                else if (source == QStringLiteral("zh-CN")) value = QStringLiteral("简体中文");
            } else if (it.key() == QStringLiteral("personalization.density")) {
                const QString source = value.toString();
                if (source == QStringLiteral("comfortable")) value = QStringLiteral("Комфортная");
                else if (source == QStringLiteral("compact")) value = QStringLiteral("Компактная");
            }

            if (setting == spec->settings.cend() || !validateValue(*setting, value) ||
                (setting->policyLocked && value != setting->defaultValue)) {
                QMessageBox::warning(dialog, QStringLiteral("Импорт"),
                    QStringLiteral("Значение не прошло проверку: ") + it.key());
                return;
            }
            imported.insert(it.key(), value);
        }

        activeProfile = importedProfile;
        const int profileIndex = profileSelect->findData(activeProfile);
        if (profileIndex >= 0) {
            profileSelect->blockSignals(true);
            profileSelect->setCurrentIndex(profileIndex);
            profileSelect->blockSignals(false);
        }
        loadProfile();
        draftValues = imported;
        renderDomain();
        status->setText(QStringLiteral("Импорт проверен. Параметры перенесены в черновик профиля «") +
            profileTitle(activeProfile) + QStringLiteral("». Пропущено неподдерживаемых параметров: ") +
            QString::number(skipped) + QStringLiteral(". Нажмите «Применить»."));
    }
};

SettingsCenterDialog::SettingsCenterDialog(QWidget *parent)
    : QDialog(parent), impl_(std::make_unique<Impl>(this))
{
}

SettingsCenterDialog::~SettingsCenterDialog() = default;
