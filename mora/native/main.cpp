#include "mora_app_catalog.h"

#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QListWidgetItem>
#include <QFont>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QSet>
#include <QVBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QStatusBar>
#include <QStyle>
#include <QTextBrowser>
#include <QWidget>
#include <algorithm>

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

#ifndef DAK_MORA_SYSTEM_CATALOG_PATH
#define DAK_MORA_SYSTEM_CATALOG_PATH "desktop/system-apps.json"
#endif

namespace {

QString cssColor(uint32_t color)
{
    return QStringLiteral("#%1").arg(static_cast<qulonglong>(color), 6, 16, QLatin1Char('0')).toUpper();
}

QJsonArray loadApplications(QString *error)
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

void loadThemeTokens()
{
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

    QJsonArray applications = document.object().value(QStringLiteral("built_in_apps")).toArray();
    if (applications.isEmpty()) {
        if (error) *error = QStringLiteral("Mora catalogue contains no built-in applications.");
        return {};
    }

    QSet<QString> seenIds;
    for (qsizetype index = 0; index < applications.size(); ++index) {
        const QJsonObject app = applications.at(index).toObject();
        const QString id = app.value(QStringLiteral("id")).toString();
        const QString name = app.value(QStringLiteral("name")).toString();
        const QString panel = app.value(QStringLiteral("panel")).toString();
        const QByteArray idBytes = id.toUtf8();
        const QByteArray panelBytes = panel.toUtf8();

        if (id.isEmpty() || name.isEmpty() || panel.isEmpty()) {
            if (error) *error = QStringLiteral("Mora catalogue entry %1 is missing an id, name or panel.").arg(index);
            return {};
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

    QFile extensionFile(QString::fromUtf8(DAK_MORA_SYSTEM_CATALOG_PATH));
    if (!extensionFile.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open Mora system-app extension: %1").arg(extensionFile.errorString());
        return {};
    }
    QJsonParseError extensionError{};
    const QJsonDocument extensionDocument = QJsonDocument::fromJson(extensionFile.readAll(), &extensionError);
    if (extensionError.error != QJsonParseError::NoError || !extensionDocument.isObject()) {
        if (error) *error = QStringLiteral("Invalid Mora system-app extension JSON: %1").arg(extensionError.errorString());
        return {};
    }

    const QJsonObject extensionRoot = extensionDocument.object();
    if (extensionRoot.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.mora.system-apps.v1")
        || extensionRoot.value(QStringLiteral("native_process_launch")).toString() != QStringLiteral("not-implemented")) {
        if (error) *error = QStringLiteral("Mora system-app extension schema or runtime boundary is invalid.");
        return {};
    }
    const QJsonArray systemApps = extensionRoot.value(QStringLiteral("apps")).toArray();
    if (systemApps.size() != 10) {
        if (error) *error = QStringLiteral("Mora system-app extension must contain exactly ten entries.");
        return {};
    }

    QSet<QString> seenExtensionIds;
    for (qsizetype index = 0; index < systemApps.size(); ++index) {
        const QJsonObject app = systemApps.at(index).toObject();
        const QString id = app.value(QStringLiteral("id")).toString();
        const QString name = app.value(QStringLiteral("name")).toString();
        const QString category = app.value(QStringLiteral("category")).toString();
        const QString panel = app.value(QStringLiteral("panel")).toString();
        const QString canonicalId = app.value(QStringLiteral("canonical_id")).toString();
        const QByteArray idBytes = id.toUtf8();
        const QByteArray panelBytes = panel.toUtf8();

        if (id.isEmpty() || name.isEmpty() || category.isEmpty() || panel.isEmpty()) {
            if (error) *error = QStringLiteral("Mora system-app entry %1 is missing required metadata.").arg(index);
            return {};
        }
        if (seenExtensionIds.contains(id)) {
            if (error) *error = QStringLiteral("Mora system-app extension contains duplicate id: %1").arg(id);
            return {};
        }
        if (mora_app_catalog_validate_entry(idBytes.constData(), panelBytes.constData()) != MORA_APP_CATALOG_OK) {
            if (error) *error = QStringLiteral("Mora system-app entry %1 has an unsafe or mismatched panel route.").arg(index);
            return {};
        }

        if (!canonicalId.isEmpty()) {
            if (canonicalId != id || !seenIds.contains(canonicalId)) {
                if (error) *error = QStringLiteral("Mora system-app adapter %1 does not resolve to its canonical app.").arg(id);
                return {};
            }
            bool replaced = false;
            for (qsizetype canonicalIndex = 0; canonicalIndex < applications.size(); ++canonicalIndex) {
                QJsonObject canonicalApp = applications.at(canonicalIndex).toObject();
                if (canonicalApp.value(QStringLiteral("id")).toString() == canonicalId) {
                    canonicalApp.insert(QStringLiteral("panel"), panel);
                    canonicalApp.insert(QStringLiteral("presentation_adapter"), QStringLiteral("browser-desktop-panel"));
                    applications.replace(canonicalIndex, canonicalApp);
                    replaced = true;
                    break;
                }
            }
            if (!replaced) {
                if (error) *error = QStringLiteral("Mora canonical app %1 could not be adapted.").arg(canonicalId);
                return {};
            }
        } else {
            if (seenIds.contains(id)) {
                if (error) *error = QStringLiteral("Mora system-app id collides with a canonical app: %1").arg(id);
                return {};
            }
            seenIds.insert(id);
            applications.append(app);
        }
        seenExtensionIds.insert(id);
    }

    return applications;
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QFont interfaceFont = application.font();
    if (interfaceFont.pointSizeF() < 10.5) interfaceFont.setPointSizeF(10.5);
    application.setFont(interfaceFont);
    QString error;
    const QJsonArray apps = loadApplications(&error);
    if (!error.isEmpty()) {
        if (application.arguments().contains(QStringLiteral("--self-test"))) {
            return 2;
        }
        qInfo("Duck Foundry: loaded %d local font files.", duckFontsLoaded);
    }
    loadThemeTokens();

    DAKDesktopWindow window;
    if (application.arguments().contains(QStringLiteral("--self-test"))) {
        return apps.isEmpty() ? 3 : 0;
    }

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Mora · DAK"));
    QScreen *screen = QGuiApplication::primaryScreen();
    const QRect available = screen
        ? screen->availableGeometry()
        : QRect(0, 0, 1920, 1080);
    const int heightLimit = std::min(available.height() * 82 / 100, 1440);
    const int windowWidth = std::min({
        available.width() * 82 / 100,
        2560,
        heightLimit * 16 / 9
    });
    const int windowHeight = windowWidth * 9 / 16;
    window.resize(windowWidth, windowHeight);
    window.move(available.center() - window.rect().center());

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
        qInfo("DAK native desktop smoke test passed.");
        return 0;
    }

    QObject::connect(list, &QListWidget::itemDoubleClicked, &window,
                     [&window](QListWidgetItem *item) {
        if (item == nullptr
            || item->data(Qt::UserRole).toString() != QStringLiteral("potreby")) {
            return;
        }

        const QString executable = QString::fromUtf8(DAK_POTREBY_EXECUTABLE_PATH);
        const QFileInfo binary(executable);
        if (executable.isEmpty() || !binary.exists() || !binary.isFile()) {
            QMessageBox::warning(&window, QStringLiteral("Potreby"),
                                 QStringLiteral("Potreby is not built in this DAK build."));
            return;
        }
        if (QMessageBox::question(&window, QStringLiteral("Launch Potreby"),
                                  QStringLiteral("Start Ivan versus Mora?"),
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
        if (!QProcess::startDetached(executable, {}, binary.absolutePath())) {
            QMessageBox::critical(&window, QStringLiteral("Potreby"),
                                  QStringLiteral("The game process could not be started."));
        }
    });

    layout->addWidget(title);
    layout->addWidget(search);
    layout->addWidget(list, 1);
    window.setCentralWidget(central);
    window.show();
    return application.exec();
}
