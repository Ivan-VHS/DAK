// DAK native host desktop — authored and maintained by Ivan-VHS.
// Qt windows are managed by the host OS; this is not the DAK kernel compositor.
#include <QApplication>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QColor>
#include <QCheckBox>
#include <QPixmap>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>
#include <QFrame>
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
#include "app_surfaces.h"
#include "cursor_pack.h"

#include <algorithm>
#include <cmath>

#ifndef DAK_DESKTOP_CATALOG_PATH
#define DAK_DESKTOP_CATALOG_PATH "mora/apps.json"
#endif
#ifndef DAK_DESKTOP_THEME_PATH
#define DAK_DESKTOP_THEME_PATH "mora/theme.json"
#endif
#ifndef DAK_MORA_SYSTEM_APP_PATH
#define DAK_MORA_SYSTEM_APP_PATH "mora/dak-system-app.v1.json"
#endif

#ifndef DAK_POTREBY_EXECUTABLE_PATH
#define DAK_POTREBY_EXECUTABLE_PATH ""
#endif

namespace {

struct NativeLocaleLookupContext {
    QJsonObject locales;
    QByteArray value;
};

const char* nativeLocaleLookup(void* opaque, const char* locale, const char* messageId)
{
    auto* context = static_cast<NativeLocaleLookupContext*>(opaque);
    if (context == nullptr || locale == nullptr || messageId == nullptr) return nullptr;
    const QJsonObject localeObject = context->locales.value(QString::fromUtf8(locale)).toObject();
    const QJsonObject messages = localeObject.value(QStringLiteral("messages")).toObject();
    const QString message = messages.value(QString::fromUtf8(messageId)).toString();
    if (message.isEmpty()) return nullptr;
    context->value = message.toUtf8();
    return context->value.constData();
}

QColor kPage("#080A0C");
QColor kSurface("#11161A");
QColor kRaised("#1B2226");
QColor kText("#F4F6F3");
QColor kSecondary("#D8DFDA");
QColor kMuted("#A2ABA4");
QColor kBrand("#FFD84D");
QColor kBrandHover("#FFE78A");
QColor kBorder("#414B4D");
QColor kSelection("#3D3518");

QString kUiFontFamily = QStringLiteral("Lato");
int kWindowRadius = 20;
int kCardRadius = 17;
int kControlRadius = 12;
int kMinimumTargetPx = 44;
bool kThemeTokensLoaded = false;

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
    QFile file(QString::fromUtf8(DAK_DESKTOP_THEME_PATH));
    if (!file.open(QIODevice::ReadOnly)) {
        const QString installed = QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("../share/duck/mora/theme.json"));
        file.setFileName(installed);
        if (!file.open(QIODevice::ReadOnly)) return;
    }

    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return;

    const QJsonObject root = document.object();
    const QJsonObject palette = root.value("palettes").toObject().value("DAK").toObject();
    if (palette.isEmpty()) return;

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

    const QString configuredFont = root.value("typography").toObject().value("ui").toString();
    if (!configuredFont.isEmpty()) kUiFontFamily = configuredFont;

    const QJsonObject shape = root.value("shape").toObject();
    auto boundedInt = [](const QJsonObject& object, const char* key, int fallback,
                         int minimum, int maximum) {
        const int value = object.value(QLatin1String(key)).toInt(fallback);
        return std::max(minimum, std::min(maximum, value));
    };
    kWindowRadius = boundedInt(shape, "windowRadius", 20, 12, 28);
    kCardRadius = boundedInt(shape, "cardRadius", 17, 10, 24);
    kControlRadius = boundedInt(shape, "controlRadius", 12, 8, 18);
    kMinimumTargetPx = boundedInt(
        root.value("interaction").toObject(), "minimumTargetPx", 44, 40, 64);

    const bool validPalette =
        kPage.isValid() && kSurface.isValid() && kRaised.isValid()
        && kText.isValid() && kSecondary.isValid() && kMuted.isValid()
        && kBrand.isValid() && kBrandHover.isValid()
        && kBorder.isValid() && kSelection.isValid();
    kThemeTokensLoaded = validPalette
        && root.value("appearance").toObject().value("id").toString()
            == QStringLiteral("signal-modern");
}

QString applyThemeTokens(QString style)
{
    const QList<QPair<QString, QString>> replacements{
        {"#080A0C", "@@MORA_PAGE@@"},
        {"#11161A", "@@MORA_SURFACE@@"},
        {"#1B2226", "@@MORA_RAISED@@"},
        {"#F4F6F3", "@@MORA_TEXT@@"},
        {"#D8DFDA", "@@MORA_SECONDARY@@"},
        {"#A2ABA4", "@@MORA_MUTED@@"},
        {"#FFD84D", "@@MORA_BRAND@@"},
        {"#FFE78A", "@@MORA_BRAND_HOVER@@"},
        {"#414B4D", "@@MORA_BORDER@@"},
        {"#3D3518", "@@MORA_SELECTION@@"}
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

QString appWindowStyleSheet()
{
    QString style = QString::fromUtf8(R"(
        QMainWindow { background: #080A0C; color: #F4F6F3; }
        QWidget { color: #F4F6F3; font-family: "%1", "Segoe UI"; font-size: 10pt; }
        QFrame#panel { background: #11161A; border: 1px solid #414B4D; border-radius: 17px; }
        QFrame#softPanel { background: #1B2226; border: 1px solid #414B4D; border-radius: 15px; }
        QLabel[role="muted"] { color: #A2ABA4; }
        QLabel[role="eyebrow"] { color: #FFD84D; font-size: 8pt; font-weight: 700; letter-spacing: 1px; }
        QPushButton { color: #F4F6F3; background: #1B2226; border: 1px solid #414B4D; border-radius: 12px; padding: 10px 15px; min-height: 24px; }
        QPushButton:hover { border-color: #FFD84D; background: #252A25; }
        QPushButton:focus { border: 2px solid #FFE78A; }
        QPushButton:disabled { color: #778079; background: #11161A; border-color: #30383A; }
        QPlainTextEdit, QTreeWidget { background: #11161A; color: #F4F6F3; border: 1px solid #414B4D; border-radius: 12px; padding: 10px; selection-background-color: #3D3518; }
        QHeaderView::section { background: #1B2226; color: #FFD84D; border: 0; padding: 9px; }
        QScrollBar:vertical { background: transparent; width: 10px; margin: 3px; }
        QScrollBar::handle:vertical { background: #414B4D; border-radius: 5px; min-height: 28px; }
        QScrollBar::handle:vertical:hover { background: #687477; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QToolTip { color: #F4F6F3; background: #1B2226; border: 1px solid #414B4D; padding: 6px 8px; }
    )").arg(kUiFontFamily);
    style.replace("border-radius: 17px;", QString("border-radius: %1px;").arg(kCardRadius));
    style.replace("border-radius: 15px;", QString("border-radius: %1px;").arg(std::max(10, kCardRadius - 2)));
    style.replace("border-radius: 12px;", QString("border-radius: %1px;").arg(kControlRadius));
    return applyThemeTokens(style);
}

struct AppInfo {
    QString id;
    QString name;
    QString category;
    QString maturity;
    QString sourcePath;
    QString runtimeBoundary;
    QString documentationUrl;
    QString repositoryUrl;
    QString sourceRevision;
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
            || id == "ventusample-workbench"
            || id == "noi-workbench"
            || id == "builder-upt-workbench";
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
            const QString project = trustedDirectory(root, "source-portfolio/Reaper");
            if (project.isEmpty()
                || trustedFile(root, "source-portfolio/Reaper/pyproject.toml", false).isEmpty()
                || trustedFile(root, "source-portfolio/Reaper/reaper/__main__.py", false).isEmpty()) {
                plan.explanation = "Исходник Reaper не найден в закреплённом каталоге source-portfolio/Reaper.";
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
            const QString project = trustedDirectory(root, "source-portfolio/OPlague");
            const QString entry = trustedFile(root, "source-portfolio/OPlague/oplague_app.py", false);
            if (project.isEmpty() || entry.isEmpty()) {
                plan.explanation = "Исходник OPlague не найден в закреплённом каталоге source-portfolio/OPlague.";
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
                "source-portfolio/Pytyliki/build/Release/pytyliki-gui.exe",
                "source-portfolio/Pytyliki/build/Debug/pytyliki-gui.exe",
                "source-portfolio/Pytyliki/build/pytyliki-gui.exe"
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
                "source-portfolio/VentuSample/build/VentuSample",
                "source-portfolio/VentuSample/build/VentuSample.exe",
                "source-portfolio/VentuSample/build/Release/VentuSample.exe",
                "source-portfolio/VentuSample/build/Debug/VentuSample.exe"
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

        if (id == "builder-upt-workbench") {
            plan.displayName = "Builder-UPT";
            const QString project = trustedDirectory(root, "source-portfolio/Builder-UPT");
            const QString entry = trustedFile(root, "source-portfolio/Builder-UPT/desktop/builder_upt.py", false);
            if (project.isEmpty() || entry.isEmpty()
                || trustedFile(root, "source-portfolio/Builder-UPT/pyproject.toml", false).isEmpty()) {
                plan.explanation = "Полный pinned snapshot Builder-UPT не найден в source-portfolio/Builder-UPT.";
                return plan;
            }
            QStringList prefix;
            const QString interpreter = pythonInterpreter(prefix);
            if (interpreter.isEmpty()) {
                plan.explanation = "Python 3.11+ не найден. Mora не устанавливает Python или Tk.";
                return plan;
            }
            const QString bootstrap = QStringLiteral(
                "import runpy,sys\n"
                "if sys.version_info < (3,11):\n"
                "    raise SystemExit('Builder-UPT requires Python 3.11+')\n"
                "import tkinter\n"
                "sys.path.insert(0,sys.argv[1])\n"
                "runpy.run_path(sys.argv[2],run_name='__main__')"
            );
            plan.program = interpreter;
            plan.arguments = prefix;
            plan.arguments << "-c" << bootstrap << project << entry;
            plan.workingDirectory = project;
            plan.ready = true;
            plan.explanation = "Builder-UPT найден. Python 3.11+ и Tk проверяются при запуске; сборка проекта не начнётся автоматически.";
            return plan;
        }

        if (id == "noi-workbench") {
            plan.displayName = "Noi";
            const QString project = trustedDirectory(root, "source-portfolio/Noi");
            if (project.isEmpty()
                || trustedFile(root, "source-portfolio/Noi/pyproject.toml", false).isEmpty()
                || trustedFile(root, "source-portfolio/Noi/application.py", false).isEmpty()) {
                plan.explanation = "Pinned snapshot Noi не найден в source-portfolio/Noi.";
                return plan;
            }
            const QString executable = QStandardPaths::findExecutable("noi");
            if (executable.isEmpty()) {
                plan.explanation = "Команда noi не найдена. Установите Noi из source-portfolio/Noi и проверьте FFplay/FFmpeg; Mora не устанавливает зависимости.";
                return plan;
            }
            plan.program = executable;
            plan.workingDirectory = project;
            plan.ready = true;
            plan.explanation = "Установленный entry point Noi найден. Видеодвижок и доступные кодеки проверяются самим Noi при запуске.";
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
        const QString applicationDirectory = QCoreApplication::applicationDirPath();
        const QStringList seeds{
            applicationDirectory,
            QDir(applicationDirectory).filePath(QStringLiteral("../share/duck")),
            QDir::currentPath()
        };
        for (const QString& seed : seeds) {
            QDir directory(seed);
            if (!directory.exists()) continue;
            for (int depth = 0; depth < 10; ++depth) {
                const QString manifest = directory.filePath("federation/repositories.v4.json");
                const QString modules = directory.filePath("mora/system-modules.v1.json");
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
    button->setMinimumHeight(kMinimumTargetPx);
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

        QColor glowCenter = kRaised;
        glowCenter.setAlpha(185);
        QColor glowEdge = kSurface;
        glowEdge.setAlpha(90);
        QRadialGradient glow(QPointF(width() * 0.78, height() * 0.18),
                             std::max(width(), height()) * 0.86);
        glow.setColorAt(0.0, glowCenter);
        glow.setColorAt(0.48, glowEdge);
        glow.setColorAt(1.0, kPage);
        painter.fillRect(rect(), glow);

        QPen gridPen(QColor(220, 232, 225, 9), 1);
        painter.setPen(gridPen);
        for (int x = 32; x < width(); x += 64) painter.drawLine(x, 0, x, height());
        for (int y = 32; y < height(); y += 64) painter.drawLine(0, y, width(), y);

        QPainterPath signalSlash;
        signalSlash.moveTo(width() * 0.84, 0);
        signalSlash.lineTo(width() * 0.845, 0);
        signalSlash.lineTo(width() * 0.56, height());
        signalSlash.lineTo(width() * 0.555, height());
        signalSlash.closeSubpath();
        painter.fillPath(signalSlash, QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 10));

        QPainterPath waveform;
        const qreal baseline = height() * 0.78;
        for (int x = 0; x < width(); x += 4) {
            const qreal phase = static_cast<qreal>(x) / std::max(1, width());
            const qreal envelope = 0.35 + 0.65 * std::abs(std::sin(phase * 3.141592653589793));
            const qreal y = baseline
                + std::sin(phase * 37.0) * height() * 0.018 * envelope
                + std::sin(phase * 91.0) * height() * 0.006;
            if (x == 0) waveform.moveTo(x, y);
            else waveform.lineTo(x, y);
        }
        painter.setPen(QPen(QColor(kBrand.red(), kBrand.green(), kBrand.blue(), 24), 1.1));
        painter.drawPath(waveform);

        QLinearGradient lower(0, height() * 0.64, 0, height());
        lower.setColorAt(0.0, QColor(0, 0, 0, 0));
        lower.setColorAt(1.0, QColor(0, 0, 0, 72));
        painter.fillRect(rect(), lower);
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
    explicit AppWindow(const AppInfo& app, ReaperPolicyBridge* policy,
                       const QJsonObject& localeCatalogs, const QString& localeTag,
                       QWidget* owner = nullptr)
        : QMainWindow(owner), app_(app), policy_(policy),
          localeCatalogs_(localeCatalogs), localeTag_(localeTag)
    {
        setWindowFlag(Qt::Window, true);
        setAttribute(Qt::WA_DeleteOnClose, true);
        setProperty("dakAppId", app_.id);
        setWindowTitle(app_.name + " — DAK Desktop");
        if (app_.id == "dak-system") {
            setMinimumSize(900, 600);
            resize(1180, 780);
        } else if (DakAppSurfaces::supports(app_.id)) {
            setMinimumSize(760, 540);
            resize(1000, 720);
        } else {
            setMinimumSize(480, 340);
            resize(720, 470);
        }
        setStyleSheet(appWindowStyleSheet());
        buildContent();
        applyLocale();
    }

    void setLocale(const QJsonObject& localeCatalogs, const QString& localeTag)
    {
        localeCatalogs_ = localeCatalogs;
        localeTag_ = localeTag;
        const Qt::LayoutDirection direction =
            dak_i18n_locale_direction(localeTag_.toUtf8().constData()) == DAK_I18N_DIRECTION_RTL
                ? Qt::RightToLeft : Qt::LeftToRight;
        setLayoutDirection(direction);
        applyLocale();
    }

private:
    AppInfo app_;
    ReaperPolicyBridge* policy_ = nullptr;
    QJsonObject localeCatalogs_;
    QString localeTag_ = "ru";
    QHash<QString, QPointer<QLabel>> localizedLabels_;
    QHash<QString, QString> labelFallbacks_;
    QHash<QString, QPointer<QPushButton>> localizedButtons_;
    QHash<QString, QString> buttonFallbacks_;
    QPointer<QPlainTextEdit> notesEditor_;
    QPointer<QTreeWidget> filesTree_;
    QPointer<QLabel> filePathLabel_;
    bool filePathSelected_ = false;
    QPointer<QLabel> dynamicStatus_;
    QString dynamicStatusId_;
    QString dynamicStatusFallback_;
    QString dynamicStatusArgument_;

    QString nativeText(const char* messageId, const QString& fallback) const
    {
        const QByteArray requested = localeTag_.toUtf8();
        char translated[2048] = {};
        char resolved[DAK_I18N_LOCALE_TAG_MAX] = {};
        NativeLocaleLookupContext context{localeCatalogs_, {}};
        const dak_i18n_status status = dak_i18n_translate(
            requested.constData(), "en", messageId,
            nativeLocaleLookup, &context, translated, sizeof(translated),
            resolved, sizeof(resolved));
        return status == DAK_I18N_OK ? QString::fromUtf8(translated) : fallback;
    }

    QLabel* localizedLabel(const QString& messageId, const QString& fallback,
                           const QString& role = "body")
    {
        const QByteArray id = messageId.toUtf8();
        auto* widget = label(nativeText(id.constData(), fallback), role);
        localizedLabels_.insert(messageId, widget);
        labelFallbacks_.insert(messageId, fallback);
        return widget;
    }

    QPushButton* localizedButton(const QString& messageId, const QString& fallback,
                                 const QString& objectName = {})
    {
        const QByteArray id = messageId.toUtf8();
        auto* widget = actionButton(nativeText(id.constData(), fallback), objectName);
        localizedButtons_.insert(messageId, widget);
        buttonFallbacks_.insert(messageId, fallback);
        return widget;
    }

    void applyLocale()
    {
        const Qt::LayoutDirection direction =
            dak_i18n_locale_direction(localeTag_.toUtf8().constData()) == DAK_I18N_DIRECTION_RTL
                ? Qt::RightToLeft : Qt::LeftToRight;
        setLayoutDirection(direction);
        setWindowTitle(app_.name + " — " + nativeText("app.windowSuffix", "Duck Desktop"));
        for (auto it = localizedLabels_.begin(); it != localizedLabels_.end(); ++it) {
            if (!it.value().isNull()) {
                const QByteArray id = it.key().toUtf8();
                it.value()->setText(nativeText(id.constData(), labelFallbacks_.value(it.key())));
            }
        }
        for (auto it = localizedButtons_.begin(); it != localizedButtons_.end(); ++it) {
            if (!it.value().isNull()) {
                const QByteArray id = it.key().toUtf8();
                it.value()->setText(nativeText(id.constData(), buttonFallbacks_.value(it.key())));
            }
        }
        if (notesEditor_) {
            notesEditor_->setPlaceholderText(nativeText(
                "app.poi.placeholder", "Write a thought, idea or short note…"));
        }
        if (filesTree_) {
            filesTree_->setHeaderLabels({
                nativeText("app.files.name", "Name"),
                nativeText("app.files.type", "Type"),
                nativeText("app.files.size", "Size"),
                nativeText("app.files.modified", "Modified")
            });
        }
        if (filePathLabel_ && !filePathSelected_) {
            filePathLabel_->setText(nativeText("app.files.noFolder", "No folder selected"));
        }
        if (dynamicStatus_) {
            const QByteArray id = dynamicStatusId_.toUtf8();
            QString value = nativeText(id.constData(), dynamicStatusFallback_);
            if (!dynamicStatusArgument_.isNull()) value = value.arg(dynamicStatusArgument_);
            dynamicStatus_->setText(value);
        }
        if (seenIds.contains(id)) {
            if (error) *error = QStringLiteral("Mora catalogue contains duplicate app id: %1").arg(id);
            return {};
        }
        if (mora_app_catalog_validate_entry(idBytes.constData(), panelBytes.constData()) != MORA_APP_CATALOG_OK) {
            if (error) *error = QStringLiteral("Mora catalogue entry %1 has an unsafe or mismatched panel route.").arg(index);
            return {};
        }
        seenIds.insert(id);
    }

    void setDynamicStatus(QLabel* target, const char* messageId, const QString& fallback)
    {
        dynamicStatus_ = target;
        dynamicStatusId_ = QString::fromUtf8(messageId);
        dynamicStatusFallback_ = fallback;
        dynamicStatusArgument_.clear();
        target->setText(nativeText(messageId, fallback));
    }

    void buildContent()
    {
        auto* root = new QWidget;
        auto* layout = new QVBoxLayout(root);
        layout->setContentsMargins(22, 20, 22, 18);
        layout->setSpacing(14);

        layout->addWidget(localizedLabel("category." + app_.category, categoryName(app_.category).toUpper(), "eyebrow"));
        auto* heading = label(app_.name, "heading");
        QFont headingFont = heading->font();
        headingFont.setPointSize(22);
        headingFont.setWeight(QFont::DemiBold);
        heading->setFont(headingFont);
        layout->addWidget(heading);
        const QString maturityKey = app_.maturity.isEmpty() || app_.maturity == "implemented_local_catalog"
            ? "app.maturity.catalog" : app_.maturity.contains("partial") ? "app.maturity.partial"
            : app_.maturity.contains("planned") ? "app.maturity.planned"
            : app_.maturity.contains("specified") ? "app.maturity.specified" : "app.maturity.local";
        layout->addWidget(localizedLabel(maturityKey, maturityText(app_.maturity), "muted"));

        if (app_.id == "dak-system") {
            buildSystemCenter(layout);
        } else if (DakAppSurfaces::supports(app_.id)) {
            DakAppSurfaces::build(app_.id, layout, this, policy_);
        } else if (app_.id == "poi") {
            buildNotes(layout);
        } else if (app_.id == "abriganza") {
            buildFiles(layout);
        } else if (app_.id == "rcc-center") {
            dak_mora_build_rcc_center_panel(layout);
        } else if (app_.id == "ventusample-workbench" || app_.id == "ventusample") {
            buildAudio(layout);
        } else {
            buildCataloguePanel(layout);
        }

        auto* scroll = new QScrollArea(this);
        scroll->setObjectName(QStringLiteral("dak-app-content-scroll"));
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(root);
        setCentralWidget(scroll);
    }

    void buildSystemCenter(QVBoxLayout* layout)
    {
        const QString manifestPath = resolveMoraAsset(
            QStringLiteral("dak-system-app.v1.json"),
            QString::fromUtf8(DAK_MORA_SYSTEM_APP_PATH));
        QFile file(manifestPath);
        if (!file.open(QIODevice::ReadOnly)) {
            auto* warning = label(
                "Манифест DAK System не найден. Системная панель останется закрытой, "
                "пока единый каталог не будет установлен.", "muted");
            warning->setWordWrap(true);
            layout->addWidget(warning);
            return;
        }

        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            layout->addWidget(label("Манифест DAK System повреждён или имеет неверный формат.", "muted"));
            return;
        }

        const QJsonObject root = document.object();
        const QJsonArray modules = root.value(QStringLiteral("sections")).toArray();
        if (root.value(QStringLiteral("schema")).toString()
                != QStringLiteral("dak.system-application.v1")
            || root.value(QStringLiteral("application")).toObject()
                .value(QStringLiteral("id")).toString() != QStringLiteral("dak-system")
            || modules.size() != 22) {
            layout->addWidget(label(
                "Контракт DAK System отклонён: требуется единый manifest с 22 разделами.", "muted"));
            return;
        }

        auto* summary = panel();
        auto* summaryLayout = new QHBoxLayout(summary);
        summaryLayout->setContentsMargins(16, 12, 16, 12);
        summaryLayout->setSpacing(18);
        summaryLayout->addWidget(label("22  SYSTEM DOMAINS", "eyebrow"));
        summaryLayout->addWidget(label("3  KERNEL CORES", "eyebrow"));
        summaryLayout->addWidget(label("55  KERNEL SUBSYSTEMS", "eyebrow"));
        summaryLayout->addStretch(1);
        summaryLayout->addWidget(label("READ-ONLY", "eyebrow"));
        layout->addWidget(summary);

        auto* notice = label(
            "Один интерфейс · один реестр · три владельца ядра. "
            "Все панели читают manifest и evidence; привилегированные операции выключены.",
            "muted");
        notice->setObjectName("dak-system-policy-status");
        notice->setWordWrap(true);
        layout->addWidget(notice);

        auto* filters = new QHBoxLayout;
        auto* search = new QLineEdit;
        search->setObjectName("dak-system-search");
        search->setPlaceholderText("Найти раздел, capability или исходник");
        search->setClearButtonEnabled(true);
        filters->addWidget(search, 2);

        auto* coreFilter = new QComboBox;
        coreFilter->setObjectName("dak-system-core-filter");
        coreFilter->addItem("Все три ядра", "all");
        coreFilter->addItem("Platform Core", "DAK_SYSTEM_CORE_PLATFORM");
        coreFilter->addItem("Execution & Trust Core", "DAK_SYSTEM_CORE_EXECUTION_TRUST");
        coreFilter->addItem("Device & I/O Fabric", "DAK_SYSTEM_CORE_DEVICE_IO");
        filters->addWidget(coreFilter, 1);
        layout->addLayout(filters);

        auto* count = label("22 из 22 разделов", "muted");
        count->setObjectName("dak-system-section-count");
        layout->addWidget(count);

        auto* workspace = new QHBoxLayout;
        workspace->setSpacing(12);

        auto* modulesTree = new QTreeWidget;
        modulesTree->setObjectName("dak-system-modules");
        modulesTree->setColumnCount(3);
        modulesTree->setHeaderLabels({"Системный раздел", "Владелец ядра", "Зрелость"});
        modulesTree->setRootIsDecorated(false);
        modulesTree->setAlternatingRowColors(true);
        modulesTree->setUniformRowHeights(true);
        modulesTree->setSelectionMode(QAbstractItemView::SingleSelection);
        modulesTree->setMinimumWidth(500);
        modulesTree->setColumnWidth(0, 220);
        modulesTree->setColumnWidth(1, 170);
        modulesTree->setColumnWidth(2, 145);

        const auto maturityLabel = [](const QString& maturity) {
            if (maturity == "partial-native") return QStringLiteral("Частично встроено");
            if (maturity == "partial-source") return QStringLiteral("Есть исходники");
            if (maturity == "contract-only") return QStringLiteral("Контракт");
            if (maturity == "policy-only") return QStringLiteral("Reaper policy");
            if (maturity == "shell-only") return QStringLiteral("UI only");
            if (maturity == "test-infrastructure") return QStringLiteral("Тестовая база");
            if (maturity == "external-owner") return QStringLiteral("Внешний владелец");
            return QStringLiteral("Запланировано");
        };

        for (const QJsonValue& value : modules) {
            if (!value.isObject()) continue;
            const QJsonObject module = value.toObject();
            auto* item = new QTreeWidgetItem(modulesTree);
            item->setText(0, module.value(QStringLiteral("title")).toString());
            item->setText(1, module.value(QStringLiteral("core_name")).toString());
            item->setText(2, maturityLabel(module.value(QStringLiteral("maturity")).toString()));
            item->setData(0, Qt::UserRole, module.value(QStringLiteral("slug")).toString());
            item->setData(0, Qt::UserRole + 1, module.value(QStringLiteral("core_id")).toString());
            item->setData(0, Qt::UserRole + 2, module.value(QStringLiteral("description")).toString());
            item->setData(0, Qt::UserRole + 3, module.value(QStringLiteral("required_capability")).toString());
            item->setToolTip(0, module.value(QStringLiteral("id")).toString());
        }

        auto* detail = new QTextBrowser;
        detail->setObjectName("dak-system-details");
        detail->setOpenLinks(false);
        detail->setOpenExternalLinks(false);
        detail->setMinimumWidth(320);
        detail->setFrameShape(QFrame::NoFrame);
        detail->setStyleSheet(
            "QTextBrowser { background: transparent; border: 0; padding: 8px; }");
        workspace->addWidget(modulesTree, 3);
        workspace->addWidget(detail, 2);
        layout->addLayout(workspace, 1);

        auto showModule = [this, modules, detail, notice, maturityLabel](
            QTreeWidgetItem* selected, QTreeWidgetItem*) {
            if (selected == nullptr) return;
            const QString slug = selected->data(0, Qt::UserRole).toString();
            const ReaperPolicyDecision authorization = policy_
                ? policy_->authorizeSystemSection(slug)
                : ReaperPolicyDecision{};

            if (authorization.available && !authorization.allowed) {
                detail->setPlainText(
                    "Reaper отклонил просмотр этого раздела: " + authorization.decision);
                return;
            }
            notice->setText(authorization.available
                ? "Reaper разрешил read-only просмотр. Нативные мутации по-прежнему требуют отдельного adapter."
                : "Reaper runtime недоступен: локальный manifest доступен только для чтения; "
                  "системные операции заблокированы.");

            QJsonObject module;
            for (const QJsonValue& value : modules) {
                const QJsonObject candidate = value.toObject();
                if (candidate.value(QStringLiteral("slug")).toString() == slug) {
                    module = candidate;
                    break;
                }
                if (!directory.cdUp()) break;
            }
            if (module.isEmpty()) {
                detail->setPlainText("Раздел отсутствует в едином manifest.");
                return;
            }

            QString evidenceHtml;
            for (const QJsonValue& path : module.value(QStringLiteral("evidence")).toArray()) {
                evidenceHtml += QStringLiteral("<li><code>%1</code></li>")
                    .arg(path.toString().toHtmlEscaped());
            }
            const QString title = module.value(QStringLiteral("title")).toString().toHtmlEscaped();
            const QString id = module.value(QStringLiteral("id")).toString().toHtmlEscaped();
            const QString owner = module.value(QStringLiteral("core_name")).toString().toHtmlEscaped();
            const QString maturity = maturityLabel(
                module.value(QStringLiteral("maturity")).toString()).toHtmlEscaped();
            const QString capability = module.value(QStringLiteral("required_capability"))
                .toString().toHtmlEscaped();
            const QString description = module.value(QStringLiteral("description"))
                .toString().toHtmlEscaped();
            const QString readiness = module.value(QStringLiteral("readiness"))
                .toString().toHtmlEscaped();
            const QString nextGate = module.value(QStringLiteral("next_gate"))
                .toString().toHtmlEscaped();

            detail->setHtml(QStringLiteral(
                "<h2>%1</h2><p><code>%2</code></p><p>%3</p>"
                "<table><tr><td><b>CORE</b></td><td>%4</td></tr>"
                "<tr><td><b>MATURITY</b></td><td>%5</td></tr>"
                "<tr><td><b>CAPABILITY</b></td><td><code>%6</code></td></tr></table>"
                "<h3>Текущее состояние</h3><p>%7</p>"
                "<h3>Следующий инженерный gate</h3><p>%8</p>"
                "<h3>Исходники и evidence</h3><ul>%9</ul>")
                .arg(title, id, description, owner, maturity, capability,
                     readiness, nextGate, evidenceHtml));
        };

        QObject::connect(modulesTree, &QTreeWidget::currentItemChanged,
                         modulesTree, showModule);

        auto applyFilter = [modulesTree, search, coreFilter, count, detail]() {
            const QString query = search->text().trimmed().toCaseFolded();
            const QString selectedCore = coreFilter->currentData().toString();
            int visible = 0;
            QTreeWidgetItem* firstVisible = nullptr;
            for (int index = 0; index < modulesTree->topLevelItemCount(); ++index) {
                QTreeWidgetItem* item = modulesTree->topLevelItem(index);
                const QString title = item->text(0).toCaseFolded();
                const QString owner = item->text(1).toCaseFolded();
                const QString id = item->toolTip(0).toCaseFolded();
                const QString description = item->data(0, Qt::UserRole + 2).toString().toCaseFolded();
                const QString capability = item->data(0, Qt::UserRole + 3).toString().toCaseFolded();
                const bool queryMatch = query.isEmpty()
                    || title.contains(query) || owner.contains(query) || id.contains(query)
                    || description.contains(query) || capability.contains(query);
                const bool coreMatch = selectedCore == "all"
                    || item->data(0, Qt::UserRole + 1).toString() == selectedCore;
                const bool show = queryMatch && coreMatch;
                item->setHidden(!show);
                if (show) {
                    ++visible;
                    if (firstVisible == nullptr) firstVisible = item;
                }
            }
            count->setText(QString("%1 из 22 разделов").arg(visible));
            if (firstVisible != nullptr && modulesTree->currentItem() != firstVisible) {
                modulesTree->setCurrentItem(firstVisible);
            } else if (firstVisible == nullptr) {
                detail->setPlainText("По текущему фильтру разделы не найдены.");
            }
        };

        QObject::connect(search, &QLineEdit::textChanged, modulesTree,
                         [applyFilter](const QString&) { applyFilter(); });
        QObject::connect(coreFilter, &QComboBox::currentIndexChanged,
                         modulesTree, [applyFilter](int) { applyFilter(); });

        if (modulesTree->topLevelItemCount() != 22) {
            notice->setText("Ошибка каталога: число построенных строк не равно 22.");
            return;
        }
        modulesTree->setCurrentItem(modulesTree->topLevelItem(0));
        applyFilter();
    }

    void buildNotes(QVBoxLayout* layout)
    {
        auto* editor = new QPlainTextEdit;
        editor->setObjectName("poi-note-editor");
        notesEditor_ = editor;
        editor->setPlaceholderText(nativeText("app.poi.placeholder", "Write a thought, idea or short note…"));
        QSettings settings("Ivan-VHS", "DAK Desktop");
        editor->setPlainText(settings.value("notes/poi").toString());
        layout->addWidget(editor, 1);

        auto* footer = new QHBoxLayout;
        auto* state = label({}, "muted");
        setDynamicStatus(state, "app.poi.savedSettings", "Stored locally in Duck settings");
        auto* save = localizedButton("app.poi.save", "Save note");
        footer->addWidget(state, 1);
        footer->addWidget(save);
        layout->addLayout(footer);

        auto* timer = new QTimer(editor);
        timer->setSingleShot(true);
        QObject::connect(editor, &QPlainTextEdit::textChanged, editor, [this, timer, state]() {
            setDynamicStatus(state, "app.poi.unsaved", "Unsaved changes");
            timer->start(450);
        });
        QObject::connect(timer, &QTimer::timeout, editor, [this, editor, state]() {
            QSettings local("Ivan-VHS", "DAK Desktop");
            local.setValue("notes/poi", editor->toPlainText());
            local.sync();
            setDynamicStatus(state, "app.poi.saved", "Saved locally");
        });
        QObject::connect(save, &QPushButton::clicked, editor, [this, timer, editor, state]() {
            timer->stop();
            QSettings local("Ivan-VHS", "DAK Desktop");
            local.setValue("notes/poi", editor->toPlainText());
            local.sync();
            setDynamicStatus(state, "app.poi.saved", "Saved locally");
        });
    }

    void buildFiles(QVBoxLayout* layout)
    {
        auto* description = localizedLabel("app.files.description",
            "Choose a folder to inspect file names and metadata. Duck does not open or run selected items.", "muted");
        layout->addWidget(description);

        auto* tree = new QTreeWidget;
        filesTree_ = tree;
        tree->setObjectName("abriganza-file-list");
        tree->setColumnCount(4);
        tree->setHeaderLabels({nativeText("app.files.name", "Name"), nativeText("app.files.type", "Type"),
                               nativeText("app.files.size", "Size"), nativeText("app.files.modified", "Modified")});
        tree->setRootIsDecorated(false);
        tree->setAlternatingRowColors(false);
        layout->addWidget(tree, 1);

        auto* footer = new QHBoxLayout;
        auto* pathLabel = label(nativeText("app.files.noFolder", "No folder selected"), "muted");
        filePathLabel_ = pathLabel;
        pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto* choose = localizedButton("app.files.chooseFolder", "Choose folder");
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
                this, nativeText("app.files.chooseDialog", "Choose a folder to inspect"), QDir::homePath());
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
                item->setText(1, info.suffix().isEmpty() ? nativeText("app.files.file", "File") : info.suffix().toUpper());
                item->setText(2, info.isFile() ? QLocale().toString(info.size() / 1024.0, 'f', 1) + " " + nativeText("app.files.kib", "KiB") : "—");
                item->setText(3, QLocale().toString(info.lastModified(), QLocale::ShortFormat));
            }
            filePathSelected_ = true;
            pathLabel->setText(path);
            if (entries.isEmpty()) pathLabel->setText(path + " · " + nativeText("app.files.empty", "empty"));
        });
    }

    void buildAudio(QVBoxLayout* layout)
    {
        layout->addWidget(localizedLabel("app.audio.sessionTitle", "Soft arrival · sample session"));
        auto* waveform = new WaveformView;
        auto* waveformPanel = panel();
        auto* panelLayout = new QVBoxLayout(waveformPanel);
        panelLayout->setContentsMargins(12, 12, 12, 12);
        panelLayout->addWidget(waveform);
        layout->addWidget(waveformPanel);

        layout->addWidget(localizedLabel("app.audio.unavailable",
            "This is a visual demo. The audio engine, devices and playback are not connected in this build.", "muted"));

        auto* controls = new QHBoxLayout;
        controls->addWidget(localizedLabel("app.audio.rate", "48 kHz · local session", "muted"), 1);
        auto* unavailable = localizedButton("app.audio.engineUnavailable", "Audio engine not connected");
        unavailable->setEnabled(false);
        controls->addWidget(unavailable);
        layout->addLayout(controls);
        layout->addStretch(1);
    }

    void buildWorkbenchPanel(QVBoxLayout* layout)
    {
        QString description;
        const QString descriptionKey = app_.id == "reaper-workbench" ? "app.workbench.reaper"
            : app_.id == "pytyliki-workbench" ? "app.workbench.pytyliki"
            : app_.id == "oplague-workbench" ? "app.workbench.oplague" : "app.workbench.ventusample";
        if (app_.id == "reaper-workbench") {
            description = nativeText("app.workbench.reaper", "Reaper language, compiler and Studio tools run in user space without kernel or driver privileges.");
        } else if (app_.id == "pytyliki-workbench") {
            description = nativeText("app.workbench.pytyliki", "System diagnostics and CPU profiles are read-only; clocks, voltage and firmware are not modified.");
        } else if (app_.id == "oplague-workbench") {
            description = "Проверка устройств, пакетов и драйверов. Анализ read-only: эта интеграция не устанавливает, не включает и не обновляет драйверы.";
        } else if (app_.id == "ventusample-workbench") {
            description = "Генерация семплов и offline DSP. Эта кнопка не включает real-time audio, аудиодрайверы или доступ к аппаратным устройствам.";
        } else if (app_.id == "noi-workbench") {
            description = "Офлайн-видеоплеер Noi. Для запуска нужны установленный entry point, FFplay/FFmpeg и совместимые медиакодеки.";
        } else if (app_.id == "builder-upt-workbench") {
            description = "Локальная сборочная станция Builder-UPT. Python 3.11+ и Tk проверяются при запуске; выполнение build-команд требует подтверждения в самом приложении.";
        } else {
            description = "Рабочая станция экосистемы. Запуск доступен только через закреплённый и проверенный адаптер.";
        }
        auto* summary = panel();
        auto* summaryLayout = new QVBoxLayout(summary);
        summaryLayout->setContentsMargins(18, 16, 18, 16);
        summaryLayout->setSpacing(9);
        summaryLayout->addWidget(localizedLabel("app.workbench.kicker", "ECOSYSTEM WORKBENCH", "eyebrow"));
        summaryLayout->addWidget(localizedLabel(descriptionKey, description));
        summaryLayout->addWidget(localizedLabel("app.workbench.boundary",
            "Launches a separate host OS application from the trusted Duck directory. It is not a kernel process and grants no extra privileges.",
            "muted"));
        layout->addWidget(summary);

        auto* status = localizedLabel("app.workbench.notReady",
            "This workbench is not ready in the current installation. Check its project files and required runtime.", "muted");
        status->setWordWrap(true);
        layout->addWidget(status);

        auto* controls = new QHBoxLayout;
        auto* launch = localizedButton("app.workbench.launch", "Launch application");
        auto* refresh = localizedButton("app.workbench.refresh", "Check availability");
        controls->addWidget(launch);
        controls->addWidget(refresh);
        controls->addStretch(1);
        layout->addLayout(controls);

        const QString id = app_.id;
        auto refreshStatus = [this, id, status, launch]() {
            const EcosystemLaunchPlan plan = EcosystemWorkbenchLauncher::resolve(id);
            if (plan.ready) {
                setDynamicStatus(status, "app.workbench.ready", "Ready to launch as a separate host process.");
            } else {
                setDynamicStatus(status, "app.workbench.notReady",
                    "This workbench is not ready in the current installation. Check its project files and required runtime.");
            }
            status->setToolTip(plan.explanation);
            launch->setEnabled(plan.ready);
            launch->setToolTip(plan.ready ? plan.program : plan.explanation);
        };
        refreshStatus();
        QObject::connect(refresh, &QPushButton::clicked, this, refreshStatus);
        QObject::connect(launch, &QPushButton::clicked, this, [this, id, status, refreshStatus]() {
            const EcosystemLaunchPlan plan = EcosystemWorkbenchLauncher::resolve(id);
            if (!plan.ready) {
                setDynamicStatus(status, "app.workbench.notReady",
                    "This workbench is not ready in the current installation. Check its project files and required runtime.");
                status->setToolTip(plan.explanation);
                refreshStatus();
                return;
            }
            const auto answer = QMessageBox::question(
                this,
                nativeText("app.workbench.confirmTitle", "Launch application"),
                nativeText("app.workbench.confirmBody", "Open this application as a separate host OS process from the trusted Duck directory? It will not run as a kernel process or receive extra privileges."),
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
                RccUsageJournal::instance().record(id, "action.completed");
            } else {
                RccUsageJournal::instance().record(id, "action.failed");
                status->setText(error);
                refreshStatus();
            }
        });
        layout->addStretch(1);
    }


    void buildWorkspaceSettings(QVBoxLayout* layout)
    {
        layout->addWidget(label("УКАЗАТЕЛЬ И ВВОД", "eyebrow"));
        layout->addWidget(label("DAK Signal Cursor Pack", "heading"));
        layout->addWidget(label(
            "16 геометрических состояний · графитовый контур · белая форма · жёлтый сигнал. "
            "Настройки сохраняются локально в профиле Mora.", "muted"));

        QSettings settings("Ivan-VHS", "DAK Desktop");
        auto* controls = panel();
        auto* controlsLayout = new QVBoxLayout(controls);
        controlsLayout->setContentsMargins(18, 16, 18, 16);
        controlsLayout->setSpacing(12);

        auto* sizeRow = new QHBoxLayout;
        sizeRow->addWidget(label("Размер курсора"));
        auto* sizeSelector = new QComboBox;
        sizeSelector->setObjectName("dak-cursor-size");
        sizeSelector->addItem("24 px · компактный", 24);
        sizeSelector->addItem("32 px · стандартный", 32);
        sizeSelector->addItem("40 px · крупный", 40);
        sizeSelector->addItem("48 px · максимальная видимость", 48);
        const int sizeIndex = sizeSelector->findData(settings.value("input.cursorSize", 32).toInt());
        sizeSelector->setCurrentIndex(sizeIndex >= 0 ? sizeIndex : 1);
        sizeRow->addWidget(sizeSelector, 1);
        controlsLayout->addLayout(sizeRow);

        auto* enabled = new QCheckBox("Использовать DAK Signal Cursor Pack");
        enabled->setObjectName("dak-cursor-enabled");
        enabled->setChecked(settings.value("input.cursorPackEnabled", true).toBool());
        controlsLayout->addWidget(enabled);

        auto* animations = new QCheckBox("Анимировать индикаторы занятости и выполнения");
        animations->setObjectName("dak-cursor-animations");
        animations->setChecked(settings.value("input.cursorAnimations", true).toBool());
        controlsLayout->addWidget(animations);

        auto* previewRow = new QHBoxLayout;
        auto* preview = new QLabel;
        preview->setObjectName("dak-cursor-preview");
        preview->setMinimumSize(72, 64);
        preview->setAlignment(Qt::AlignCenter);
        preview->setStyleSheet(
            "background:#0D0D0D;border:1px solid #3A3A3A;border-radius:12px;");
        auto* previewCopy = label(
            "Живой предпросмотр стандартного указателя. "
            "Другие состояния назначаются по типу элемента интерфейса.", "muted");
        previewCopy->setWordWrap(true);
        previewRow->addWidget(preview, 0, Qt::AlignLeft);
        previewRow->addWidget(previewCopy, 1);
        controlsLayout->addLayout(previewRow);

        auto updatePreview = [sizeSelector, enabled, preview]() {
            if (!enabled->isChecked()) {
                preview->setPixmap(QPixmap());
                preview->setText("OS");
                return;
            }
            const QCursor cursor = DakCursorPack::createCursor(
                DakCursorPack::Kind::Arrow, sizeSelector->currentData().toInt());
            preview->setText(QString());
            preview->setPixmap(cursor.pixmap());
        };
        QObject::connect(sizeSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
                         this, [updatePreview](int) { updatePreview(); });
        QObject::connect(enabled, &QCheckBox::toggled, this,
                         [updatePreview](bool) { updatePreview(); });
        updatePreview();

        auto* footer = new QHBoxLayout;
        auto* status = label("Пакет действует внутри окон Mora.", "muted");
        status->setWordWrap(true);
        auto* apply = actionButton("Применить");
        apply->setObjectName("dak-cursor-apply");
        footer->addWidget(status, 1);
        footer->addWidget(apply);
        controlsLayout->addLayout(footer);
        layout->addWidget(controls);

        auto* boundary = panel();
        auto* boundaryLayout = new QVBoxLayout(boundary);
        boundaryLayout->setContentsMargins(16, 12, 16, 12);
        boundaryLayout->addWidget(label("ГРАНИЦА ИНТЕГРАЦИИ", "eyebrow"));
        auto* boundaryText = label(
            "Курсоры применяются к нативным окнам Mora. Рамки изменения размера, "
            "системные диалоги и указатель за пределами Mora остаются под управлением "
            "Windows или Linux; это не подмена глобального курсора хостовой системы.", "muted");
        boundaryText->setWordWrap(true);
        boundaryLayout->addWidget(boundaryText);
        layout->addWidget(boundary);
        layout->addStretch(1);

        QObject::connect(apply, &QPushButton::clicked, this,
            [sizeSelector, enabled, animations, status]() {
                QSettings local("Ivan-VHS", "DAK Desktop");
                const int size = sizeSelector->currentData().toInt();
                const bool packEnabled = enabled->isChecked();
                const bool motionEnabled = animations->isChecked();
                local.setValue("input.cursorSize", size);
                local.setValue("input.cursorPackEnabled", packEnabled);
                local.setValue("input.cursorAnimations", motionEnabled);
                local.sync();
                if (local.status() != QSettings::NoError) {
                    status->setText("Не удалось сохранить настройки курсора.");
                    return;
                }
                DakCursorPack::applyToApplication(qApp, size, packEnabled, motionEnabled);
                status->setText(packEnabled
                    ? QString("Применено: DAK Signal · %1 px · анимация %2.")
                        .arg(size).arg(motionEnabled ? "включена" : "выключена")
                    : QString("Системный курсор восстановлен · %1 px сохранён для пакета.")
                        .arg(size));
            });
    }

    void buildCataloguePanel(QVBoxLayout* layout)
    {
        if (EcosystemWorkbenchLauncher::supports(app_.id)) {
            buildWorkbenchPanel(layout);
            return;
        }
        RccUsageJournal::instance().record(
            app_.id,
            app_.maturity.contains("partial")
                ? "surface.partial" : "surface.missing");
        auto* info = panel();
        auto* infoLayout = new QVBoxLayout(info);
        infoLayout->setContentsMargins(18, 16, 18, 16);
        infoLayout->setSpacing(8);
        infoLayout->addWidget(label("PROJECT WORKBENCH · READ-ONLY ENTRY", "eyebrow"));
        if (!app_.runtimeBoundary.isEmpty()) {
            infoLayout->addWidget(label(app_.runtimeBoundary));
        }
        if (!app_.sourcePath.isEmpty()) {
            infoLayout->addWidget(label("Исходники: " + app_.sourcePath, "muted"));
        }
        if (!app_.sourceRevision.isEmpty()) {
            infoLayout->addWidget(label("Закреплённый commit: " + app_.sourceRevision, "muted"));
        }
        infoLayout->addWidget(label(
            "Панель доступна внутри Mora. Отдельный исполняемый адаптер для этого проекта пока не разрешён; "
            "исходники не собираются и не запускаются автоматически.",
            "muted"));
        auto* links = new QHBoxLayout;
        auto* source = actionButton("Открыть исходный репозиторий");
        source->setEnabled(!app_.repositoryUrl.isEmpty());
        auto* documentation = actionButton("Документация");
        documentation->setEnabled(!app_.documentationUrl.isEmpty());
        links->addWidget(source);
        links->addWidget(documentation);
        links->addStretch(1);
        infoLayout->addLayout(links);
        QObject::connect(source, &QPushButton::clicked, this, [url = app_.repositoryUrl]() {
            if (!url.isEmpty()) QDesktopServices::openUrl(QUrl(url));
        });
        QObject::connect(documentation, &QPushButton::clicked, this, [url = app_.documentationUrl]() {
            if (!url.isEmpty()) QDesktopServices::openUrl(QUrl(url));
        });
        layout->addWidget(info);
        layout->addStretch(1);
    }
};

class DAKDesktopWindow final : public QMainWindow {
public:
    explicit DAKDesktopWindow(QWidget* parent = nullptr)
        : QMainWindow(parent)
    {
        setWindowTitle("Mora — DAK");
        setWindowIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        setMinimumSize(1120, 720);
        resize(1440, 900);
        QSettings settings("Ivan-VHS", "DAK Desktop");
        settings.remove("shell/visual-profile");
        settings.setValue("shell/appearance", QStringLiteral("signal-modern"));
        loadCatalogue();
        buildInterface();
        const int cursorSize = settings.value("input.cursorSize", 32).toInt();
        const bool cursorPackEnabled = settings.value("input.cursorPackEnabled", true).toBool();
        const bool cursorAnimations = settings.value("input.cursorAnimations", true).toBool();
        DakCursorPack::applyToApplication(
            qApp, cursorSize, cursorPackEnabled, cursorAnimations);
        setupSystemTray();
        statusBar()->showMessage("Нативное окно Qt · управление окнами выполняет Windows/Linux", 6000);

        QSettings settings("Ivan-VHS", "DAK Desktop");
        const QString savedLocale = settings.value("locale/tag").toString();
        const QString systemLocale = QLocale::system().name().replace('_', '-');
        if (!normalizeLocale(savedLocale.isEmpty() ? systemLocale : savedLocale, &currentLocaleTag_)) {
            currentLocaleTag_ = "ru";
        }
        applyLocaleEnvironment();
        buildInterface();

        QSettings geometrySettings("Ivan-VHS", "DAK Desktop");
        const QByteArray geometry = geometrySettings.value("shell/geometry").toByteArray();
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
        if (!kThemeTokensLoaded || kBrand != QColor("#FFD84D")
            || kPage != QColor("#080A0C") || kUiFontFamily.isEmpty()) {
            return fail("The unified Signal Modern theme could not be loaded from mora/theme.json.");
        }
        QString cursorFailure;
        if (!DakCursorPack::selfTest(&cursorFailure)) {
            return fail("DAK cursor pack self-test failed: " + cursorFailure);
        }
        if (findChild<QComboBox*>(QStringLiteral("mora-profile-selector"))) {
            return fail("The obsolete multi-profile selector is still present.");
        }

        const QStringList workbenches{
            "reaper-workbench", "pytyliki-workbench",
            "oplague-workbench", "ventusample-workbench",
            "noi-workbench", "builder-upt-workbench"
        };
        for (const QString& id : workbenches) {
            if (!EcosystemWorkbenchLauncher::supports(id)) {
                return fail("An ecosystem workbench is missing from the native launch allowlist.");
            }
        }
        if (EcosystemWorkbenchLauncher::supports("untrusted-command")) {
            return fail("The ecosystem launch allowlist accepts an unknown identifier.");
        }
        const QStringList peerWorkbenches{
            "reaper-workbench", "pytyliki-workbench", "oplague-workbench",
            "ventusample-workbench", "sam-workbench", "dind-workbench",
            "potreby-workbench", "kaskad-workbench", "kungen-workbench",
            "noi-workbench", "builder-upt-workbench"
        };
        for (const QString& id : peerWorkbenches) {
            const AppInfo app = findApp(id);
            if (app.id != id || app.sourcePath.isEmpty() || app.sourceRevision.isEmpty()
                || app.repositoryUrl.isEmpty() || app.documentationUrl.isEmpty()) {
                return fail("A peer workbench is missing its pinned source metadata in mora/apps.json.");
            }
        }
        auto* appsButton = findChild<QPushButton*>("nav-apps");
        if (!appsButton) return fail("The native app navigation control is missing.");
        appsButton->click();
        if (pageStack_->currentWidget() != appsPage_) {
            return fail("The Applications navigation action did not change pages.");
        }
        openDesignWorkspace();
        openAppWindow("dak-system");
        QApplication::processEvents();
        const QPointer<AppWindow> systemWindow = windows_.value(QStringLiteral("dak-system"));
        auto* systemModules = systemWindow
            ? systemWindow->findChild<QTreeWidget*>(QStringLiteral("dak-system-modules"))
            : nullptr;
        if (!systemModules || systemModules->topLevelItemCount() != 22) {
            return fail("The single DAK System application did not load all 22 sections.");
        }
        const QStringList nativeApplications{
            "cockos", "kavun", "kabon", "gloverty", "po", "illidia", "unify"
        };
        for (const QString& id : nativeApplications) {
            if (!DakAppSurfaces::supports(id)) {
                return fail("A first-party application is missing from the native surface registry: " + id);
            }
            openAppWindow(id);
            QApplication::processEvents();
            const QPointer<AppWindow> appWindow = windows_.value(id);
            if (!appWindow || !appWindow->findChild<QWidget*>(
                    QStringLiteral("dak-app-surface-") + id)) {
                return fail("A first-party native application surface did not build: " + id);
            }
        }
        if (DakAppSurfaces::supports("untrusted-app")) {
            return fail("The native application surface registry accepts an unknown identifier.");
        }
        int nativeWindows = 0;
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (widget->property("dakAppId").isValid()) ++nativeWindows;
        }
        if (nativeWindows < 4) {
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
    QJsonObject nativeLocaleCatalogs_;
    QStringList registeredLocaleTags_;
    QString currentLocaleTag_ = "ru";
    QComboBox* localeSelector_ = nullptr;
    QLabel* localeStatus_ = nullptr;
    QLabel* chromeWorkspaceLabel_ = nullptr;
    QLabel* workspaceKicker_ = nullptr;
    QLabel* workspaceLanguageLabel_ = nullptr;
    QLabel* workspaceHeading_ = nullptr;
    QLabel* workspaceDescription_ = nullptr;
    QPushButton* navHomeButton_ = nullptr;
    QPushButton* navAppsButton_ = nullptr;
    QPushButton* navWorkspaceButton_ = nullptr;
    QPushButton* workspaceOpenSetButton_ = nullptr;
    QPushButton* settingsButton_ = nullptr;
    QPushButton* powerButton_ = nullptr;
    QHash<QString, QPointer<QLabel>> localizedLabels_;
    QHash<QString, QString> localizedLabelFallbacks_;
    QHash<QString, QPointer<QPushButton>> localizedButtons_;
    QHash<QString, QString> localizedButtonFallbacks_;
    QHash<QString, QPointer<AppWindow>> windows_;

    static bool normalizeLocale(const QString& input, QString* output)
    {
        if (output == nullptr) return false;
        const QByteArray requested = input.trimmed().toUtf8();
        char canonical[DAK_I18N_LOCALE_TAG_MAX] = {};
        if (dak_i18n_locale_normalize(requested.constData(), canonical, sizeof(canonical)) != DAK_I18N_OK) {
            return false;
        }
        *output = QString::fromLatin1(canonical);
        return true;
    }

    void loadNativeLocaleCatalog()
    {
        QFile file(QString::fromUtf8(DAK_MORA_NATIVE_CATALOG_PATH));
        if (!file.open(QIODevice::ReadOnly)) return;
        QJsonParseError error{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) return;
        nativeLocaleCatalogs_ = document.object().value(QStringLiteral("locales")).toObject();
    }

    void loadLocaleRegistry()
    {
        QFile file(QString::fromUtf8(DAK_MORA_I18N_LANGUAGES_PATH));
        if (!file.open(QIODevice::ReadOnly)) return;
        QJsonParseError error{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) return;
        const QJsonArray tags = document.object().value(QStringLiteral("languages")).toArray();
        for (const QJsonValue& value : tags) {
            const QString tag = value.toString();
            QString normalized;
            if (!normalizeLocale(tag, &normalized) || normalized != tag) continue;
            if (!registeredLocaleTags_.contains(tag)) registeredLocaleTags_.append(tag);
        }
    }

    QString nativeText(const char* messageId, const QString& fallback) const
    {
        const QByteArray requested = currentLocaleTag_.toUtf8();
        const QByteArray key(messageId);
        char translated[1024] = {};
        char resolved[DAK_I18N_LOCALE_TAG_MAX] = {};
        NativeLocaleLookupContext context{nativeLocaleCatalogs_, {}};
        const dak_i18n_status status = dak_i18n_translate(
            requested.constData(), "en", key.constData(),
            nativeLocaleLookup, &context,
            translated, sizeof(translated), resolved, sizeof(resolved));
        return status == DAK_I18N_OK ? QString::fromUtf8(translated) : fallback;
    }

    QLabel* localizedLabel(const QString& messageId, const QString& fallback,
                           const QString& role = "body")
    {
        const QByteArray id = messageId.toUtf8();
        auto* widget = label(nativeText(id.constData(), fallback), role);
        localizedLabels_.insert(messageId, widget);
        localizedLabelFallbacks_.insert(messageId, fallback);
        return widget;
    }

    QPushButton* localizedButton(const QString& messageId, const QString& fallback,
                                 const QString& objectName = {})
    {
        const QByteArray id = messageId.toUtf8();
        auto* widget = actionButton(nativeText(id.constData(), fallback), objectName);
        localizedButtons_.insert(messageId, widget);
        localizedButtonFallbacks_.insert(messageId, fallback);
        return widget;
    }

    void applyLocaleEnvironment()
    {
        const QLocale locale(currentLocaleTag_);
        QLocale::setDefault(locale);
        const Qt::LayoutDirection direction =
            dak_i18n_locale_direction(currentLocaleTag_.toUtf8().constData()) == DAK_I18N_DIRECTION_RTL
                ? Qt::RightToLeft : Qt::LeftToRight;
        setLayoutDirection(direction);
        updateClock();
    }

    void updateLocaleStatus()
    {
        if (localeStatus_ == nullptr) return;
        char chain[DAK_I18N_LOCALE_CHAIN_MAX][DAK_I18N_LOCALE_TAG_MAX] = {};
        size_t chainCount = 0U;
        bool hasCatalog = false;
        if (currentLocaleTag_ == "en") {
            hasCatalog = true;
        } else if (dak_i18n_locale_fallback_chain(currentLocaleTag_.toUtf8().constData(), "en",
                       chain, DAK_I18N_LOCALE_CHAIN_MAX, &chainCount) == DAK_I18N_OK) {
            for (size_t index = 0U; index < chainCount; ++index) {
                if (qstrcmp(chain[index], "en") != 0 &&
                    nativeLocaleCatalogs_.contains(QString::fromLatin1(chain[index]))) {
                    hasCatalog = true;
                    break;
                }
            }
        }
        localeStatus_->setText(hasCatalog
            ? nativeText("workspace.translationPartial",
                "Core navigation is localized; remaining native panels still need translation and review.")
            : nativeText("workspace.localeMissing",
                "No reviewed language pack is installed. Integrated strings use English fallback; legacy native panels may retain source text."));
    }

    void applyLocaleToVisibleChrome()
    {
        if (chromeWorkspaceLabel_) chromeWorkspaceLabel_->setText(nativeText("chrome.workspace", "Workspace"));
        if (globalSearch_) globalSearch_->setPlaceholderText(nativeText("chrome.search", "Search Duck · Ctrl+K"));
        if (navHomeButton_) {
            navHomeButton_->setAccessibleName(nativeText("nav.home", "Home"));
            navHomeButton_->setToolTip(navHomeButton_->accessibleName());
        }
        if (navAppsButton_) {
            navAppsButton_->setAccessibleName(nativeText("nav.apps", "Applications"));
            navAppsButton_->setToolTip(navAppsButton_->accessibleName());
        }
        if (navWorkspaceButton_) {
            navWorkspaceButton_->setAccessibleName(nativeText("nav.workspace", "Workspace"));
            navWorkspaceButton_->setToolTip(navWorkspaceButton_->accessibleName());
        }
        if (workspaceLanguageLabel_) workspaceLanguageLabel_->setText(nativeText("workspace.language", "Interface language"));
        if (workspaceOpenSetButton_) workspaceOpenSetButton_->setText(nativeText("workspace.openSet", "Open workspace set"));
        if (workspaceKicker_) workspaceKicker_->setText(nativeText("workspace.kicker", "WORKSPACE MODE"));
        if (workspaceHeading_) workspaceHeading_->setText(nativeText("workspace.title", "Three windows. One flow."));
        if (workspaceDescription_) workspaceDescription_->setText(nativeText(
            "workspace.description", "Applications open in independent top-level host windows."));
        for (auto it = localizedLabels_.begin(); it != localizedLabels_.end(); ++it) {
            if (!it.value().isNull()) {
                const QByteArray id = it.key().toUtf8();
                it.value()->setText(nativeText(id.constData(), localizedLabelFallbacks_.value(it.key())));
            }
        }
        for (auto it = localizedButtons_.begin(); it != localizedButtons_.end(); ++it) {
            if (!it.value().isNull()) {
                const QByteArray id = it.key().toUtf8();
                it.value()->setText(nativeText(id.constData(), localizedButtonFallbacks_.value(it.key())));
            }
        }
        if (appsSearch_) appsSearch_->setPlaceholderText(nativeText("apps.search", "Search by name or task"));
        if (categoryFilter_) {
            categoryFilter_->setItemText(0, nativeText("apps.categoryAll", "All applications"));
            categoryFilter_->setItemText(1, nativeText("apps.categoryCreative", "Creative"));
            categoryFilter_->setItemText(2, nativeText("apps.categoryWork", "Work"));
            categoryFilter_->setItemText(3, nativeText("apps.categorySystem", "System"));
        }
        if (settingsButton_) {
            settingsButton_->setAccessibleName(nativeText("nav.settings", "Settings"));
            settingsButton_->setToolTip(settingsButton_->accessibleName());
        }
        if (powerButton_) {
            powerButton_->setAccessibleName(nativeText("nav.close", "Close Duck"));
            powerButton_->setToolTip(powerButton_->accessibleName());
        }
        updateLocaleStatus();
        updateClock();
        rebuildAppsGrid();
    }

    void selectLocale(const QString& requested)
    {
        QString normalized;
        if (!normalizeLocale(requested, &normalized)) {
            if (localeStatus_) localeStatus_->setText(nativeText("workspace.localeInvalid", "Invalid BCP-47 locale tag."));
            return;
        }
        currentLocaleTag_ = normalized;
        if (localeSelector_) {
            const int index = localeSelector_->findData(currentLocaleTag_);
            if (index >= 0 && index != localeSelector_->currentIndex()) {
                const bool wasBlocked = localeSelector_->blockSignals(true);
                localeSelector_->setCurrentIndex(index);
                localeSelector_->blockSignals(wasBlocked);
            }
        }
        QSettings settings("Ivan-VHS", "DAK Desktop");
        settings.setValue("locale/tag", currentLocaleTag_);
        settings.sync();
        applyLocaleEnvironment();
        applyLocaleToVisibleChrome();
        for (auto it = windows_.begin(); it != windows_.end(); ++it) {
            if (!it.value().isNull()) it.value()->setLocale(nativeLocaleCatalogs_, currentLocaleTag_);
        }
    }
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
    ReaperPolicyBridge policy_;
    QSystemTrayIcon* trayIcon_ = nullptr;

    void setupSystemTray()
    {
        if (!QSystemTrayIcon::isSystemTrayAvailable()) return;

        trayIcon_ = new QSystemTrayIcon(
            style()->standardIcon(QStyle::SP_ComputerIcon), this);
        trayIcon_->setToolTip(QStringLiteral("Mora — DAK desktop"));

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
        QFile file(QString::fromUtf8(DAK_DESKTOP_CATALOG_PATH));
        if (!file.open(QIODevice::ReadOnly)) {
            const QString installed = QDir(QCoreApplication::applicationDirPath())
                .filePath(QStringLiteral("../share/duck/mora/apps.json"));
            file.setFileName(installed);
            if (!file.open(QIODevice::ReadOnly)) return;
        }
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
                "partial_native_workbench",
                object.value("path").toString(),
                object.value("runtime_boundary").toString(),
                object.value("documentation_url").toString(),
                object.value("repository_url").toString(),
                object.value("source_revision").toString()
            };
            const bool exists = std::any_of(apps_.cbegin(), apps_.cend(),
                [&app](const AppInfo& current) { return current.id == app.id; });
            if (!exists && !app.id.isEmpty() && !app.name.isEmpty()) apps_.push_back(app);
        }
    }

    void buildInterface()
    {
        QString shellStyle = QString::fromUtf8(R"(
            QMainWindow { background: #080A0C; color: #F4F6F3; }
            QWidget { color: #F4F6F3; font-family: "%1", "Segoe UI"; font-size: 10pt; }
            QLabel[role="muted"] { color: #A2ABA4; }
            QLabel[role="eyebrow"] { color: #FFD84D; font-size: 8pt; font-weight: 700; letter-spacing: 1.1px; }
            QLabel[role="title"] { color: #F4F6F3; font-size: 25pt; font-weight: 700; }
            QLabel[role="subtitle"] { color: #D8DFDA; font-size: 11pt; }
            QFrame#panel { background: rgba(17,22,26,232); border: 1px solid #414B4D; border-radius: 20px; }
            QFrame#softPanel { background: rgba(27,34,38,220); border: 1px solid #414B4D; border-radius: 17px; }
            QPushButton { color: #F4F6F3; background: rgba(27,34,38,225); border: 1px solid #414B4D; border-radius: 12px; padding: 10px 15px; min-height: 24px; text-align: left; }
            QPushButton:hover { border-color: #FFD84D; background: #252A25; }
            QPushButton:focus { border: 2px solid #FFE78A; }
            QPushButton:checked { color: #080A0C; background: #FFD84D; border-color: #FFD84D; }
            QPushButton:disabled { color: #778079; background: #11161A; border-color: #30383A; }
            QPushButton#appTile { background: rgba(27,34,38,232); border-radius: 17px; min-height: 88px; }
            QPushButton#appTile:hover { background: #252A25; border-color: #FFD84D; }
            QLineEdit, QComboBox { color: #F4F6F3; background: rgba(17,22,26,230); border: 1px solid #414B4D; border-radius: 12px; padding: 10px 14px; min-height: 26px; selection-background-color: #3D3518; }
            QLineEdit:focus, QComboBox:focus { border: 2px solid #FFE78A; }
            QComboBox::drop-down { border: 0; width: 28px; }
            QScrollArea { border: 0; background: transparent; }
            QScrollBar:vertical { background: transparent; width: 10px; margin: 3px; }
            QScrollBar::handle:vertical { background: #414B4D; border-radius: 5px; min-height: 28px; }
            QScrollBar::handle:vertical:hover { background: #687477; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
            QStatusBar { color: #A2ABA4; background: #11161A; border-top: 1px solid #414B4D; }
            QToolTip { color: #F4F6F3; background: #1B2226; border: 1px solid #414B4D; padding: 6px 8px; }
        )").arg(kUiFontFamily);
        shellStyle.replace("border-radius: 20px;", QString("border-radius: %1px;").arg(kWindowRadius));
        shellStyle.replace("border-radius: 17px;", QString("border-radius: %1px;").arg(kCardRadius));
        shellStyle.replace("border-radius: 12px;", QString("border-radius: %1px;").arg(kControlRadius));
        setStyleSheet(applyThemeTokens(shellStyle));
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
        bar->setFixedHeight(64);
        auto* layout = new QHBoxLayout(bar);
        layout->setContentsMargins(26, 6, 26, 6);
        layout->setSpacing(14);

        auto* brand = label("DAK", "eyebrow");
        QFont brandFont = brand->font();
        brandFont.setPointSize(15);
        brandFont.setWeight(QFont::Bold);
        brand->setFont(brandFont);
        layout->addWidget(brand);
        chromeWorkspaceLabel_ = label(nativeText("chrome.workspace", "Workspace"), "muted");
        layout->addWidget(chromeWorkspaceLabel_);
        layout->addStretch(1);
        auto* sessionTag = label("SIGNAL MODERN", "eyebrow");
        sessionTag->setObjectName(QStringLiteral("native-session-tag"));
        layout->addWidget(sessionTag);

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
        globalSearch_->setPlaceholderText(nativeText("chrome.search", "Search Duck · Ctrl+K"));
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
        rail->setFixedWidth(72);
        auto* layout = new QVBoxLayout(rail);
        layout->setContentsMargins(0, 4, 0, 4);
        layout->setSpacing(9);

        navigationGroup_ = new QButtonGroup(this);
        navigationGroup_->setExclusive(true);

        const QList<QPair<QString, QString>> items{
            {"⌂", nativeText("nav.home", "Home")},
            {"▦", nativeText("nav.apps", "Applications")},
            {"▱", nativeText("nav.workspace", "Workspace")}
        };
        const QStringList ids{"nav-home", "nav-apps", "nav-workspace"};
        for (int i = 0; i < items.size(); ++i) {
            auto* button = new QPushButton(items[i].first);
            button->setObjectName(ids[i]);
            button->setAccessibleName(items[i].second);
            button->setToolTip(items[i].second);
            if (i == 0) navHomeButton_ = button;
            if (i == 1) navAppsButton_ = button;
            if (i == 2) navWorkspaceButton_ = button;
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

        settingsButton_ = new QPushButton("⚙");
        auto* settings = settingsButton_;
        settings->setAccessibleName(nativeText("nav.settings", "Settings"));
        settings->setToolTip(settings->accessibleName());
        settings->setFixedSize(48, 48);
        layout->addWidget(settings);
        QObject::connect(settings, &QPushButton::clicked, this, [this]() {
            SettingsCenterDialog dialog(this);
            dialog.exec();
        });

        powerButton_ = new QPushButton("⏻");
        auto* power = powerButton_;
        power->setAccessibleName(nativeText("nav.close", "Close Duck"));
        power->setToolTip(power->accessibleName());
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
        mainColumn->addWidget(localizedLabel("home.kicker", "YOUR SPACE", "eyebrow"));
        mainColumn->addWidget(localizedLabel("home.title", "Welcome.", "title"));
        mainColumn->addWidget(localizedLabel("home.subtitle", "Everything within reach. Your windows, one shared workspace.", "subtitle"));

        auto* pinnedHeading = new QHBoxLayout;
        pinnedHeading->addWidget(localizedLabel("home.pinned", "Pinned"));
        pinnedHeading->addStretch(1);
        auto* allApps = localizedButton("home.allApps", "All applications  →");
        allApps->setObjectName("open-all-apps");
        pinnedHeading->addWidget(allApps);
        mainColumn->addLayout(pinnedHeading);
        QObject::connect(allApps, &QPushButton::clicked, this, [this]() { showPage(1); });

        auto* pinned = new QGridLayout;
        pinned->setSpacing(10);
        const QList<QPair<QString, QString>> pinnedApps{
            {"abriganza", "home.tile.files"},
            {"poi", "home.tile.notes"},
            {"reaper-workbench", "home.tile.language"},
            {"ventusample-workbench", "home.tile.audio"}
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
        recentHeader->addWidget(localizedLabel("home.recent", "Recent work"));
        recentHeader->addStretch(1);
        recentHeader->addWidget(localizedLabel("home.local", "Local", "muted"));
        recentLayout->addLayout(recentHeader);
        recentLayout->addWidget(localizedLabel("home.recentDescription", "Documents and projects opened in native DAK applications will appear here.", "muted"));
        recentLayout->addStretch(1);
        mainColumn->addWidget(recent, 1);
        root->addLayout(mainColumn, 3);

        auto* side = new QVBoxLayout;
        side->setSpacing(12);
        auto* session = panel();
        auto* sessionLayout = new QVBoxLayout(session);
        sessionLayout->setContentsMargins(16, 14, 16, 16);
        sessionLayout->addWidget(localizedLabel("home.session", "SESSION", "eyebrow"));
        sessionLayout->addWidget(localizedLabel("home.nativeDesktop", "Native DAK", "heading"));
        sessionLayout->addWidget(localizedLabel("home.hostSessionDescription", "Runs as a separate application on the host operating system.", "muted"));
        sessionLayout->addWidget(localizedLabel("home.windowsLabel", "OS windows", "muted"));
        sessionLayout->addWidget(localizedLabel("home.enabled", "Enabled"));
        sessionLayout->addWidget(localizedLabel("home.kernelServices", "Duck kernel services", "muted"));
        sessionLayout->addWidget(localizedLabel("home.notConnected", "Not connected yet"));
        side->addWidget(session);

        auto* quick = panel();
        auto* quickLayout = new QVBoxLayout(quick);
        quickLayout->setContentsMargins(16, 14, 16, 16);
        quickLayout->addWidget(localizedLabel("home.quickActions", "QUICK ACTIONS", "eyebrow"));
        auto* openWorkspace = localizedButton("home.openWorkspace", "Open three windows");
        openWorkspace->setObjectName("open-design-workspace");
        quickLayout->addWidget(openWorkspace);
        auto* browseApps = localizedButton("home.appCatalog", "Application catalog");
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

        layout->addWidget(localizedLabel("apps.kicker", "MORA COMMONS", "eyebrow"));
        layout->addWidget(localizedLabel("apps.title", "Applications", "title"));
        layout->addWidget(localizedLabel("apps.subtitle", "Familiar tools. One space. Independent native windows.", "subtitle"));

        auto* filters = new QHBoxLayout;
        appsSearch_ = new QLineEdit;
        appsSearch_->setObjectName("apps-search");
        appsSearch_->setPlaceholderText(nativeText("apps.search", "Search by name or task"));
        appsSearch_->setClearButtonEnabled(true);
        filters->addWidget(appsSearch_, 2);
        categoryFilter_ = new QComboBox;
        categoryFilter_->addItem(nativeText("apps.categoryAll", "All applications"), "all");
        categoryFilter_->addItem(nativeText("apps.categoryCreative", "Creative"), "creative");
        categoryFilter_->addItem(nativeText("apps.categoryWork", "Work"), "work");
        categoryFilter_->addItem(nativeText("apps.categorySystem", "System"), "system");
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
        workspaceKicker_ = label(nativeText("workspace.kicker", "WORKSPACE MODE"), "eyebrow");
        workspaceHeading_ = label(nativeText("workspace.title", "Three windows. One flow."), "title");
        workspaceDescription_ = label(nativeText("workspace.description",
            "Applications open in independent top-level host windows."), "subtitle");
        layout->addWidget(workspaceKicker_);
        layout->addWidget(workspaceHeading_);
        layout->addWidget(workspaceDescription_);

        workspaceLanguageLabel_ = label(nativeText("workspace.language", "Interface language"), "eyebrow");
        layout->addWidget(workspaceLanguageLabel_);
        localeSelector_ = new QComboBox;
        localeSelector_->setObjectName("native-locale-selector");
        QStringList localeTags = registeredLocaleTags_;
        if (!localeTags.contains(currentLocaleTag_)) localeTags.append(currentLocaleTag_);
        for (const QString& tag : localeTags) {
            const QLocale locale(tag);
            const QString displayName = QLocale::languageToString(locale.language());
            localeSelector_->addItem((displayName.isEmpty() ? tag : displayName) + " · " + tag, tag);
        }
        const int selectedLocaleIndex = localeSelector_->findData(currentLocaleTag_);
        if (selectedLocaleIndex >= 0) localeSelector_->setCurrentIndex(selectedLocaleIndex);
        layout->addWidget(localeSelector_);
        localeStatus_ = label({}, "muted");
        localeStatus_->setObjectName("native-locale-status");
        layout->addWidget(localeStatus_);
        QObject::connect(localeSelector_,
            QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
                if (localeSelector_ && index >= 0) {
                    selectLocale(localeSelector_->itemData(index).toString());
                }
            });
        updateLocaleStatus();

        workspaceOpenSetButton_ = actionButton(nativeText("workspace.openSet", "Open workspace set"));
        auto* openSet = workspaceOpenSetButton_;
        openSet->setObjectName("open-design-workspace");
        openSet->setMinimumHeight(48);
        layout->addWidget(openSet, 0, Qt::AlignLeft);
        QObject::connect(openSet, &QPushButton::clicked, this, [this]() { openDesignWorkspace(); });

        auto* cards = new QGridLayout;
        cards->setSpacing(12);
        const QList<QPair<QString, QString>> entries{
            {"abriganza", "home.tile.files"},
            {"poi", "home.tile.notes"},
            {"ventusample-workbench", "home.tile.audio"}
        };
        for (int i = 0; i < entries.size(); ++i) {
            const AppInfo info = findApp(entries[i].first);
            auto* tile = makeAppTile(info, entries[i].second);
            cards->addWidget(tile, 0, i);
        }
        layout->addLayout(cards);
        layout->addWidget(localizedLabel("workspace.technicalBoundary",
            "Each window is a separate top-level host OS window with its own frame, focus and native window-manager movement.", "muted"));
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
        QString subtitleText;
        if (subtitle.startsWith("home.tile.")) {
            const QHash<QString, QString> fallbacks{
                {"home.tile.files", "Files and archives"},
                {"home.tile.notes", "Quick notes"},
                {"home.tile.language", "Language and toolchain"},
                {"home.tile.audio", "Audio and DSP"}
            };
            subtitleText = nativeText(subtitle.toUtf8().constData(), fallbacks.value(subtitle, subtitle));
            auto* subtitleLabel = label(subtitleText, "muted");
            localizedLabels_.insert(subtitle, subtitleLabel);
            localizedLabelFallbacks_.insert(subtitle, fallbacks.value(subtitle, subtitle));
            textColumn->addWidget(subtitleLabel);
        } else {
            const QString category = nativeText(
                ("category." + app.category).toUtf8().constData(), categoryName(app.category));
            const QString maturityKey = app.maturity.isEmpty() || app.maturity == "implemented_local_catalog"
                ? "app.maturity.catalog" : app.maturity.contains("partial") ? "app.maturity.partial"
                : app.maturity.contains("planned") ? "app.maturity.planned"
                : app.maturity.contains("specified") ? "app.maturity.specified" : "app.maturity.local";
            subtitleText = subtitle.isEmpty()
                ? category + " · " + nativeText(maturityKey.toUtf8().constData(), maturityText(app.maturity))
                : subtitle;
            textColumn->addWidget(label(subtitleText, "muted"));
        }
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
                && !nativeText(("category." + app.category).toUtf8().constData(), categoryName(app.category)).toCaseFolded().contains(query)) {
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

            auto* tile = makeAppTile(app, QString{});
            appGrid_->addWidget(tile, position / 3, position % 3);
            ++position;
        }
        if (position == 0) {
            auto* empty = label(nativeText("workspace.noResults", "No results. Change the query or category."), "muted");
            appGrid_->addWidget(empty, 0, 0, 1, 3);
        }
        appGrid_->setRowStretch((position + 2) / 3, 1);
    }

    void openAppWindow(const QString& id)
    {
        if (id != QStringLiteral("rcc-center")) {
            RccUsageJournal::instance().record(id, "window.open");
        }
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

        auto* window = new AppWindow(app, &policy_, nativeLocaleCatalogs_, currentLocaleTag_, this);
        QSettings cursorSettings("Ivan-VHS", "DAK Desktop");
        DakCursorPack::applyToWidget(
            window,
            cursorSettings.value("input.cursorSize", 32).toInt(),
            cursorSettings.value("input.cursorPackEnabled", true).toBool(),
            cursorSettings.value("input.cursorAnimations", true).toBool());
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
        if (dateLabel_) dateLabel_->setText(QLocale().toString(now.date(), QLocale::LongFormat));
        if (timeLabel_) timeLabel_->setText(QLocale().toString(now.time(), QLocale::ShortFormat));
    }
};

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

        QRadialGradient glow(QPointF(width() * 0.51, height() * 0.38),
                             std::max(width(), height()) * 0.78);
        glow.setColorAt(0.0, QColor("#242018"));
        glow.setColorAt(0.46, QColor("#11100E"));
        glow.setColorAt(1.0, kPage);
        painter.fillRect(rect(), glow);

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
        QLinearGradient lower(0, height() * 0.72, 0, height());
        lower.setColorAt(0.0, QColor(0, 0, 0, 0));
        lower.setColorAt(1.0, QColor(0, 0, 0, 105));
        painter.fillRect(rect(), lower);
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
        painter.fillRect(rect(), QColor("#101010"));
        painter.setPen(QPen(QColor("#303030"), 1));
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
    explicit AppWindow(const AppInfo& app, QWidget* owner = nullptr)
        : QMainWindow(owner), app_(app)
    {
        setWindowFlag(Qt::Window, true);
        setAttribute(Qt::WA_DeleteOnClose, true);
        setProperty("dakAppId", app_.id);
        setWindowTitle(app_.name + " — DAK Desktop");
        setMinimumSize(480, 340);
        resize(720, 470);
        setStyleSheet(applyThemeTokens(QString::fromUtf8(R"(
            QMainWindow { background: #050505; color: #FFFFFF; }
            QWidget { color: #FFFFFF; font-family: "Segoe UI"; font-size: 10pt; }
            QFrame#panel { background: #101010; border: 1px solid #343434; border-radius: 16px; }
            QLabel[role="muted"] { color: #A6A6A6; }
            QLabel[role="eyebrow"] { color: #FFD700; font-size: 8pt; font-weight: 700; letter-spacing: 1px; }
            QPushButton { color: #FFFFFF; background: #171717; border: 1px solid #343434; border-radius: 10px; padding: 9px 14px; }
            QPushButton:hover { border-color: #FFD700; background: #2B281A; }
            QPushButton:focus { border: 2px solid #FFE6A3; }
            QPlainTextEdit, QTreeWidget { background: #101010; color: #FFFFFF; border: 1px solid #343434; border-radius: 10px; padding: 8px; selection-background-color: #2B2200; }
            QHeaderView::section { background: #171717; color: #FFD700; border: 0; padding: 7px; }
        )")));
        buildContent();
    }

private:
    AppInfo app_;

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
        auto refreshStatus = [id, status, launch]() {
            const EcosystemLaunchPlan plan = EcosystemWorkbenchLauncher::resolve(id);
            status->setText(plan.explanation);
            launch->setEnabled(plan.ready);
            launch->setToolTip(plan.ready ? plan.program : plan.explanation);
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
        setWindowTitle("DAK Desktop");
        setMinimumSize(1120, 720);
        resize(1440, 900);
        loadCatalogue();
        buildInterface();

        QSettings settings("Ivan-VHS", "DAK Desktop");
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

    void loadCatalogue()
    {
        QFile file(QString::fromUtf8(DAK_DESKTOP_CATALOG_PATH));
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
        setStyleSheet(applyThemeTokens(QString::fromUtf8(R"(
            QWidget { color: #FFFFFF; font-family: "Segoe UI"; font-size: 10pt; }
            QLabel[role="muted"] { color: #A6A6A6; }
            QLabel[role="eyebrow"] { color: #FFD700; font-size: 8pt; font-weight: 700; letter-spacing: 1px; }
            QLabel[role="title"] { color: #FFFFFF; font-size: 25pt; font-weight: 650; }
            QLabel[role="subtitle"] { color: #E5E5E5; }
            QFrame#panel { background: rgba(21,21,21,238); border: 1px solid #343434; border-radius: 16px; }
            QFrame#softPanel { background: rgba(36,36,36,218); border: 1px solid #343434; border-radius: 14px; }
            QPushButton { color: #FFFFFF; background: #101010; border: 1px solid #343434; border-radius: 10px; padding: 9px 12px; text-align: left; }
            QPushButton:hover { border-color: #FFD700; background: #222016; }
            QPushButton:focus { border: 2px solid #FFE6A3; }
            QPushButton:checked { color: #050505; background: #FFD700; border-color: #FFD700; }
            QPushButton:disabled { color: #777777; background: #171717; border-color: #303030; }
            QPushButton#appTile { background: rgba(21,21,21,235); border-radius: 14px; min-height: 78px; }
            QPushButton#appTile:hover { background: #242118; border-color: #FFD700; }
            QLineEdit, QComboBox { color: #FFFFFF; background: #101010; border: 1px solid #343434; border-radius: 10px; padding: 9px 12px; min-height: 24px; }
            QLineEdit:focus, QComboBox:focus { border: 2px solid #FFE6A3; }
            QScrollArea { border: 0; background: transparent; }
        )")));

        auto* background = new Backdrop;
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
        if (windows_.contains(id) && !windows_.value(id).isNull()) {
            windows_.value(id)->showNormal();
            windows_.value(id)->raise();
            windows_.value(id)->activateWindow();
            return;
        }

        auto* window = new AppWindow(app, this);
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

    QSettings cursorPreferences("Ivan-VHS", "DAK Mora");
    const QString cursorProfile = cursorPreferences.value(
        QStringLiteral("SettingsCenter/activeProfile"), QStringLiteral("work")).toString();
    const QString cursorPrefix = QStringLiteral("SettingsCenter/profiles/") + cursorProfile + QLatin1Char('/');
    dak::mora::applyCursorTheme(
        cursorPreferences.value(cursorPrefix + QStringLiteral("input.pointerTheme"), QStringLiteral("Nexus")).toString(),
        cursorPreferences.value(cursorPrefix + QStringLiteral("input.pointerSize"), 24).toInt());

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

    bool hasSettingsCenter = false;
    for (const QJsonValue &value : apps) {
        if (value.toObject().value(QStringLiteral("id")).toString() == QStringLiteral("settings")) {
            hasSettingsCenter = true;
            break;
        }
    }

    if (application.arguments().contains(QStringLiteral("--self-test"))) {
        return !apps.isEmpty() && hasSettingsCenter ? 0 : 3;
    }

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Mora · DAK"));
    window.resize(1080, 720);
    const dak_mora_theme_palette *theme = dak_mora_theme_2027_dark_palette();
    window.setStyleSheet(QStringLiteral(
        "QMainWindow,QWidget{background:#0A0A0A;color:%1;}"
        "QLineEdit,QListWidget{background:%2;color:%1;border:1px solid #4A4A4A;border-radius:9px;padding:9px;}"
        "QListWidget::item{min-height:40px;padding:8px;border-bottom:1px solid #2E2E2E;}"
        "QListWidget::item:selected{background:%3;color:%4;}"
        "QLineEdit:focus,QListWidget:focus{border:2px solid %5;}"
        "QLabel{color:%1;}"
    ).arg(cssColor(theme->text), cssColor(theme->surface), cssColor(theme->brand),
          cssColor(theme->on_brand), cssColor(theme->focus)));

    auto *central = new QWidget(&window);
    auto *layout = new QVBoxLayout(central);
    auto *title = new QLabel(QStringLiteral("Mora"), central);
    QFont titleFont = title->font();
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    title->setFont(titleFont);

    auto *search = new QLineEdit(central);
    search->setPlaceholderText(QStringLiteral("Search applications"));
    auto *list = new QListWidget(central);
    for (const QJsonValue &value : apps) {
        const QJsonObject app = value.toObject();
        auto *item = new QListWidgetItem(
            QStringLiteral("%1  ·  %2")
                .arg(app.value(QStringLiteral("name")).toString(),
                     app.value(QStringLiteral("category")).toString()),
            list
        );
        item->setData(Qt::UserRole, app.value(QStringLiteral("id")).toString());
        item->setToolTip(app.value(QStringLiteral("panel")).toString());
    }

    QObject::connect(search, &QLineEdit::textChanged, list, [list](const QString &query) {
        for (int index = 0; index < list->count(); ++index) {
            QListWidgetItem *item = list->item(index);
            item->setHidden(!item->text().contains(query, Qt::CaseInsensitive));
        }
    });

    auto *openButton = new QPushButton(QStringLiteral("Открыть выбранное"), central);
    const auto openSelected = [&window, list]() {
        QListWidgetItem *item = list->currentItem();
        if (item == nullptr) return;
        if (item->data(Qt::UserRole).toString() == QStringLiteral("settings")) {
            SettingsCenterDialog dialog(&window);
            dialog.exec();
            return;
        }
        QMessageBox::information(&window, QStringLiteral("Mora"),
            QStringLiteral("Для этого приложения ещё не подключена native launch surface."));
    };
    QObject::connect(openButton, &QPushButton::clicked, &window, openSelected);
    QObject::connect(list, &QListWidget::itemActivated, &window,
        [&openSelected](QListWidgetItem *) { openSelected(); });

    layout->addWidget(title);
    layout->addWidget(search);
    layout->addWidget(list, 1);
    layout->addWidget(openButton);
    window.setCentralWidget(central);
    window.show();
    return application.exec();
}
