// DAK native host desktop — authored and maintained by Ivan-VHS.
// Qt windows are managed by the host OS; this is not the DAK kernel compositor.
#include <QApplication>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QFileInfo>
#include <QFontDatabase>
#include <QDirIterator>
#include <QSet>
#include <QStringList>
#include <QCoreApplication>
#include <QMessageBox>
#include <QProcess>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QLocale>
#include <QGridLayout>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QShortcut>
#include <QScreen>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QSizePolicy>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVector>
#include <QVBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QStatusBar>
#include <QStyle>
#include <QTextBrowser>
#include <QWidget>
#include <QPushButton>
#include <QMenu>
#include <QAction>
#include <QSystemTrayIcon>
#include "reaper_policy.h"

#include <algorithm>
#include <cmath>

#ifndef DAK_DESKTOP_CATALOG_PATH
#define DAK_DESKTOP_CATALOG_PATH "mora/apps.json"
#endif
#ifndef DAK_DESKTOP_THEME_PATH
#define DAK_DESKTOP_THEME_PATH "mora/theme.json"
#endif

namespace {

QString resolveMoraAsset(const QString& fileName, const QString& configuredPath)
{
    const QString appDirectory = QCoreApplication::applicationDirPath();
    const QStringList candidates{
        QDir(appDirectory).filePath(QStringLiteral("../share/duck/mora/") + fileName),
        QDir(appDirectory).filePath(QStringLiteral("mora/") + fileName),
        QDir(QDir::currentPath()).filePath(QStringLiteral("mora/") + fileName),
        configuredPath
    };
    for (const QString& candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.isFile()) return info.canonicalFilePath();
    }
    return configuredPath;
}

int loadDuckFoundryFonts()
{
    QStringList roots;
#ifdef DAK_MORA_FONT_DIR
    roots.append(QStringLiteral(DAK_MORA_FONT_DIR));
#endif
    roots.append(QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("../share/fonts/duck-foundry-150")));
    roots.append(QDir(QStandardPaths::writableLocation(QStandardPaths::FontsLocation))
        .filePath(QStringLiteral("Duck Foundry 150")));
    roots.append(QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation))
        .filePath(QStringLiteral("fonts/duck-foundry-150")));
    roots.append(QStringLiteral("/usr/share/fonts/duck-foundry-150"));
    roots.append(QStringLiteral("/usr/local/share/fonts/duck-foundry-150"));

    QSet<QString> visited;
    int loaded = 0;
    for (const QString& root : roots) {
        if (!QDir(root).exists()) continue;

        QDirIterator files(
            root,
            QStringList{QStringLiteral("*.ttf"), QStringLiteral("*.otf")},
            QDir::Files,
            QDirIterator::Subdirectories
        );
        while (files.hasNext()) {
            const QString path = QFileInfo(files.next()).canonicalFilePath();
            if (path.isEmpty() || visited.contains(path)) continue;
            visited.insert(path);
            if (QFontDatabase::addApplicationFont(path) >= 0) ++loaded;
        }
    }
    return loaded;
}

QColor kPage("#050505");
QColor kSurface("#141414");
QColor kRaised("#1F1F1F");
QColor kText("#FFFFFF");
QColor kSecondary("#E4E4E4");
QColor kMuted("#B8B8B8");
QColor kBrand("#FFD600");
QColor kBrandHover("#FFE66E");
QColor kBorder("#3A3A3A");
QColor kSelection("#514400");

struct DesktopVisualProfile {
    QString id;
    QString label;
    QString description;
    QColor page, surface, raised, text, secondary, muted, brand, brandHover, border, selection;
    QString fontFamily;
    QString backdrop;
    int windowRadius = 16;
    int controlRadius = 10;
    int controlPadding = 9;
    int fontSize = 10;
};

QString kActiveVisualProfile = QStringLiteral("noir");
QList<DesktopVisualProfile> kDesktopVisualProfiles;
bool kVisualProfileRegistryLoaded = false;

QList<DesktopVisualProfile> builtInDesktopVisualProfiles()
{
    return {
        {QStringLiteral("noir"), QStringLiteral("NOIR · По умолчанию"),
         QStringLiteral("Графит, белый и сигнальный жёлтый."),
         QColor("#050505"), QColor("#141414"), QColor("#1F1F1F"), QColor("#FFFFFF"),
         QColor("#E4E4E4"), QColor("#B8B8B8"), QColor("#FFD600"), QColor("#FFE66E"),
         QColor("#626262"), QColor("#514400"), QStringLiteral("Segoe UI"), QStringLiteral("noir"),
         16, 10, 9, 10},
        {QStringLiteral("light"), QStringLiteral("LIGHT · Светлый"),
         QStringLiteral("Чистая светлая рабочая среда с жёлтым акцентом."),
         QColor("#F3F2ED"), QColor("#FFFFFF"), QColor("#E8E6DE"), QColor("#171717"),
         QColor("#3B3B3B"), QColor("#626262"), QColor("#D6B500"), QColor("#F0D347"),
         QColor("#8D8A80"), QColor("#FFF1A8"), QStringLiteral("Lato"), QStringLiteral("light"),
         18, 12, 10, 10},
        {QStringLiteral("studio"), QStringLiteral("STUDIO · Творчество"),
         QStringLiteral("Глубокие поверхности для медиа и визуальных задач."),
         QColor("#080808"), QColor("#151515"), QColor("#242424"), QColor("#FFFFFF"),
         QColor("#E8E8E8"), QColor("#B0B0B0"), QColor("#FFD600"), QColor("#FFE66E"),
         QColor("#646464"), QColor("#4A3D00"), QStringLiteral("Lato"), QStringLiteral("wave"),
         14, 8, 8, 10},
        {QStringLiteral("dev"), QStringLiteral("DEV · Разработка"),
         QStringLiteral("Плотная сетка, моноширинная типографика и точные панели."),
         QColor("#090B0A"), QColor("#111513"), QColor("#202722"), QColor("#F0F4F1"),
         QColor("#D1DAD3"), QColor("#A0AAA3"), QColor("#E8CB4A"), QColor("#F4DE7B"),
         QColor("#687369"), QColor("#2E3C1B"), QStringLiteral("DejaVu Sans Mono"), QStringLiteral("grid"),
         8, 4, 6, 9},
        {QStringLiteral("gaming"), QStringLiteral("GAMING · Игры"),
         QStringLiteral("Крупные контролы и выразительные игровые поверхности."),
         QColor("#070707"), QColor("#111111"), QColor("#201C0A"), QColor("#FFFFFF"),
         QColor("#EFEFEF"), QColor("#BDBDBD"), QColor("#FFD600"), QColor("#FFEA66"),
         QColor("#626262"), QColor("#453600"), QStringLiteral("Segoe UI"), QStringLiteral("slash"),
         19, 14, 11, 10},
        {QStringLiteral("retro"), QStringLiteral("RETRO · Классика"),
         QStringLiteral("Монохромная терминальная эстетика и мягкие scanlines."),
         QColor("#090905"), QColor("#151305"), QColor("#28210B"), QColor("#F5EAB8"),
         QColor("#E0D293"), QColor("#BBAE76"), QColor("#FFD84D"), QColor("#FFE98A"),
         QColor("#786A37"), QColor("#43370E"), QStringLiteral("Courier New"), QStringLiteral("scanline"),
         3, 2, 5, 9}
    };
}

const DesktopVisualProfile* findDesktopVisualProfile(const QString& id)
{
    const auto it = std::find_if(kDesktopVisualProfiles.cbegin(), kDesktopVisualProfiles.cend(),
        [&id](const DesktopVisualProfile& profile) { return profile.id == id; });
    return it == kDesktopVisualProfiles.cend() ? nullptr : &(*it);
}

void applyVisualProfileTokens(const QString& id)
{
    const DesktopVisualProfile* profile = findDesktopVisualProfile(id);
    if (!profile) return;
    kActiveVisualProfile = profile->id;
    kPage = profile->page; kSurface = profile->surface; kRaised = profile->raised;
    kText = profile->text; kSecondary = profile->secondary; kMuted = profile->muted;
    kBrand = profile->brand; kBrandHover = profile->brandHover;
    kBorder = profile->border; kSelection = profile->selection;
}

QString visualProfileOverrides(const DesktopVisualProfile& profile)
{
    QString overrides = QStringLiteral(
        "\nQWidget { font-family: \"%1\"; font-size: %2pt; }\n"
        "QFrame#panel { border-radius: %3px; }\n"
        "QFrame#softPanel { border-radius: %4px; }\n"
        "QPushButton { border-radius: %5px; padding: %6px %7px; }\n"
        "QLineEdit, QComboBox { border-radius: %8px; padding: %6px %7px; }\n"
    ).arg(profile.fontFamily).arg(profile.fontSize).arg(profile.windowRadius)
     .arg(std::max(3, profile.windowRadius - 2)).arg(profile.controlRadius)
     .arg(profile.controlPadding).arg(profile.controlPadding + 3).arg(profile.controlRadius);

    if (profile.id == QStringLiteral("light")) {
        overrides += QStringLiteral(
            "QLabel[role=\"eyebrow\"] { color: #6D5600; }\n"
            "QHeaderView::section { color: #6D5600; }\n"
            "QPushButton:hover { border-color: #6D5600; }\n"
            "QPushButton:focus, QLineEdit:focus, QComboBox:focus { border: 2px solid #6D5600; }\n"
            "QFrame#panel, QFrame#softPanel, QLineEdit, QComboBox { border-color: #8D8A80; }\n"
        );
    }
    return overrides;
}

QString appWindowStyleSheet()
{
    return QString::fromUtf8(R"(
        QMainWindow { background: #050505; color: #FFFFFF; }
        QWidget { color: #FFFFFF; font-family: "Segoe UI"; font-size: 10pt; }
        QFrame#panel { background: #101010; border: 1px solid #343434; border-radius: 16px; }
        QLabel[role="muted"] { color: #A6A6A6; }
        QLabel[role="eyebrow"] { color: #FFD700; font-size: 8pt; font-weight: 700; letter-spacing: 1px; }
        QPushButton { color: #FFFFFF; background: #171717; border: 1px solid #343434; border-radius: 10px; padding: 9px 14px; }
        QPushButton:hover { border-color: #FFD700; background: #2B2200; }
        QPushButton:focus { border: 2px solid #FFE6A3; }
        QPlainTextEdit, QTreeWidget { background: #101010; color: #FFFFFF; border: 1px solid #343434; border-radius: 10px; padding: 8px; selection-background-color: #2B2200; }
        QHeaderView::section { background: #171717; color: #FFD700; border: 0; padding: 7px; }
    )");
}


void loadThemeTokens()
{
    kDesktopVisualProfiles = builtInDesktopVisualProfiles();
    kVisualProfileRegistryLoaded = false;
    QFile file(resolveMoraAsset(QStringLiteral("theme.json"), QString::fromUtf8(DAK_DESKTOP_THEME_PATH)));
    if (!file.open(QIODevice::ReadOnly)) return;

    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return;

    const QJsonObject palette = document.object()
        .value("palettes").toObject().value("DAK").toObject();

    auto readColor = [&palette](const char* key, QColor& target) {
        const QColor candidate(palette.value(QLatin1String(key)).toString());
        if (candidate.isValid()) target = candidate;
    };
    readColor("page", kPage);
    readColor("surface", kSurface);
    readColor("elevated", kRaised);
    readColor("text", kText);
    readColor("secondary", kSecondary);
    readColor("muted", kMuted);
    readColor("brand", kBrand);
    readColor("brandHover", kBrandHover);
    readColor("border", kBorder);
    readColor("selection", kSelection);

    const QJsonArray profileEntries = document.object().value("visualProfiles").toArray();
    QList<DesktopVisualProfile> parsedProfiles;
    for (const QJsonValue& value : profileEntries) {
        if (!value.isObject()) continue;
        const QJsonObject object = value.toObject();
        const QJsonObject colors = object.value("palette").toObject();
        DesktopVisualProfile profile;
        profile.id = object.value("id").toString();
        profile.label = object.value("label").toString();
        profile.description = object.value("description").toString();
        profile.page = QColor(colors.value("page").toString());
        profile.surface = QColor(colors.value("surface").toString());
        profile.raised = QColor(colors.value("raised").toString());
        profile.text = QColor(colors.value("text").toString());
        profile.secondary = QColor(colors.value("secondary").toString());
        profile.muted = QColor(colors.value("muted").toString());
        profile.brand = QColor(colors.value("brand").toString());
        profile.brandHover = QColor(colors.value("brandHover").toString());
        profile.border = QColor(colors.value("border").toString());
        profile.selection = QColor(colors.value("selection").toString());
        profile.fontFamily = object.value("fontFamily").toString(QStringLiteral("Segoe UI"));
        profile.backdrop = object.value("backdrop").toString(QStringLiteral("noir"));
        profile.windowRadius = object.value("windowRadius").toInt(16);
        profile.controlRadius = object.value("controlRadius").toInt(10);
        profile.controlPadding = object.value("controlPadding").toInt(9);
        profile.fontSize = object.value("fontSize").toInt(10);
        const bool validColors = profile.page.isValid() && profile.surface.isValid()
            && profile.raised.isValid() && profile.text.isValid()
            && profile.secondary.isValid() && profile.muted.isValid()
            && profile.brand.isValid() && profile.brandHover.isValid()
            && profile.border.isValid() && profile.selection.isValid();
        if (profile.id.isEmpty() || profile.label.isEmpty() || !validColors) continue;
        if (profile.windowRadius < 0 || profile.windowRadius > 32
            || profile.controlRadius < 0 || profile.controlRadius > 24
            || profile.controlPadding < 0 || profile.controlPadding > 24
            || profile.fontSize < 8 || profile.fontSize > 18) continue;
        parsedProfiles.push_back(profile);
    }
    if (parsedProfiles.size() == 6) {
        kDesktopVisualProfiles = parsedProfiles;
        kVisualProfileRegistryLoaded = true;
    }
}

QString applyThemeTokens(QString style)
{
    const QList<QPair<QString, QString>> replacements{
        {"#050505", "@@MORA_PAGE@@"},
        {"#101010", "@@MORA_SURFACE@@"},
        {"#171717", "@@MORA_RAISED@@"},
        {"#FFFFFF", "@@MORA_TEXT@@"},
        {"#E5E5E5", "@@MORA_SECONDARY@@"},
        {"#A6A6A6", "@@MORA_MUTED@@"},
        {"#FFD700", "@@MORA_BRAND@@"},
        {"#FFE6A3", "@@MORA_BRAND_HOVER@@"},
        {"#343434", "@@MORA_BORDER@@"},
        {"#2B2200", "@@MORA_SELECTION@@"}
    };
    for (const auto& replacement : replacements) {
        style.replace(replacement.first, replacement.second);
    }
    style.replace("@@MORA_PAGE@@", kPage.name(QColor::HexRgb));
    style.replace("@@MORA_SURFACE@@", kSurface.name(QColor::HexRgb));
    style.replace("@@MORA_RAISED@@", kRaised.name(QColor::HexRgb));
    style.replace("@@MORA_TEXT@@", kText.name(QColor::HexRgb));
    style.replace("@@MORA_SECONDARY@@", kSecondary.name(QColor::HexRgb));
    style.replace("@@MORA_MUTED@@", kMuted.name(QColor::HexRgb));
    style.replace("@@MORA_BRAND@@", kBrand.name(QColor::HexRgb));
    style.replace("@@MORA_BRAND_HOVER@@", kBrandHover.name(QColor::HexRgb));
    style.replace("@@MORA_BORDER@@", kBorder.name(QColor::HexRgb));
    style.replace("@@MORA_SELECTION@@", kSelection.name(QColor::HexRgb));
    return style;
}

struct AppInfo {
    QString id;
    QString name;
    QString category;
    QString maturity;
};

QString categoryName(const QString& category)
{
    static const QHash<QString, QString> names{
        {"audio", "Аудио"},
        {"photos", "Изображения"},
        {"finance", "Финансы"},
        {"automation", "Автоматизация"},
        {"compass", "Компас"},
        {"games", "Игры"},
        {"devices", "Устройства"},
        {"system", "Система"},
        {"productivity", "Работа"},
        {"files", "Файлы"},
        {"multimedia", "Медиа"},
        {"privacy", "Приватность"},
        {"journal", "Дневник"},
        {"notes", "Заметки"},
        {"knowledge", "Знания"},
        {"navigation", "Навигация"},
        {"gaming", "Игры"},
        {"compatibility", "Совместимость"},
        {"creative", "Творчество"},
        {"security", "Безопасность"},
        {"recovery", "Восстановление"},
        {"workspace", "Рабочее место"},
        {"provenance", "Достоверность"},
        {"application_catalogue", "Каталог"},
        {"ecosystem", "Инструменты"}
    };
    return names.value(category, category.isEmpty() ? "Приложение" : category);
}

QString categoryGlyph(const QString& category)
{
    if (category == "files") return "▱";
    if (category == "notes" || category == "knowledge") return "▤";
    if (category == "audio") return "∿";
    if (category == "games" || category == "gaming") return "⌘";
    if (category == "devices") return "⌁";
    if (category == "system" || category == "security") return "✳";
    if (category == "finance") return "₴";
    if (category == "automation") return "ϟ";
    if (category == "photos" || category == "multimedia") return "◒";
    if (category == "creative") return "◇";
    return "◈";
}

QString maturityText(const QString& maturity)
{
    if (maturity.isEmpty() || maturity == "implemented_local_catalog") {
        return "Карточка каталога";
    }
    if (maturity.contains("partial")) return "Частичная интеграция";
    if (maturity.contains("planned")) return "В плане";
    if (maturity.contains("specified")) return "Спецификация";
    return "Локальная панель";
}


struct EcosystemLaunchPlan {
    bool ready = false;
    QString displayName;
    QString program;
    QStringList arguments;
    QString workingDirectory;
    QString explanation;
};

class EcosystemWorkbenchLauncher final {
public:
    static bool supports(const QString& id)
    {
        return id == "reaper-workbench"
            || id == "pytyliki-workbench"
            || id == "oplague-workbench"
            || id == "ventusample-workbench";
    }

    static EcosystemLaunchPlan resolve(const QString& id)
    {
        EcosystemLaunchPlan plan;
        if (!supports(id)) {
            plan.explanation = "Этот элемент не является разрешённой рабочей станцией экосистемы.";
            return plan;
        }

        const QString root = repositoryRoot();
        if (root.isEmpty()) {
            plan.explanation = "Корень DAK не найден. Откройте Mora из полного checkout DAK или из его распакованного релизного каталога.";
            return plan;
        }

        if (id == "reaper-workbench") {
            plan.displayName = "Reaper Studio";
            const QString project = trustedDirectory(root, "projects/reaper");
            if (project.isEmpty()
                || trustedFile(root, "projects/reaper/pyproject.toml", false).isEmpty()
                || trustedFile(root, "projects/reaper/reaper/__main__.py", false).isEmpty()) {
                plan.explanation = "Исходник Reaper не найден в закреплённом каталоге projects/reaper.";
                return plan;
            }
            QStringList prefix;
            const QString interpreter = pythonInterpreter(prefix);
            if (interpreter.isEmpty()) {
                plan.explanation = "Python не найден в PATH. Upstream Reaper указывает Python 3.10–3.12; Mora не устанавливает интерпретатор и не проверяет его minor-версию.";
                return plan;
            }
            plan.program = interpreter;
            plan.arguments = prefix;
            plan.arguments << "-m" << "reaper.desktop";
            plan.workingDirectory = project;
            plan.ready = true;
            plan.explanation = "Reaper Studio найден. Запуск будет выполнен в отдельном пользовательском процессе хостовой ОС.";
            return plan;
        }

        if (id == "oplague-workbench") {
            plan.displayName = "OPlague";
            const QString project = trustedDirectory(root, "projects/oplague");
            const QString entry = trustedFile(root, "projects/oplague/oplague_app.py", false);
            if (project.isEmpty() || entry.isEmpty()) {
                plan.explanation = "Исходник OPlague не найден в закреплённом каталоге projects/oplague.";
                return plan;
            }
            QStringList prefix;
            const QString interpreter = pythonInterpreter(prefix);
            if (interpreter.isEmpty()) {
                plan.explanation = "Python или Tk не найдены. Upstream OPlague указывает Python 3.10–3.12; Mora не устанавливает зависимости и не проверяет minor-версию Python.";
                return plan;
            }
            plan.program = interpreter;
            plan.arguments = prefix;
            plan.arguments << entry;
            plan.workingDirectory = project;
            plan.ready = true;
            plan.explanation = "OPlague найден. Его операции остаются пользовательскими и read-only по отношению к устройствам и драйверам.";
            return plan;
        }

        if (id == "pytyliki-workbench") {
            plan.displayName = "Pytyliki";
#if defined(Q_OS_WIN)
            const QStringList candidates{
                "release/bin/pytyliki-gui.exe",
                "build/release/build/pytyliki/Release/pytyliki-gui.exe",
                "build/release/build/pytyliki/pytyliki-gui.exe",
                "projects/pytyliki/build/Release/pytyliki-gui.exe",
                "projects/pytyliki/build/Debug/pytyliki-gui.exe",
                "projects/pytyliki/build/pytyliki-gui.exe"
            };
            for (const QString& candidate : candidates) {
                const QString executable = trustedFile(root, candidate, true);
                if (executable.isEmpty()) continue;
                plan.program = executable;
                plan.workingDirectory = QFileInfo(executable).absolutePath();
                plan.ready = true;
                plan.explanation = "Нативная Win32-версия Pytyliki найдена. Сборка и запуск выполняются только по явному действию пользователя.";
                return plan;
            }
            plan.explanation = "Исходник Pytyliki подключён, но pytyliki-gui.exe не найден. Нужна отдельная сборка Win32 GUI; CLI не выдаётся за графическое приложение.";
#else
            plan.explanation = "В текущем upstream Pytyliki графическая цель pytyliki-gui собирается только для Windows. C11 CLI доступен отдельно и не подменяет рабочее окно.";
#endif
            return plan;
        }

        if (id == "ventusample-workbench") {
            plan.displayName = "VentuSample";
            const QStringList candidates{
                "release/bin/VentuSample",
                "release/bin/VentuSample.exe",
                "build/release/payload/DAK/release/bin/VentuSample",
                "build/release/payload/DAK/release/bin/VentuSample.exe",
                "build/release/build/ventusample/VentuSample",
                "build/release/build/ventusample/VentuSample.exe",
                "projects/ventusample/build/VentuSample",
                "projects/ventusample/build/VentuSample.exe",
                "projects/ventusample/build/Release/VentuSample.exe",
                "projects/ventusample/build/Debug/VentuSample.exe"
            };
            for (const QString& candidate : candidates) {
                const QString executable = trustedFile(root, candidate, true);
                if (executable.isEmpty()) continue;
                plan.program = executable;
                plan.workingDirectory = QFileInfo(executable).absolutePath();
                plan.ready = true;
                plan.explanation = "Нативная сборка VentuSample найдена. Обработка остаётся offline-first; доступ к аудиоустройствам этой кнопкой не предоставляется.";
                return plan;
            }
            plan.explanation = "Исходник VentuSample подключён, но готовый Qt 6 executable не найден. Mora не запускает сборку автоматически.";
            return plan;
        }

        return plan;
    }

    static bool start(const EcosystemLaunchPlan& plan, qint64* processId, QString* error)
    {
        if (!plan.ready || plan.program.isEmpty()) {
            if (error) *error = plan.explanation;
            return false;
        }
        if (!QFileInfo(plan.program).isExecutable()) {
            if (error) *error = "Исполняемый файл больше недоступен или не имеет права на запуск. Обновите статус рабочей станции.";
            return false;
        }
        if (!QProcess::startDetached(plan.program, plan.arguments, plan.workingDirectory, processId)) {
            if (error) *error = "Хостовая ОС не смогла создать отдельный процесс приложения.";
            return false;
        }
        return true;
    }

private:
    static QString repositoryRoot()
    {
        const QStringList seeds{
            QCoreApplication::applicationDirPath(),
            QDir::currentPath()
        };
        for (const QString& seed : seeds) {
            QDir directory(seed);
            if (!directory.exists()) continue;
            for (int depth = 0; depth < 10; ++depth) {
                const QString manifest = directory.filePath("federation/repositories.v1.json");
                const QString modules = directory.filePath(".gitmodules");
                if (QFileInfo(manifest).isFile() && QFileInfo(modules).isFile()) {
                    return directory.canonicalPath();
                }
                if (!directory.cdUp()) break;
            }
        }
        return {};
    }

    static bool isBelowRoot(const QString& root, const QString& candidate)
    {
        const QString canonicalRoot = QDir::cleanPath(QFileInfo(root).canonicalFilePath());
        const QString canonicalCandidate = QDir::cleanPath(QFileInfo(candidate).canonicalFilePath());
        if (canonicalRoot.isEmpty() || canonicalCandidate.isEmpty()) return false;

        QString prefix = canonicalRoot;
        if (!prefix.endsWith(QDir::separator())) prefix += QDir::separator();
#if defined(Q_OS_WIN)
        return canonicalCandidate.startsWith(prefix, Qt::CaseInsensitive);
#else
        return canonicalCandidate.startsWith(prefix, Qt::CaseSensitive);
#endif
    }

    static QString trustedDirectory(const QString& root, const QString& relative)
    {
        const QFileInfo info(QDir(root).filePath(relative));
        if (!info.isDir() || info.isSymLink()) return {};
        const QString canonical = info.canonicalFilePath();
        return isBelowRoot(root, canonical) ? canonical : QString{};
    }

    static QString trustedFile(const QString& root, const QString& relative, bool executable)
    {
        const QFileInfo info(QDir(root).filePath(relative));
        if (!info.isFile() || info.isSymLink()) return {};
        const QString canonical = info.canonicalFilePath();
        if (!isBelowRoot(root, canonical)) return {};
        if (executable && !QFileInfo(canonical).isExecutable()) return {};
        return canonical;
    }

    static QString pythonInterpreter(QStringList& prefix)
    {
        QString interpreter = QStandardPaths::findExecutable("python3");
        if (!interpreter.isEmpty()) return interpreter;
        interpreter = QStandardPaths::findExecutable("python");
        if (!interpreter.isEmpty()) return interpreter;
#if defined(Q_OS_WIN)
        interpreter = QStandardPaths::findExecutable("py");
        if (!interpreter.isEmpty()) {
            prefix << "-3";
            return interpreter;
        }
#endif
        return {};
    }
};

QLabel* label(const QString& text, const QString& role = "body")
{
    auto* result = new QLabel(text);
    result->setProperty("role", role);
    result->setWordWrap(true);
    return result;
}

QFrame* panel()
{
    auto* frame = new QFrame;
    frame->setObjectName("panel");
    return frame;
}

QPushButton* actionButton(const QString& text, const QString& objectName = {})
{
    auto* button = new QPushButton(text);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(42);
    if (!objectName.isEmpty()) button->setObjectName(objectName);
    return button;
}

class Backdrop final : public QWidget {
public:
    explicit Backdrop(QWidget* parent = nullptr) : QWidget(parent)
    {
        setAttribute(Qt::WA_StyledBackground, false);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), kPage);

        const DesktopVisualProfile* activeProfile = findDesktopVisualProfile(kActiveVisualProfile);
        const QString backdropMode = activeProfile ? activeProfile->backdrop : kActiveVisualProfile;
        const bool lightProfile = kActiveVisualProfile == QStringLiteral("light");
        QColor glowCenter = lightProfile ? QColor("#FFFFFF") : kRaised;
        QColor glowMiddle = lightProfile ? QColor("#E8E6DE") : kSurface;
        glowCenter.setAlpha(lightProfile ? 170 : 120);
        glowMiddle.setAlpha(lightProfile ? 100 : 95);
        QRadialGradient glow(QPointF(width() * 0.51, height() * 0.38),
                             std::max(width(), height()) * 0.78);
        glow.setColorAt(0.0, glowCenter);
        glow.setColorAt(0.46, glowMiddle);
        glow.setColorAt(1.0, kPage);
        painter.fillRect(rect(), glow);

        if (backdropMode == QStringLiteral("grid")) {
            QPen gridPen(QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 18), 1);
            painter.setPen(gridPen);
            for (int x = 0; x < width(); x += 36) painter.drawLine(x, 0, x, height());
            for (int y = 0; y < height(); y += 36) painter.drawLine(0, y, width(), y);
        } else if (backdropMode == QStringLiteral("scanline")) {
            QPen scanPen(QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 13), 1);
            painter.setPen(scanPen);
            for (int y = 2; y < height(); y += 5) painter.drawLine(0, y, width(), y);
        } else if (backdropMode == QStringLiteral("slash")) {
            QPainterPath slash;
            slash.moveTo(width() * 0.72, 0);
            slash.lineTo(width() * 0.80, 0);
            slash.lineTo(width() * 0.45, height());
            slash.lineTo(width() * 0.37, height());
            slash.closeSubpath();
            painter.fillPath(slash, QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 20));
            QPainterPath secondSlash;
            secondSlash.moveTo(width() * 0.88, 0);
            secondSlash.lineTo(width() * 0.92, 0);
            secondSlash.lineTo(width() * 0.64, height());
            secondSlash.lineTo(width() * 0.60, height());
            secondSlash.closeSubpath();
            painter.fillPath(secondSlash, QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 12));
        } else if (backdropMode == QStringLiteral("wave")) {
            QPainterPath waveform;
            for (int x = 0; x < width(); x += 4) {
                const qreal phase = static_cast<qreal>(x) / std::max(1, width());
                const qreal y = height() * 0.72
                    + std::sin(phase * 30.0) * height() * 0.035
                    + std::sin(phase * 79.0) * height() * 0.012;
                if (x == 0) waveform.moveTo(x, y);
                else waveform.lineTo(x, y);
            }
            painter.setPen(QPen(QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 24), 1.2));
            painter.drawPath(waveform);
        }

        const int foldCount = 15;
        for (int i = 0; i < foldCount; ++i) {
            const qreal x = (static_cast<qreal>(i) / (foldCount - 1)) * width();
            QPainterPath path;
            path.moveTo(x, 0);
            path.cubicTo(x - width() * 0.025, height() * 0.29,
                         x + width() * 0.035, height() * 0.63,
                         x + width() * 0.008, height());
            QPen pen(QColor(255, 255, 255, i % 3 == 0 ? 15 : 7));
            pen.setWidthF(i % 3 == 0 ? 1.3 : 0.8);
            painter.setPen(pen);
            painter.drawPath(path);
        }
        if (!lightProfile) {
            QLinearGradient lower(0, height() * 0.72, 0, height());
            lower.setColorAt(0.0, QColor(0, 0, 0, 0));
            lower.setColorAt(1.0, QColor(0, 0, 0, 105));
            painter.fillRect(rect(), lower);
        }
    }
};

class WaveformView final : public QWidget {
public:
    explicit WaveformView(QWidget* parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(112);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), kSurface);
        painter.setPen(QPen(kBorder, 1));
        for (int i = 1; i < 4; ++i) {
            const int y = height() * i / 4;
            painter.drawLine(0, y, width(), y);
        }
        const qreal mid = height() / 2.0;
        QPainterPath waveform;
        for (int x = 0; x < width(); ++x) {
            const qreal phase = static_cast<qreal>(x) / std::max(1, width());
            const qreal envelope = 0.18 + 0.72 * std::abs(std::sin(phase * 3.141592653589793));
            const qreal sample = std::sin(phase * 77.0) * 0.62
                               + std::sin(phase * 181.0) * 0.24
                               + std::sin(phase * 331.0) * 0.14;
            const qreal y = mid - sample * envelope * height() * 0.39;
            if (x == 0) waveform.moveTo(x, y);
            else waveform.lineTo(x, y);
        }
        painter.setPen(QPen(kBrand, 1.35));
        painter.drawPath(waveform);
        painter.setPen(QPen(QColor(255, 212, 0, 55), 5));
        painter.drawLine(width() * 0.42, 8, width() * 0.42, height() - 8);
    }
};

class AppWindow final : public QMainWindow {
public:
    explicit AppWindow(const AppInfo& app, ReaperPolicyBridge* policy, QWidget* owner = nullptr)
        : QMainWindow(owner), app_(app), policy_(policy)
    {
        setWindowFlag(Qt::Window, true);
        setAttribute(Qt::WA_DeleteOnClose, true);
        setProperty("dakAppId", app_.id);
        setWindowTitle(app_.name + " — DAK Desktop");
        setMinimumSize(480, 340);
        resize(720, 470);
        const DesktopVisualProfile* profile = findDesktopVisualProfile(kActiveVisualProfile);
        const QString profileStyle = profile ? visualProfileOverrides(*profile) : QString{};
        setStyleSheet(applyThemeTokens(appWindowStyleSheet() + profileStyle));
        buildContent();
    }

private:
    AppInfo app_;
    ReaperPolicyBridge* policy_ = nullptr;

    void buildContent()
    {
        auto* root = new QWidget;
        auto* layout = new QVBoxLayout(root);
        layout->setContentsMargins(22, 20, 22, 18);
        layout->setSpacing(14);

        layout->addWidget(label(categoryName(app_.category).toUpper(), "eyebrow"));
        auto* heading = label(app_.name, "heading");
        QFont headingFont = heading->font();
        headingFont.setPointSize(22);
        headingFont.setWeight(QFont::DemiBold);
        heading->setFont(headingFont);
        layout->addWidget(heading);
        layout->addWidget(label(maturityText(app_.maturity), "muted"));

        if (app_.id == "poi") {
            buildNotes(layout);
        } else if (app_.id == "abriganza") {
            buildFiles(layout);
        } else if (app_.id == "ventusample-workbench" || app_.id == "ventusample") {
            buildAudio(layout);
        } else {
            buildCataloguePanel(layout);
        }

        setCentralWidget(root);
    }

    void buildNotes(QVBoxLayout* layout)
    {
        auto* editor = new QPlainTextEdit;
        editor->setObjectName("poi-note-editor");
        editor->setPlaceholderText("Запишите мысль, идею или короткую заметку…");
        QSettings settings("Ivan-VHS", "DAK Desktop");
        editor->setPlainText(settings.value("notes/poi").toString());
        layout->addWidget(editor, 1);

        auto* footer = new QHBoxLayout;
        auto* state = label("Хранится локально в настройках DAK", "muted");
        auto* save = actionButton("Сохранить заметку");
        footer->addWidget(state, 1);
        footer->addWidget(save);
        layout->addLayout(footer);

        auto* timer = new QTimer(editor);
        timer->setSingleShot(true);
        QObject::connect(editor, &QPlainTextEdit::textChanged, editor, [timer, state]() {
            state->setText("Есть несохранённые изменения");
            timer->start(450);
        });
        QObject::connect(timer, &QTimer::timeout, editor, [editor, state]() {
            QSettings local("Ivan-VHS", "DAK Desktop");
            local.setValue("notes/poi", editor->toPlainText());
            local.sync();
            state->setText("Сохранено локально");
        });
        QObject::connect(save, &QPushButton::clicked, editor, [timer, editor, state]() {
            timer->stop();
            QSettings local("Ivan-VHS", "DAK Desktop");
            local.setValue("notes/poi", editor->toPlainText());
            local.sync();
            state->setText("Сохранено локально");
        });
    }

    void buildFiles(QVBoxLayout* layout)
    {
        auto* description = label(
            "Выберите папку, чтобы просмотреть имена и метаданные файлов. "
            "DAK не открывает и не запускает выбранные элементы.", "muted");
        layout->addWidget(description);

        auto* tree = new QTreeWidget;
        tree->setObjectName("abriganza-file-list");
        tree->setColumnCount(4);
        tree->setHeaderLabels({"Имя", "Тип", "Размер", "Изменено"});
        tree->setRootIsDecorated(false);
        tree->setAlternatingRowColors(false);
        layout->addWidget(tree, 1);

        auto* footer = new QHBoxLayout;
        auto* pathLabel = label("Папка не выбрана", "muted");
        pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto* choose = actionButton("Выбрать папку");
        footer->addWidget(pathLabel, 1);
        footer->addWidget(choose);
        layout->addLayout(footer);

        QObject::connect(choose, &QPushButton::clicked, this, [this, tree, pathLabel]() {
            const ReaperPolicyDecision authorization = policy_
                ? policy_->authorizeSessionAction(QStringLiteral("files"), QStringLiteral("browse-local"), false)
                : ReaperPolicyDecision{};
            if (!authorization.available || !authorization.allowed) {
                QMessageBox::warning(this, "Reaper policy",
                    authorization.message.isEmpty()
                        ? QStringLiteral("Reaper policy is unavailable; folder browsing is disabled.")
                        : authorization.message);
                return;
            }
            const QString path = QFileDialog::getExistingDirectory(
                this, "Выберите папку для просмотра", QDir::homePath());
            if (path.isEmpty()) return;

            QDir directory(path);
            const QFileInfoList entries = directory.entryInfoList(
                QDir::Files | QDir::Readable | QDir::NoDotAndDotDot,
                QDir::Name | QDir::IgnoreCase);
            tree->clear();
            int shown = 0;
            for (const QFileInfo& info : entries) {
                if (shown++ >= 100) break;
                auto* item = new QTreeWidgetItem(tree);
                item->setText(0, info.fileName());
                item->setText(1, info.suffix().isEmpty() ? "Файл" : info.suffix().toUpper());
                item->setText(2, info.isFile() ? QString::number(info.size() / 1024.0, 'f', 1) + " КБ" : "—");
                item->setText(3, info.lastModified().toString("dd.MM.yyyy HH:mm"));
            }
            pathLabel->setText(path);
            if (entries.isEmpty()) pathLabel->setText(path + " · пусто");
        });
    }

    void buildAudio(QVBoxLayout* layout)
    {
        layout->addWidget(label("Soft arrival · пример рабочей сессии", "body"));
        auto* waveform = new WaveformView;
        auto* waveformPanel = panel();
        auto* panelLayout = new QVBoxLayout(waveformPanel);
        panelLayout->setContentsMargins(12, 12, 12, 12);
        panelLayout->addWidget(waveform);
        layout->addWidget(waveformPanel);

        layout->addWidget(label(
            "Визуализация демонстрационная. Аудиодвижок, устройства и "
            "воспроизведение в этой сборке не подключены.", "muted"));

        auto* controls = new QHBoxLayout;
        controls->addWidget(label("48 kHz · локальная сессия", "muted"), 1);
        auto* unavailable = actionButton("Аудиодвижок не подключён");
        unavailable->setEnabled(false);
        controls->addWidget(unavailable);
        layout->addLayout(controls);
        layout->addStretch(1);
    }

    void buildWorkbenchPanel(QVBoxLayout* layout)
    {
        QString description;
        if (app_.id == "reaper-workbench") {
            description = "Язык, компилятор и Reaper Studio. Инструмент запускается в пользовательском пространстве и не получает привилегии ядра, драйверов или администратора.";
        } else if (app_.id == "pytyliki-workbench") {
            description = "Системная диагностика и профиль CPU. Аппаратная информация используется только для чтения; изменение частот, напряжения и прошивки не выполняется.";
        } else if (app_.id == "oplague-workbench") {
            description = "Проверка устройств, пакетов и драйверов. Анализ read-only: эта интеграция не устанавливает, не включает и не обновляет драйверы.";
        } else {
            description = "Генерация семплов и offline DSP. Эта кнопка не включает real-time audio, аудиодрайверы или доступ к аппаратным устройствам.";
        }

        auto* summary = panel();
        auto* summaryLayout = new QVBoxLayout(summary);
        summaryLayout->setContentsMargins(18, 16, 18, 16);
        summaryLayout->setSpacing(9);
        summaryLayout->addWidget(label("РАБОЧАЯ СТАНЦИЯ ЭКОСИСТЕМЫ", "eyebrow"));
        summaryLayout->addWidget(label(description));
        summaryLayout->addWidget(label(
            "Запускается отдельное приложение хостовой ОС из доверенного каталога DAK. "
            "Это не запуск процесса внутри ядра DAK и не выдача системных разрешений.",
            "muted"));
        layout->addWidget(summary);

        auto* status = label({}, "muted");
        status->setWordWrap(true);
        layout->addWidget(status);

        auto* controls = new QHBoxLayout;
        auto* launch = actionButton("Запустить приложение");
        auto* refresh = actionButton("Проверить доступность");
        controls->addWidget(launch);
        controls->addWidget(refresh);
        controls->addStretch(1);
        layout->addLayout(controls);

        const QString id = app_.id;
        auto refreshStatus = [this, id, status, launch]() {
            const EcosystemLaunchPlan plan = EcosystemWorkbenchLauncher::resolve(id);
            QString policyDetail;
            const bool policyReady = policy_ && policy_->runtimeAvailable(&policyDetail);
            status->setText(policyReady
                ? plan.explanation
                : plan.explanation + "\nЗапуск заблокирован: " + policyDetail);
            launch->setEnabled(plan.ready && policyReady);
            launch->setToolTip(plan.ready && policyReady ? plan.program : status->text());
        };
        refreshStatus();
        QObject::connect(refresh, &QPushButton::clicked, this, refreshStatus);
        QObject::connect(launch, &QPushButton::clicked, this, [this, id, status, refreshStatus]() {
            const EcosystemLaunchPlan plan = EcosystemWorkbenchLauncher::resolve(id);
            if (!plan.ready) {
                status->setText(plan.explanation);
                refreshStatus();
                return;
            }
            const auto answer = QMessageBox::question(
                this,
                "Запуск " + plan.displayName,
                "Открыть " + plan.displayName + " отдельным процессом хостовой ОС?\n\n"
                "Программа запускается из проверенного каталога DAK. "
                "Она не становится процессом ядра DAK и не получает дополнительных привилегий.",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);
            if (answer != QMessageBox::Yes) return;

            const ReaperPolicyDecision authorization =
                policy_ ? policy_->authorizeWorkbenchLaunch(id, true) : ReaperPolicyDecision{};
            if (!authorization.available || !authorization.allowed) {
                status->setText(authorization.message.isEmpty()
                    ? QStringLiteral("Reaper did not authorize this host process launch.")
                    : authorization.message);
                return;
            }

            qint64 processId = 0;
            QString error;
            if (EcosystemWorkbenchLauncher::start(plan, &processId, &error)) {
                status->setText(processId > 0
                    ? QString("Приложение запущено в хостовой ОС. PID: %1.").arg(processId)
                    : "Приложение передано хостовой ОС для запуска.");
            } else {
                status->setText(error);
                refreshStatus();
            }
        });
        layout->addStretch(1);
    }

    void buildCataloguePanel(QVBoxLayout* layout)
    {
        if (EcosystemWorkbenchLauncher::supports(app_.id)) {
            buildWorkbenchPanel(layout);
            return;
        }
        auto* info = panel();
        auto* infoLayout = new QVBoxLayout(info);
        infoLayout->setContentsMargins(18, 16, 18, 16);
        infoLayout->setSpacing(8);
        infoLayout->addWidget(label("Нативное окно DAK", "eyebrow"));
        infoLayout->addWidget(label(
            "Это отдельное окно приложения хостовой ОС. Оно не встроено "
            "в HTML, WebView или браузерный контейнер."));
        infoLayout->addWidget(label(
            "Специализированный исполняемый модуль этой карточки пока не подключён. "
            "Окно не запускает команды из каталога и не запрашивает привилегии.",
            "muted"));
        layout->addWidget(info);
        layout->addStretch(1);
    }
};

class DAKDesktopWindow final : public QMainWindow {
public:
    explicit DAKDesktopWindow(QWidget* parent = nullptr)
        : QMainWindow(parent)
    {
        setWindowTitle("Mora — Duck");
        setWindowIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        setMinimumSize(1120, 720);
        resize(1440, 900);
        QSettings settings("Ivan-VHS", "DAK Desktop");
        activeProfile_ = settings.value("shell/visual-profile", QStringLiteral("noir")).toString();
        if (!findDesktopVisualProfile(activeProfile_)) activeProfile_ = QStringLiteral("noir");
        applyVisualProfileTokens(activeProfile_);
        loadCatalogue();
        buildInterface();
        applyVisualProfile(activeProfile_, false);
        setupSystemTray();
        statusBar()->showMessage("Нативное окно Qt · управление окнами выполняет Windows/Linux", 6000);

        const QByteArray geometry = settings.value("shell/geometry").toByteArray();
        if (!geometry.isEmpty()) restoreGeometry(geometry);

        auto* clock = new QTimer(this);
        QObject::connect(clock, &QTimer::timeout, this, [this]() { updateClock(); });
        clock->start(30'000);
        updateClock();
    }

    ~DAKDesktopWindow() override
    {
        QSettings settings("Ivan-VHS", "DAK Desktop");
        settings.setValue("shell/geometry", saveGeometry());
        settings.sync();
    }

    bool runSelfTest(QString* failure)
    {
        auto fail = [failure](const QString& reason) {
            if (failure) *failure = reason;
            return false;
        };
        if (!pageStack_ || !homePage_ || !appsPage_ || !workspacePage_) {
            return fail("A required desktop page was not created.");
        }
        if (!profileSelector_ || kDesktopVisualProfiles.size() != 6 || !kVisualProfileRegistryLoaded) {
            return fail("The six native Mora profiles could not be loaded from mora/theme.json.");
        }
        const QString originalProfile = activeProfile_;
        for (const DesktopVisualProfile& profile : kDesktopVisualProfiles) {
            const int index = profileSelector_->findData(profile.id);
            if (index < 0) return fail("A native Mora visual profile is missing from the selector.");
            profileSelector_->setCurrentIndex(index);
            QApplication::processEvents();
            if (activeProfile_ != profile.id) return fail("A native Mora visual profile could not be applied.");
        }
        const int restoreIndex = profileSelector_->findData(originalProfile);
        if (restoreIndex >= 0) profileSelector_->setCurrentIndex(restoreIndex);
        QApplication::processEvents();

        const QStringList workbenches{
            "reaper-workbench", "pytyliki-workbench",
            "oplague-workbench", "ventusample-workbench"
        };
        for (const QString& id : workbenches) {
            if (!EcosystemWorkbenchLauncher::supports(id)) {
                return fail("An ecosystem workbench is missing from the native launch allowlist.");
            }
        }
        if (EcosystemWorkbenchLauncher::supports("untrusted-command")) {
            return fail("The ecosystem launch allowlist accepts an unknown identifier.");
        }
        auto* appsButton = findChild<QPushButton*>("nav-apps");
        if (!appsButton) return fail("The native app navigation control is missing.");
        appsButton->click();
        if (pageStack_->currentWidget() != appsPage_) {
            return fail("The Applications navigation action did not change pages.");
        }
        openDesignWorkspace();
        QApplication::processEvents();
        int nativeWindows = 0;
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (widget->property("dakAppId").isValid()) ++nativeWindows;
        }
        if (nativeWindows < 3) {
            return fail("The three-window workspace did not create three native top-level windows.");
        }
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (widget->property("dakAppId").isValid()) widget->close();
        }
        return true;
    }

    void openDesignWorkspace()
    {
        openAppWindow("abriganza");
        openAppWindow("poi");
        openAppWindow("ventusample-workbench");
        showPage(2);
    }

private:
    QVector<AppInfo> apps_;
    QHash<QString, QPointer<AppWindow>> windows_;
    QStackedWidget* pageStack_ = nullptr;
    QWidget* homePage_ = nullptr;
    QWidget* appsPage_ = nullptr;
    QWidget* workspacePage_ = nullptr;
    QLineEdit* globalSearch_ = nullptr;
    QLineEdit* appsSearch_ = nullptr;
    QComboBox* categoryFilter_ = nullptr;
    QGridLayout* appGrid_ = nullptr;
    QLabel* dateLabel_ = nullptr;
    QLabel* timeLabel_ = nullptr;
    QButtonGroup* navigationGroup_ = nullptr;
    QComboBox* profileSelector_ = nullptr;
    QString baseStyleSheet_;
    QString activeProfile_ = QStringLiteral("noir");
    ReaperPolicyBridge policy_;
    QSystemTrayIcon* trayIcon_ = nullptr;

    bool applyVisualProfile(const QString& id, bool persist)
    {
        const DesktopVisualProfile* profile = findDesktopVisualProfile(id);
        if (!profile) return false;
        activeProfile_ = profile->id;
        applyVisualProfileTokens(activeProfile_);
        if (!baseStyleSheet_.isEmpty()) {
            setStyleSheet(applyThemeTokens(baseStyleSheet_ + visualProfileOverrides(*profile)));
        }
        for (auto it = windows_.begin(); it != windows_.end(); ++it) {
            if (it.value().isNull()) continue;
            it.value()->setStyleSheet(applyThemeTokens(
                appWindowStyleSheet() + visualProfileOverrides(*profile)));
        }
        if (auto* backdrop = findChild<QWidget*>(QStringLiteral("mora-backdrop"))) backdrop->update();
        if (profileSelector_) {
            const int index = profileSelector_->findData(activeProfile_);
            if (index >= 0 && profileSelector_->currentIndex() != index) {
                profileSelector_->setCurrentIndex(index);
            }
        }
        if (persist) {
            QSettings settings("Ivan-VHS", "DAK Desktop");
            settings.setValue("shell/visual-profile", activeProfile_);
            settings.sync();
        }
        return true;
    }

    void setupSystemTray()
    {
        if (!QSystemTrayIcon::isSystemTrayAvailable()) return;

        trayIcon_ = new QSystemTrayIcon(
            style()->standardIcon(QStyle::SP_ComputerIcon), this);
        trayIcon_->setToolTip(QStringLiteral("Mora — Duck desktop"));

        auto* menu = new QMenu(this);
        QAction* restoreAction = menu->addAction(QStringLiteral("Открыть Mora"));
        menu->addSeparator();
        QAction* quitAction = menu->addAction(QStringLiteral("Завершить Mora"));
        trayIcon_->setContextMenu(menu);

        QObject::connect(restoreAction, &QAction::triggered, this, [this]() {
            showNormal();
            raise();
            activateWindow();
        });
        QObject::connect(quitAction, &QAction::triggered, this, &QWidget::close);
        QObject::connect(trayIcon_, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger
                    || reason == QSystemTrayIcon::DoubleClick) {
                    showNormal();
                    raise();
                    activateWindow();
                }
            });
        trayIcon_->show();
    }

    void loadCatalogue()
    {
        QFile file(resolveMoraAsset(QStringLiteral("apps.json"), QString::fromUtf8(DAK_DESKTOP_CATALOG_PATH)));
        if (!file.open(QIODevice::ReadOnly)) return;
        QJsonParseError error{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) return;

        const QJsonObject root = document.object();
        const QJsonArray builtIns = root.value("built_in_apps").toArray();
        for (const QJsonValue& value : builtIns) {
            if (!value.isObject()) continue;
            const QJsonObject object = value.toObject();
            AppInfo app{
                object.value("id").toString(),
                object.value("name").toString(),
                object.value("category").toString(),
                object.value("maturity").toString()
            };
            if (!app.id.isEmpty() && !app.name.isEmpty()) apps_.push_back(app);
        }

        const QJsonArray workbenches = root.value("ecosystem_workbenches").toArray();
        for (const QJsonValue& value : workbenches) {
            if (!value.isObject()) continue;
            const QJsonObject object = value.toObject();
            AppInfo app{
                object.value("id").toString(),
                object.value("name").toString(),
                "ecosystem",
                "partial_native_workbench"
            };
            const bool exists = std::any_of(apps_.cbegin(), apps_.cend(),
                [&app](const AppInfo& current) { return current.id == app.id; });
            if (!exists && !app.id.isEmpty() && !app.name.isEmpty()) apps_.push_back(app);
        }
    }

    void buildInterface()
    {
        baseStyleSheet_ = QString::fromUtf8(R"(
            QWidget { color: #FFFFFF; font-family: "Segoe UI"; font-size: 10pt; }
            QLabel[role="muted"] { color: #A6A6A6; }
            QLabel[role="eyebrow"] { color: #FFD700; font-size: 8pt; font-weight: 700; letter-spacing: 1px; }
            QLabel[role="title"] { color: #FFFFFF; font-size: 25pt; font-weight: 650; }
            QLabel[role="subtitle"] { color: #E5E5E5; }
            QFrame#panel { background: #101010; border: 1px solid #343434; border-radius: 16px; }
            QFrame#softPanel { background: #171717; border: 1px solid #343434; border-radius: 14px; }
            QPushButton { color: #FFFFFF; background: #101010; border: 1px solid #343434; border-radius: 10px; padding: 9px 12px; text-align: left; }
            QPushButton:hover { border-color: #FFD700; background: #2B2200; }
            QPushButton:focus { border: 2px solid #FFE6A3; }
            QPushButton:checked { color: #080808; background: #FFD700; border-color: #FFD700; }
            QPushButton:disabled { color: #777777; background: #171717; border-color: #303030; }
            QPushButton#appTile { background: #101010; border-radius: 14px; min-height: 78px; }
            QPushButton#appTile:hover { background: #2B2200; border-color: #FFD700; }
            QLineEdit, QComboBox { color: #FFFFFF; background: #101010; border: 1px solid #343434; border-radius: 10px; padding: 9px 12px; min-height: 24px; }
            QLineEdit:focus, QComboBox:focus { border: 2px solid #FFE6A3; }
            QScrollArea { border: 0; background: transparent; }
        )");
        setStyleSheet(applyThemeTokens(baseStyleSheet_));
        auto* background = new Backdrop;
        background->setObjectName(QStringLiteral("mora-backdrop"));
        auto* outer = new QVBoxLayout(background);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->setSpacing(0);
        outer->addWidget(buildTopBar());

        auto* body = new QWidget;
        auto* bodyLayout = new QHBoxLayout(body);
        bodyLayout->setContentsMargins(12, 12, 12, 10);
        bodyLayout->setSpacing(12);
        bodyLayout->addWidget(buildNavigationRail());

        pageStack_ = new QStackedWidget;
        pageStack_->setObjectName("dak-page-stack");
        homePage_ = buildHomePage();
        appsPage_ = buildAppsPage();
        workspacePage_ = buildWorkspacePage();
        pageStack_->addWidget(homePage_);
        pageStack_->addWidget(appsPage_);
        pageStack_->addWidget(workspacePage_);
        bodyLayout->addWidget(pageStack_, 1);
        outer->addWidget(body, 1);
        outer->addWidget(buildDock());
        setCentralWidget(background);

        auto* searchShortcut = new QShortcut(QKeySequence("Ctrl+K"), this);
        QObject::connect(searchShortcut, &QShortcut::activated, this, [this]() {
            showPage(1);
            if (appsSearch_) appsSearch_->setFocus();
        });
        auto* homeShortcut = new QShortcut(QKeySequence("Ctrl+1"), this);
        QObject::connect(homeShortcut, &QShortcut::activated, this, [this]() { showPage(0); });
        auto* appsShortcut = new QShortcut(QKeySequence("Ctrl+2"), this);
        QObject::connect(appsShortcut, &QShortcut::activated, this, [this]() { showPage(1); });
        auto* workspaceShortcut = new QShortcut(QKeySequence("Ctrl+3"), this);
        QObject::connect(workspaceShortcut, &QShortcut::activated, this, [this]() { showPage(2); });
    }

    QWidget* buildTopBar()
    {
        auto* bar = new QWidget;
        bar->setFixedHeight(52);
        auto* layout = new QHBoxLayout(bar);
        layout->setContentsMargins(22, 4, 22, 4);
        layout->setSpacing(16);

        auto* brand = label("DAK", "eyebrow");
        QFont brandFont = brand->font();
        brandFont.setPointSize(15);
        brandFont.setWeight(QFont::Bold);
        brand->setFont(brandFont);
        layout->addWidget(brand);
        layout->addWidget(label("Рабочее пространство", "muted"));
        layout->addStretch(1);
        layout->addWidget(label("DAK", "muted"));

        profileSelector_ = new QComboBox;
        profileSelector_->setObjectName("mora-profile-selector");
        profileSelector_->setAccessibleName("Профиль интерфейса Mora");
        profileSelector_->setToolTip("Выберите визуальный профиль рабочего стола");
        for (const DesktopVisualProfile& profile : kDesktopVisualProfiles) {
            profileSelector_->addItem(profile.label, profile.id);
            profileSelector_->setItemData(profileSelector_->count() - 1,
                profile.description, Qt::ToolTipRole);
        }
        const int activeIndex = profileSelector_->findData(activeProfile_);
        if (activeIndex >= 0) profileSelector_->setCurrentIndex(activeIndex);
        profileSelector_->setMaximumWidth(190);
        layout->addWidget(profileSelector_);
        QObject::connect(profileSelector_, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                if (!profileSelector_ || index < 0) return;
                applyVisualProfile(profileSelector_->itemData(index).toString(), true);
            });

        globalSearch_ = new QLineEdit;
        globalSearch_->setObjectName("global-search");
        globalSearch_->setPlaceholderText("Найти в DAK   Ctrl+K");
        globalSearch_->setMaximumWidth(270);
        globalSearch_->setClearButtonEnabled(true);
        layout->addWidget(globalSearch_);

        dateLabel_ = label({}, "muted");
        timeLabel_ = label({}, "body");
        layout->addWidget(dateLabel_);
        layout->addWidget(timeLabel_);
        QObject::connect(globalSearch_, &QLineEdit::returnPressed, this, [this]() {
            showPage(1);
            if (appsSearch_) appsSearch_->setText(globalSearch_->text());
        });
        return bar;
    }

    QWidget* buildNavigationRail()
    {
        auto* rail = new QWidget;
        rail->setFixedWidth(64);
        auto* layout = new QVBoxLayout(rail);
        layout->setContentsMargins(0, 4, 0, 4);
        layout->setSpacing(9);

        navigationGroup_ = new QButtonGroup(this);
        navigationGroup_->setExclusive(true);

        const QList<QPair<QString, QString>> items{
            {"⌂", "Домой"}, {"▦", "Приложения"}, {"▱", "Рабочее пространство"}
        };
        const QStringList ids{"nav-home", "nav-apps", "nav-workspace"};
        for (int i = 0; i < items.size(); ++i) {
            auto* button = new QPushButton(items[i].first);
            button->setObjectName(ids[i]);
            button->setAccessibleName(items[i].second);
            button->setToolTip(items[i].second);
            button->setCheckable(true);
            button->setFixedSize(48, 48);
            QFont iconFont = button->font();
            iconFont.setPointSize(17);
            button->setFont(iconFont);
            navigationGroup_->addButton(button, i);
            layout->addWidget(button);
            QObject::connect(button, &QPushButton::clicked, this, [this, i]() { showPage(i); });
            if (i == 0) button->setChecked(true);
        }
        layout->addStretch(1);

        auto* settings = new QPushButton("⚙");
        settings->setAccessibleName("Настройки DAK");
        settings->setToolTip("Настройки DAK");
        settings->setFixedSize(48, 48);
        layout->addWidget(settings);
        QObject::connect(settings, &QPushButton::clicked, this, [this]() { openAppWindow("workspace"); });

        auto* power = new QPushButton("⏻");
        power->setAccessibleName("Закрыть DAK");
        power->setToolTip("Закрыть DAK");
        power->setFixedSize(48, 48);
        layout->addWidget(power);
        QObject::connect(power, &QPushButton::clicked, this, &QWidget::close);
        return rail;
    }

    QWidget* buildDock()
    {
        auto* wrap = new QWidget;
        auto* layout = new QHBoxLayout(wrap);
        layout->setContentsMargins(0, 4, 0, 12);
        layout->addStretch(1);
        auto* dock = new QFrame;
        dock->setObjectName("softPanel");
        auto* dockLayout = new QHBoxLayout(dock);
        dockLayout->setContentsMargins(12, 7, 12, 7);
        dockLayout->setSpacing(8);

        const QList<QPair<QString, QString>> items{
            {"▱", "abriganza"}, {"▤", "poi"}, {"∿", "ventusample-workbench"},
            {"R", "reaper-workbench"}, {"✳", "security"}, {"⌁", "unify"}
        };
        for (const auto& item : items) {
            auto* button = new QPushButton(item.first);
            button->setFixedSize(44, 44);
            button->setToolTip(item.second);
            QFont font = button->font();
            font.setPointSize(15);
            button->setFont(font);
            dockLayout->addWidget(button);
            QObject::connect(button, &QPushButton::clicked, this,
                [this, id = item.second]() { openAppWindow(id); });
        }
        layout->addWidget(dock);
        layout->addStretch(1);
        return wrap;
    }

    QWidget* buildHomePage()
    {
        auto* page = new QWidget;
        auto* root = new QHBoxLayout(page);
        root->setContentsMargins(18, 12, 18, 14);
        root->setSpacing(16);

        auto* mainColumn = new QVBoxLayout;
        mainColumn->setSpacing(14);
        mainColumn->addWidget(label("ВАШЕ ПРОСТРАНСТВО", "eyebrow"));
        mainColumn->addWidget(label("Добро пожаловать.", "title"));
        mainColumn->addWidget(label("Всё нужное под рукой. Окна — ваши, рабочее пространство — единое.", "subtitle"));

        auto* pinnedHeading = new QHBoxLayout;
        pinnedHeading->addWidget(label("Закреплено"));
        pinnedHeading->addStretch(1);
        auto* allApps = actionButton("Все приложения  →");
        allApps->setObjectName("open-all-apps");
        pinnedHeading->addWidget(allApps);
        mainColumn->addLayout(pinnedHeading);
        QObject::connect(allApps, &QPushButton::clicked, this, [this]() { showPage(1); });

        auto* pinned = new QGridLayout;
        pinned->setSpacing(10);
        const QList<QPair<QString, QString>> pinnedApps{
            {"abriganza", "Файлы и архивы"},
            {"poi", "Быстрые заметки"},
            {"reaper-workbench", "Язык и toolchain"},
            {"ventusample-workbench", "Аудио и DSP"}
        };
        for (int i = 0; i < pinnedApps.size(); ++i) {
            const AppInfo info = findApp(pinnedApps[i].first);
            auto* tile = makeAppTile(info, pinnedApps[i].second);
            pinned->addWidget(tile, i / 2, i % 2);
        }
        mainColumn->addLayout(pinned);

        auto* recent = panel();
        auto* recentLayout = new QVBoxLayout(recent);
        recentLayout->setContentsMargins(16, 14, 16, 14);
        auto* recentHeader = new QHBoxLayout;
        recentHeader->addWidget(label("Недавняя работа"));
        recentHeader->addStretch(1);
        recentHeader->addWidget(label("Локально", "muted"));
        recentLayout->addLayout(recentHeader);
        recentLayout->addWidget(label(
            "Здесь появятся документы и проекты, которые вы откроете в нативных приложениях DAK.",
            "muted"));
        recentLayout->addStretch(1);
        mainColumn->addWidget(recent, 1);
        root->addLayout(mainColumn, 3);

        auto* side = new QVBoxLayout;
        side->setSpacing(12);
        auto* session = panel();
        auto* sessionLayout = new QVBoxLayout(session);
        sessionLayout->setContentsMargins(16, 14, 16, 16);
        sessionLayout->addWidget(label("СЕССИЯ", "eyebrow"));
        sessionLayout->addWidget(label("Нативная DAK", "heading"));
        sessionLayout->addWidget(label("Работает как отдельное приложение хостовой ОС.", "muted"));
        sessionLayout->addWidget(label("Окна ОС", "muted"));
        sessionLayout->addWidget(label("Включены", "body"));
        sessionLayout->addWidget(label("Службы ядра DAK", "muted"));
        sessionLayout->addWidget(label("Пока не подключены", "body"));
        side->addWidget(session);

        auto* quick = panel();
        auto* quickLayout = new QVBoxLayout(quick);
        quickLayout->setContentsMargins(16, 14, 16, 16);
        quickLayout->addWidget(label("БЫСТРЫЕ ДЕЙСТВИЯ", "eyebrow"));
        auto* openWorkspace = actionButton("Открыть три окна");
        openWorkspace->setObjectName("open-design-workspace");
        quickLayout->addWidget(openWorkspace);
        auto* browseApps = actionButton("Каталог приложений");
        browseApps->setObjectName("open-app-catalog");
        quickLayout->addWidget(browseApps);
        QObject::connect(openWorkspace, &QPushButton::clicked, this, [this]() { openDesignWorkspace(); });
        QObject::connect(browseApps, &QPushButton::clicked, this, [this]() { showPage(1); });
        side->addWidget(quick);
        side->addStretch(1);
        root->addLayout(side, 1);
        return page;
    }

    QWidget* buildAppsPage()
    {
        auto* page = new QWidget;
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(18, 12, 18, 14);
        layout->setSpacing(12);

        layout->addWidget(label("MORA COMMONS", "eyebrow"));
        layout->addWidget(label("Приложения", "title"));
        layout->addWidget(label("Знакомые инструменты. Одно пространство. Отдельные нативные окна.", "subtitle"));

        auto* filters = new QHBoxLayout;
        appsSearch_ = new QLineEdit;
        appsSearch_->setObjectName("apps-search");
        appsSearch_->setPlaceholderText("Поиск по названию или задаче");
        appsSearch_->setClearButtonEnabled(true);
        filters->addWidget(appsSearch_, 2);
        categoryFilter_ = new QComboBox;
        categoryFilter_->addItem("Все приложения", "all");
        categoryFilter_->addItem("Творчество", "creative");
        categoryFilter_->addItem("Работа", "work");
        categoryFilter_->addItem("Система", "system");
        filters->addWidget(categoryFilter_, 1);
        layout->addLayout(filters);

        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        auto* gridHost = new QWidget;
        appGrid_ = new QGridLayout(gridHost);
        appGrid_->setContentsMargins(0, 4, 6, 4);
        appGrid_->setHorizontalSpacing(10);
        appGrid_->setVerticalSpacing(10);
        scroll->setWidget(gridHost);
        layout->addWidget(scroll, 1);

        QObject::connect(appsSearch_, &QLineEdit::textChanged, this, [this]() { rebuildAppsGrid(); });
        QObject::connect(categoryFilter_, &QComboBox::currentIndexChanged, this, [this]() { rebuildAppsGrid(); });
        rebuildAppsGrid();
        return page;
    }

    QWidget* buildWorkspacePage()
    {
        auto* page = new QWidget;
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(18, 12, 18, 14);
        layout->setSpacing(14);
        layout->addWidget(label("РЕЖИМ РАБОЧЕГО СТОЛА", "eyebrow"));
        layout->addWidget(label("Три окна. Один поток.", "title"));
        layout->addWidget(label("Приложения открываются в самостоятельных окнах, которыми управляет оконная система хоста.", "subtitle"));

        auto* openSet = actionButton("Открыть рабочий набор");
        openSet->setObjectName("open-design-workspace");
        openSet->setMinimumHeight(48);
        layout->addWidget(openSet, 0, Qt::AlignLeft);
        QObject::connect(openSet, &QPushButton::clicked, this, [this]() { openDesignWorkspace(); });

        auto* cards = new QGridLayout;
        cards->setSpacing(12);
        const QList<QPair<QString, QString>> entries{
            {"abriganza", "Файлы и архивы"},
            {"poi", "Заметки и идеи"},
            {"ventusample-workbench", "Аудио и DSP"}
        };
        for (int i = 0; i < entries.size(); ++i) {
            const AppInfo info = findApp(entries[i].first);
            auto* tile = makeAppTile(info, entries[i].second);
            cards->addWidget(tile, 0, i);
        }
        layout->addLayout(cards);
        layout->addWidget(label(
            "Окна не являются HTML-элементами внутри рабочего стола: каждое окно создаётся как отдельный top-level QWidget с системной рамкой, фокусом и перемещением средствами оконной системы хоста.",
            "muted"));
        layout->addStretch(1);
        return page;
    }

    QPushButton* makeAppTile(const AppInfo& app, const QString& subtitle)
    {
        auto* tile = new QPushButton;
        tile->setObjectName("appTile");
        tile->setMinimumHeight(86);
        tile->setCursor(Qt::PointingHandCursor);
        auto* row = new QHBoxLayout(tile);
        row->setContentsMargins(14, 10, 14, 10);
        row->setSpacing(12);
        auto* glyph = label(categoryGlyph(app.category), "eyebrow");
        QFont glyphFont = glyph->font();
        glyphFont.setPointSize(22);
        glyph->setFont(glyphFont);
        glyph->setAlignment(Qt::AlignCenter);
        glyph->setFixedWidth(38);
        row->addWidget(glyph);

        auto* textColumn = new QVBoxLayout;
        textColumn->setSpacing(4);
        auto* name = label(app.name);
        QFont nameFont = name->font();
        nameFont.setWeight(QFont::DemiBold);
        name->setFont(nameFont);
        textColumn->addWidget(name);
        textColumn->addWidget(label(subtitle.isEmpty() ? categoryName(app.category) : subtitle, "muted"));
        row->addLayout(textColumn, 1);
        row->addWidget(label("↗", "muted"));
        QObject::connect(tile, &QPushButton::clicked, this, [this, id = app.id]() { openAppWindow(id); });
        return tile;
    }

    AppInfo findApp(const QString& id) const
    {
        const auto it = std::find_if(apps_.cbegin(), apps_.cend(),
            [&id](const AppInfo& app) { return app.id == id; });
        if (it != apps_.cend()) return *it;
        if (id == "ventusample-workbench") return {id, "VentuSample", "audio", "partial"};
        if (id == "reaper-workbench") return {id, "Reaper", "ecosystem", "partial"};
        if (id == "abriganza") return {id, "Abriganza", "files", "partial"};
        if (id == "poi") return {id, "Poi", "notes", "partial"};
        return {id, id, "system", "planned"};
    }

    void rebuildAppsGrid()
    {
        if (!appGrid_) return;
        while (QLayoutItem* item = appGrid_->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }

        const QString query = appsSearch_ ? appsSearch_->text().trimmed().toCaseFolded() : QString{};
        const QString category = categoryFilter_ ? categoryFilter_->currentData().toString() : "all";
        int position = 0;
        for (const AppInfo& app : apps_) {
            if (!query.isEmpty()
                && !app.name.toCaseFolded().contains(query)
                && !categoryName(app.category).toCaseFolded().contains(query)) {
                continue;
            }
            if (category == "creative" && app.category != "creative"
                && app.category != "audio" && app.category != "photos") continue;
            if (category == "work" && app.category != "productivity"
                && app.category != "files" && app.category != "notes"
                && app.category != "knowledge" && app.category != "ecosystem") continue;
            if (category == "system" && app.category != "system"
                && app.category != "security" && app.category != "recovery"
                && app.category != "workspace") continue;

            auto* tile = makeAppTile(app, categoryName(app.category) + " · " + maturityText(app.maturity));
            appGrid_->addWidget(tile, position / 3, position % 3);
            ++position;
        }
        if (position == 0) {
            auto* empty = label("Ничего не найдено. Измените запрос или категорию.", "muted");
            appGrid_->addWidget(empty, 0, 0, 1, 3);
        }
        appGrid_->setRowStretch((position + 2) / 3, 1);
    }

    void openAppWindow(const QString& id)
    {
        const AppInfo app = findApp(id);
        const bool workbench = id.endsWith(QStringLiteral("-workbench"));
        const ReaperPolicyDecision authorization = workbench
            ? policy_.authorizeWorkbenchPanel(id)
            : policy_.authorizeAppPanel(id);
        if (authorization.available && !authorization.allowed) {
            statusBar()->showMessage(authorization.message, 8000);
            return;
        }
        if (!authorization.available) {
            statusBar()->showMessage(
                "Reaper policy runtime unavailable: local panels only; external launches are disabled.", 8000);
        }
        if (windows_.contains(id) && !windows_.value(id).isNull()) {
            windows_.value(id)->showNormal();
            windows_.value(id)->raise();
            windows_.value(id)->activateWindow();
            return;
        }

        auto* window = new AppWindow(app, &policy_, this);
        windows_.insert(id, window);
        // QPointer tracks window lifetime without a callback into DAKDesktopWindow during base-class teardown.

        const QRect available = QApplication::primaryScreen()
            ? QApplication::primaryScreen()->availableGeometry() : QRect(0, 0, 1440, 900);
        const int offset = (windows_.size() - 1) * 34;
        window->move(available.x() + 90 + offset, available.y() + 70 + offset);
        window->show();
        window->raise();
        window->activateWindow();
    }

    void showPage(int index)
    {
        if (!pageStack_ || index < 0 || index >= pageStack_->count()) return;
        static const QStringList pageIds{
            QStringLiteral("desktop"), QStringLiteral("applications"), QStringLiteral("workspaces")
        };
        const ReaperPolicyDecision authorization = policy_.authorizePage(pageIds.at(index));
        if (authorization.available && !authorization.allowed) {
            statusBar()->showMessage(authorization.message, 8000);
            return;
        }
        if (!authorization.available) {
            statusBar()->showMessage(
                "Reaper policy runtime unavailable: presentation-only navigation mode.", 6000);
        }
        pageStack_->setCurrentIndex(index);
        if (navigationGroup_) {
            if (auto* button = navigationGroup_->button(index)) button->setChecked(true);
        }
    }

    void updateClock()
    {
        const QDateTime now = QDateTime::currentDateTime();
        if (dateLabel_) dateLabel_->setText(QLocale::system().toString(now.date(), QLocale::ShortFormat));
        if (timeLabel_) timeLabel_->setText(now.toString("HH:mm"));
    }
};

} // namespace

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName("DAK Desktop");
    QApplication::setOrganizationName("Ivan-VHS");

    const int duckFontsLoaded = loadDuckFoundryFonts();
    if (duckFontsLoaded > 0) {
        const QStringList families = QFontDatabase().families();
        if (families.contains(QStringLiteral("Lato"))) {
            QFont interfaceFont(QStringLiteral("Lato"));
            interfaceFont.setPointSizeF(10.0);
            QApplication::setFont(interfaceFont);
        }
        qInfo("Duck Foundry: loaded %d local font files.", duckFontsLoaded);
    }
    loadThemeTokens();

    DAKDesktopWindow window;
    if (application.arguments().contains(QStringLiteral("--self-test"))) {
        QString failure;
        if (!window.runSelfTest(&failure)) {
            qCritical("DAK native desktop smoke test failed: %s", qPrintable(failure));
            return 1;
        }
        qInfo("DAK native desktop smoke test passed.");
        return 0;
    }

    window.show();
    return application.exec();
}
