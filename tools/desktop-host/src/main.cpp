// DAK native host desktop — authored and maintained by Ivan-VHS.
// Qt windows are managed by the host OS; this is not the DAK kernel compositor.
#include <QApplication>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QCheckBox>
#include <QDateTime>
#include <QFileInfo>
#include <QFont>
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
#include <QPixmap>
#include <QResizeEvent>
#include <QStatusBar>
#include <QStyle>
#include <QTextBrowser>
#include <QWidget>
#include "shell_panels.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

#ifndef DAK_MORA_CATALOG_PATH
#define DAK_MORA_CATALOG_PATH "mora/apps.json"
#endif
#ifndef DAK_MORA_THEME_PATH
#define DAK_MORA_THEME_PATH "mora/theme.json"
#endif

namespace {

QColor kPage("#050505");
QColor kSurface("#101010");
QColor kRaised("#171717");
QColor kText("#FFFFFF");
QColor kSecondary("#E5E5E5");
QColor kMuted("#A6A6A6");
QColor kBrand("#FFD700");
QColor kBrandHover("#FFE6A3");
QColor kWarning("#D69E36");
QColor kBorder("#343434");
QColor kSelection("#2B2200");

void loadThemeTokens()
{
    QFile file(QString::fromUtf8(DAK_MORA_THEME_PATH));
    if (!file.open(QIODevice::ReadOnly)) return;

    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return;

    const QJsonObject palette = document.object()
        .value("palettes").toObject().value("dak").toObject();

    auto readColor = [&palette](const char* key, QColor& target) {
        const QColor candidate(palette.value(QLatin1String(key)).toString());
        if (candidate.isValid()) target = candidate;
    };
    readColor("canvas", kCanvas);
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
    readColor("warning", kWarning);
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
        {"#2B2200", "@@MORA_SELECTION@@"},
        {"#D69E36", "@@MORA_WARNING@@"}
    };
    for (const auto& replacement : replacements) style.replace(replacement.first, replacement.second);
    style.replace("@@MORA_CANVAS@@", kCanvas.name(QColor::HexRgb));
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
    style.replace("@@MORA_WARNING@@", kWarning.name(QColor::HexRgb));
    return style;
}

struct AppInfo {
    QString id;
    QString name;
    QString category;
    QString maturity;
};

struct ExperienceProfile {
    QString id;
    QString name;
    QString summary;
};

QVector<ExperienceProfile> loadExperienceProfiles()
{
    QFile file(QString::fromUtf8(DUCKOS_MORA_EXPERIENCE_PATH));
    if (!file.open(QIODevice::ReadOnly)) {
        return {
            {"workstation", "Рабочая станция", "Сбалансированная навигация и многозадачность."},
            {"creator", "Создание контента", "Плотная компоновка для творческих и инженерных приложений."},
            {"living-room", "Гостиная", "Крупные элементы управления и приоритет геймпада."},
            {"handheld", "Портативный режим", "Компактная навигация и сенсорный сценарий."}
        };
    }
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return {};
    QVector<ExperienceProfile> profiles;
    const QJsonArray entries = document.object().value("profiles").toArray();
    for (const QJsonValue& value : entries) {
        if (!value.isObject()) continue;
        const QJsonObject object = value.toObject();
        ExperienceProfile profile{
            object.value("id").toString(),
            object.value("name").toString(),
            object.value("summary").toString()
        };
        if (!profile.id.isEmpty() && !profile.name.isEmpty()) profiles.push_back(profile);
    }
    return profiles;
}

QString activeExperienceProfile()
{
    QSettings settings("DuckOS", "Mora");
    const QString selected = settings.value("experience/profile", "workstation").toString();
    const auto profiles = loadExperienceProfiles();
    const auto found = std::find_if(profiles.cbegin(), profiles.cend(),
        [&selected](const ExperienceProfile& profile) { return profile.id == selected; });
    return found == profiles.cend() ? "workstation" : selected;
}

int appGridColumns()
{
    const QString profile = activeExperienceProfile();
    if (profile == "creator") return 4;
    if (profile == "living-room" || profile == "handheld") return 2;
    return 3;
}

int appTileHeight()
{
    const QString profile = activeExperienceProfile();
    if (profile == "living-room") return 108;
    if (profile == "handheld") return 98;
    if (profile == "creator") return 78;
    return 86;
}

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
            || id == "kaskad-k3-workbench";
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
            plan.explanation = "Корень DAKOS не найден. Откройте Mora из полного checkout DAKOS или из его распакованного релизного каталога.";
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

        if (id == "kaskad-k3-workbench") {
            plan.displayName = "Kaskad K3";
#if defined(Q_OS_WIN)
            const QStringList candidates{
                "release/bin/pytyliki-k3.exe",
                "build/release/build/pytyliki/Release/pytyliki-k3.exe",
                "build/pytyliki/Release/pytyliki-k3.exe",
                "projects/pytyliki/build/Release/pytyliki-k3.exe",
                "projects/pytyliki/build/pytyliki-k3.exe"
            };
#else
            const QStringList candidates{
                "release/bin/pytyliki-k3",
                "build/release/build/pytyliki/pytyliki-k3",
                "build/pytyliki/pytyliki-k3",
                "projects/pytyliki/build/pytyliki-k3"
            };
#endif
            for (const QString& candidate : candidates) {
                const QString executable = trustedFile(root, candidate, true);
                if (executable.isEmpty()) continue;
                plan.program = executable;
                plan.workingDirectory = QFileInfo(executable).absolutePath();
                plan.ready = true;
                plan.explanation = "Нативный K3-инструмент найден. Строгая арифметика ограничена signed int64; вычисления запускаются только по нажатию пользователя.";
                return plan;
            }
            plan.explanation = "Исполняемый файл pytyliki-k3 не найден. Соберите Pytyliki или используйте DAK Release с включённым K3 host tool.";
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
                "build/release/payload/dakos/release/bin/VentuSample",
                "build/release/payload/dakos/release/bin/VentuSample.exe",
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
    button->setMinimumHeight(44);
    if (!objectName.isEmpty()) button->setObjectName(objectName);
    return button;
}

class Backdrop final : public QWidget {
public:
    explicit Backdrop(QWidget* parent = nullptr) : QWidget(parent)
    {
        setAttribute(Qt::WA_StyledBackground, false);
    }

    void setWallpaper(const QPixmap& wallpaper)
    {
        wallpaper_ = wallpaper;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        QRadialGradient glow(QPointF(width() * 0.51, height() * 0.38),
                             std::max(width(), height()) * 0.78);
        glow.setColorAt(0.0, QColor("#211A08"));
        glow.setColorAt(0.46, QColor("#0E0D0A"));
        glow.setColorAt(1.0, kPage);
        painter.fillRect(rect(), glow);

        const int foldCount = 17;
        for (int i = 0; i < foldCount; ++i) {
            const qreal x = (static_cast<qreal>(i) / (foldCount - 1)) * width();
            QPainterPath path;
            path.moveTo(x, 0);
            path.cubicTo(x - width() * 0.025, height() * 0.29,
                         x + width() * 0.035, height() * 0.63,
                         x + width() * 0.008, height());
            QPen pen(QColor(255, 215, 0, i % 3 == 0 ? 16 : 6));
            pen.setWidthF(i % 3 == 0 ? 1.2 : 0.7);
            painter.setPen(pen);
            painter.drawPath(path);

            QPen highlight(QColor(255, 255, 255, i % 3 == 0 ? 14 : 6));
            highlight.setWidthF(i % 3 == 0 ? 1.2 : 0.7);
            painter.setPen(highlight);
            painter.drawPath(path);

            if (i % 4 == 1) {
                QPen warmEdge(QColor(255, 212, 0, 18));
                warmEdge.setWidthF(0.9);
                painter.setPen(warmEdge);
                painter.drawPath(path);
            }
        }

        const QPointF centre(width() * 0.5, height() * 0.43);
        const qreal radius = std::min(width(), height());
        for (int ring = 0; ring < 3; ++ring) {
            const qreal scale = 0.24 + ring * 0.105;
            QPen rim(QColor(255, 212, 0, 10 - ring * 2));
            rim.setWidthF(0.8);
            painter.setPen(rim);
            painter.drawEllipse(centre, radius * scale, radius * scale * 0.64);
        }
        QLinearGradient lower(0, height() * 0.72, 0, height());
        lower.setColorAt(0.0, QColor(0, 0, 0, 0));
        lower.setColorAt(1.0, QColor(0, 0, 0, 105));
        painter.fillRect(rect(), lower);
    }

private:
    QPixmap wallpaper_;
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
        painter.fillRect(rect(), QColor("#111111"));
        painter.setPen(QPen(QColor("#333333"), 1));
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
        painter.setPen(QPen(QColor(255, 215, 0, 55), 5));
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
            QLabel[role="warning"] { color: #D69E36; font-weight: 700; }
            QLabel[role="eyebrow"] { color: #FFD700; font-size: 9pt; font-weight: 700; letter-spacing: 1px; }
            QPushButton { color: #FFFFFF; background: #171717; border: 1px solid #343434; border-radius: 10px; padding: 9px 14px; }
            QPushButton:hover { border-color: #FFD700; background: #2B281A; }
            QPushButton:focus { border: 2px solid #FFE6A3; }
            QPlainTextEdit, QTreeWidget { background: #101010; color: #FFFFFF; border: 1px solid #343434; border-radius: 10px; padding: 8px; selection-background-color: #2B2200; }
            QHeaderView::section { background: #171717; color: #FFD700; border: 0; padding: 7px; }
        )")));
        buildContent();
    }

    void setClosedCallback(const std::function<void()>& callback)
    {
        closedCallback_ = callback;
    }

protected:
    void closeEvent(QCloseEvent* event) override
    {
        QMainWindow::closeEvent(event);
        if (event->isAccepted() && closedCallback_) {
            const auto callback = closedCallback_;
            closedCallback_ = {};
            callback();
        }
    }

private:
    AppInfo app_;
    std::function<void()> closedCallback_;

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

        if (app_.id == "setupup") {
            buildSetupAssistant(layout);
        } else if (app_.id == "sestem" || app_.id == "updates") {
            buildSystemCenter(layout);
        } else if (app_.id == "unify") {
            buildHardwareCenter(layout);
        } else if (app_.id == "mora-boost" || app_.id == "gamecharager") {
            buildGamingCenter(layout);
        } else if (app_.id == "poi") {
            buildNotes(layout);
        } else if (app_.id == "ventusample-workbench" || app_.id == "ventusample") {
            buildAudio(layout);
        } else if (supportsNativeShellPanel(app_.id)) {
            layout->addWidget(createNativeShellPanel(app_.id, this), 1);
        } else {
            buildCataloguePanel(layout);
        }

        setCentralWidget(root);
    }

    void buildSetupAssistant(QVBoxLayout* layout)
    {
        layout->addWidget(label("ПРОФИЛЬ РАБОЧЕГО СТОЛА", "eyebrow"));
        layout->addWidget(label(
            "Выберите сценарий Mora. Настройка сохраняется только в профиле текущего пользователя.",
            "muted"));
        auto* profile = new QComboBox;
        profile->setObjectName("setupup-profile");
        profile->setAccessibleName("Профиль рабочего пространства Mora");
        const QVector<ExperienceProfile> profiles = loadExperienceProfiles();
        for (const ExperienceProfile& item : profiles) profile->addItem(item.name, item.id);
        const int selectedIndex = profile->findData(activeExperienceProfile());
        profile->setCurrentIndex(selectedIndex >= 0 ? selectedIndex : 0);
        auto* summary = label({}, "muted");
        summary->setObjectName("setupup-profile-summary");
        auto updateSummary = [summary, profiles](const QString& id) {
            const auto found = std::find_if(profiles.cbegin(), profiles.cend(),
                [&id](const ExperienceProfile& item) { return item.id == id; });
            summary->setText(found == profiles.cend() ? QString{} : found->summary);
        };
        updateSummary(profile->currentData().toString());
        QObject::connect(profile, &QComboBox::currentTextChanged, this,
            [profile, updateSummary](const QString&) {
                updateSummary(profile->currentData().toString());
            });
        layout->addWidget(profile);
        layout->addWidget(summary);

        auto* scope = panel();
        auto* scopeLayout = new QVBoxLayout(scope);
        scopeLayout->setContentsMargins(16, 14, 16, 14);
        scopeLayout->addWidget(label("Границы настройки", "eyebrow"));
        scopeLayout->addWidget(label(
            "Профиль меняет плотность карточек и сценарий навигации Mora. "
            "Он не меняет частоты CPU/GPU, драйверы, службы, разрешение экрана, "
            "параметры ядра или настройки устройств."));
        layout->addWidget(scope);

        auto* consent = new QCheckBox("Я понимаю, что это локальная настройка интерфейса Mora");
        consent->setObjectName("setupup-local-scope-consent");
        consent->setMinimumHeight(44);
        layout->addWidget(consent);
        auto* footer = new QHBoxLayout;
        auto* state = label("Изменения ещё не сохранены", "muted");
        state->setObjectName("setupup-profile-status");
        auto* save = actionButton("Сохранить профиль");
        save->setObjectName("setupup-save");
        save->setEnabled(false);
        footer->addWidget(state, 1);
        footer->addWidget(save);
        layout->addLayout(footer);
        QObject::connect(consent, &QCheckBox::toggled, save, &QPushButton::setEnabled);
        QObject::connect(save, &QPushButton::clicked, this, [profile, state]() {
            QSettings settings("DuckOS", "Mora");
            settings.setValue("experience/profile", profile->currentData().toString());
            settings.setValue("experience/schema", "duckos.mora.experience.v1");
            settings.sync();
            state->setText(settings.status() == QSettings::NoError
                ? "Профиль сохранён локально" : "Не удалось сохранить настройки");
        });
        layout->addStretch(1);
    }

    void buildSystemCenter(QVBoxLayout* layout)
    {
        layout->addWidget(label("ОБСЛУЖИВАНИЕ СИСТЕМЫ", "eyebrow"));
        layout->addWidget(label("Обновления, приложения и восстановление", "heading"));
        auto* statusPanel = panel();
        auto* statusLayout = new QVBoxLayout(statusPanel);
        statusLayout->setContentsMargins(16, 14, 16, 14);
        statusLayout->addWidget(label("Статус обновлений", "eyebrow"));
        auto* status = label("Системный updater DuckOS пока не подключён.", "body");
        status->setObjectName("updates-status");
        statusLayout->addWidget(status);
        auto* check = actionButton("Проверить обновления");
        check->setObjectName("updates-check");
        check->setEnabled(false);
        statusLayout->addWidget(check);
        statusLayout->addWidget(label(
            "Экран не проверяет сеть и репозитории, не запускает установку и не сообщает "
            "об успешном обновлении. На текущем этапе Stage 1 не запускает пользовательские службы.",
            "muted"));
        layout->addWidget(statusPanel);

        auto* transaction = panel();
        auto* transactionLayout = new QVBoxLayout(transaction);
        transactionLayout->setContentsMargins(16, 14, 16, 14);
        transactionLayout->addWidget(label("Целевая последовательность транзакции", "eyebrow"));
        transactionLayout->addWidget(label(
            "1. Ядро   →   2. Графика   →   3. Системная основа   →   "
            "4. Рабочий стол   →   5. Необязательные компоненты"));
        transactionLayout->addWidget(label(
            "Reaper проверяет порядок групп и условия отката как reference-policy. "
            "Реальный package manager, снимки системы, rollback и установка пакетов отсутствуют.",
            "muted"));
        layout->addWidget(transaction);

        auto* catalogue = panel();
        auto* catalogueLayout = new QVBoxLayout(catalogue);
        catalogueLayout->setContentsMargins(16, 14, 16, 14);
        catalogueLayout->addWidget(label("Каталог программ", "eyebrow"));
        catalogueLayout->addWidget(label(
            "Mora Commons и экосистемные workbench-карточки показывают локальные описания "
            "и ссылки на документацию. Это не репозитории пакетов и не установщик.",
            "muted"));
        layout->addWidget(catalogue);
        layout->addStretch(1);
    }

    void buildHardwareCenter(QVBoxLayout* layout)
    {
        layout->addWidget(label("ОБОРУДОВАНИЕ И ДРАЙВЕРЫ", "eyebrow"));
        layout->addWidget(label("Центр устройств", "heading"));
        auto* status = label("Сканирование устройств и драйверный сервис DuckOS пока не подключены.", "body");
        status->setObjectName("hardware-status");
        layout->addWidget(status);
        auto* panelWidget = panel();
        auto* content = new QVBoxLayout(panelWidget);
        content->setContentsMargins(16, 14, 16, 14);
        content->addWidget(label("Что доступно сейчас", "eyebrow"));
        content->addWidget(label(
            "DuckOS содержит Reaper-контракты для описания устройств, ABI, диапазонов ресурсов "
            "и конфликтов IRQ. Это проверка политики, а не обнаружение PCI/USB и не загрузка драйверов."));
        content->addWidget(label(
            "OPlague остаётся отдельной user-space рабочей станцией для локальной проверки метаданных. "
            "Её наличие в экосистеме не даёт Mora доступ к драйверному хранилищу хоста.",
            "muted"));
        layout->addWidget(panelWidget);
        auto* unavailable = actionButton("Установка и обновление драйверов недоступны");
        unavailable->setObjectName("hardware-driver-actions-unavailable");
        unavailable->setEnabled(false);
        layout->addWidget(unavailable);
        layout->addStretch(1);
    }

    void buildGamingCenter(QVBoxLayout* layout)
    {
        layout->addWidget(label("ИГРОВОЕ РАБОЧЕЕ ПРОСТРАНСТВО", "eyebrow"));
        layout->addWidget(label("Локальный игровой профиль", "heading"));
        layout->addWidget(label(
            "Сохраните предпочтение для будущих игровых инструментов. "
            "Сейчас оно не применяется к процессам, драйверам или аппаратуре.",
            "muted"));
        auto* mode = new QComboBox;
        mode->setObjectName("gaming-profile");
        mode->setAccessibleName("Предпочтительный игровой профиль");
        mode->addItem("Сбалансированный", "balanced");
        mode->addItem("Низкая задержка", "low-latency");
        mode->addItem("Качество изображения", "quality");
        QSettings settings("DuckOS", "Mora");
        const int index = mode->findData(settings.value("gaming/profile", "balanced").toString());
        mode->setCurrentIndex(index >= 0 ? index : 0);
        layout->addWidget(mode);
        auto* save = actionButton("Сохранить предпочтение");
        save->setObjectName("gaming-profile-save");
        auto* state = label("Хранится локально в настройках Mora", "muted");
        state->setObjectName("gaming-profile-status");
        layout->addWidget(save);
        layout->addWidget(state);
        QObject::connect(save, &QPushButton::clicked, this, [mode, state]() {
            QSettings local("DuckOS", "Mora");
            local.setValue("gaming/profile", mode->currentData().toString());
            local.sync();
            state->setText(local.status() == QSettings::NoError
                ? "Предпочтение сохранено локально" : "Не удалось сохранить предпочтение");
        });
        auto* scope = panel();
        auto* scopeLayout = new QVBoxLayout(scope);
        scopeLayout->setContentsMargins(16, 14, 16, 14);
        scopeLayout->addWidget(label("Что пока не выполняется", "eyebrow"));
        scopeLayout->addWidget(label(
            "Нет автоматического определения игр, Gamescope-сеанса, чтения датчиков GPU, "
            "изменения TDP/частот/напряжения, переключения GPU, VRR или переназначения контроллеров. "
            "Для этих функций требуются отдельные проверенные native-службы и аппаратные тесты."));
        layout->addWidget(scope);
        layout->addStretch(1);
    }

    void buildNotes(QVBoxLayout* layout)
    {
        auto* editor = new QPlainTextEdit;
        editor->setObjectName("poi-note-editor");
        editor->setPlaceholderText("Запишите мысль, идею или короткую заметку…");
        QSettings settings("DAK", "Mora");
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
            QSettings local("DAK", "Mora");
            local.setValue("notes/poi", editor->toPlainText());
            local.sync();
            state->setText("Сохранено локально");
        });
        QObject::connect(save, &QPushButton::clicked, editor, [timer, editor, state]() {
            timer->stop();
            QSettings local("DAK", "Mora");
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

    void buildK3WorkbenchPanel(QVBoxLayout* layout)
    {
        auto* summary = panel();
        auto* summaryLayout = new QVBoxLayout(summary);
        summaryLayout->setContentsMargins(18, 16, 18, 16);
        summaryLayout->setSpacing(9);
        summaryLayout->addWidget(label("KASKAD K3 · BOUNDED EXACT INTEGER ENGINE", "eyebrow"));
        summaryLayout->addWidget(label(
            "Нативная реализация radix-1000: строгий разбор, каноническое кодирование, "
            "сложение, вычитание и умножение целых чисел."));
        summaryLayout->addWidget(label(
            "Точная область — signed int64. Это не произвольная точность, не K3-PAD/RAW "
            "и не движок доказательства теорем.", "muted"));
        layout->addWidget(summary);

        auto* form = panel();
        auto* formLayout = new QVBoxLayout(form);
        formLayout->setContentsMargins(18, 16, 18, 16);
        formLayout->setSpacing(10);

        auto* operation = new QComboBox;
        operation->addItems({"parse", "check", "format", "add", "sub", "mul"});
        auto* left = new QLineEdit;
        left->setPlaceholderText("K3 word or decimal integer");
        left->setClearButtonEnabled(true);
        auto* right = new QLineEdit;
        right->setPlaceholderText("Second K3 operand");
        right->setClearButtonEnabled(true);

        formLayout->addWidget(label("ОПЕРАЦИЯ", "eyebrow"));
        formLayout->addWidget(operation);
        formLayout->addWidget(label("ПЕРВОЕ ЗНАЧЕНИЕ", "eyebrow"));
        formLayout->addWidget(left);
        formLayout->addWidget(label("ВТОРОЕ ЗНАЧЕНИЕ", "eyebrow"));
        formLayout->addWidget(right);

        auto* result = label("Результат появится после вычисления.", "body");
        result->setWordWrap(true);
        result->setTextInteractionFlags(Qt::TextSelectableByMouse);
        formLayout->addWidget(result);

        auto* actions = new QHBoxLayout;
        auto* execute = actionButton("Вычислить");
        auto* refresh = actionButton("Проверить бинарник");
        actions->addWidget(execute);
        actions->addWidget(refresh);
        actions->addStretch(1);
        formLayout->addLayout(actions);
        layout->addWidget(form);

        auto updateOperandVisibility = [operation, right]() {
            const QString op = operation->currentText();
            const bool binary = op == "add" || op == "sub" || op == "mul";
            right->setVisible(binary);
            right->setEnabled(binary);
        };
        QObject::connect(operation, &QComboBox::currentTextChanged,
                         this, [updateOperandVisibility]() { updateOperandVisibility(); });
        updateOperandVisibility();

        auto refreshAvailability = [execute, result]() {
            const EcosystemLaunchPlan plan =
                EcosystemWorkbenchLauncher::resolve("kaskad-k3-workbench");
            execute->setEnabled(plan.ready);
            execute->setToolTip(plan.ready ? plan.program : plan.explanation);
            result->setText(plan.explanation);
        };
        refreshAvailability();
        QObject::connect(refresh, &QPushButton::clicked, this, refreshAvailability);
        QObject::connect(execute, &QPushButton::clicked, this,
            [operation, left, right, result, refreshAvailability]() {
                const EcosystemLaunchPlan plan =
                    EcosystemWorkbenchLauncher::resolve("kaskad-k3-workbench");
                if (!plan.ready || plan.program.isEmpty()) {
                    result->setText(plan.explanation);
                    refreshAvailability();
                    return;
                }

                const QString op = operation->currentText();
                const QString first = left->text().trimmed();
                const QString second = right->text().trimmed();
                const bool binary = op == "add" || op == "sub" || op == "mul";
                if (first.isEmpty() || (binary && second.isEmpty())) {
                    result->setText("Заполните все операнды выбранной операции.");
                    return;
                }

                QStringList arguments{op, first};
                if (binary) arguments << second;

                QProcess process;
                process.setProgram(plan.program);
                process.setArguments(arguments);
                process.setWorkingDirectory(plan.workingDirectory);
                process.setProcessChannelMode(QProcess::SeparateChannels);
                process.start(QIODevice::ReadOnly);
                if (!process.waitForStarted(1500)) {
                    result->setText("Не удалось запустить pytyliki-k3: " + process.errorString());
                    return;
                }
                if (!process.waitForFinished(3000)) {
                    process.kill();
                    process.waitForFinished(1000);
                    result->setText("K3-программа превысила лимит выполнения и была остановлена.");
                    return;
                }

                const QByteArray output = process.readAllStandardOutput().trimmed();
                const QByteArray error = process.readAllStandardError().trimmed();
                if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
                    result->setText(QString::fromUtf8(error.isEmpty() ? output : error));
                    return;
                }

                QJsonParseError parseError{};
                const QJsonDocument document = QJsonDocument::fromJson(output, &parseError);
                if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                    result->setText("K3 вернул некорректный JSON-ответ.");
                    return;
                }
                const QJsonObject value = document.object();
                if (value.value("schema").toString() != "pytyliki.k3.result.v1"
                    || value.value("domain").toString() != "signed-int64"
                    || !value.value("exact_within_domain").toBool()) {
                    result->setText("Ответ K3 не соответствует контракту pytyliki.k3.result.v1.");
                    return;
                }

                result->setText(
                    value.value("word").toString() + "  =  "
                    + value.value("decimal").toString()
                    + "\nExact domain: signed int64");
            });
        layout->addStretch(1);
    }

    void buildWorkbenchPanel(QVBoxLayout* layout)
    {
        if (app_.id == "kaskad-k3-workbench") {
            buildK3WorkbenchPanel(layout);
            return;
        }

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
            "Запускается отдельное приложение хостовой ОС из доверенного каталога DAKOS. "
            "Это не запуск процесса внутри ядра DAKOS и не выдача системных разрешений.",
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
                "Программа запускается из проверенного каталога DAKOS. "
                "Она не становится процессом ядра DAKOS и не получает дополнительных привилегий.",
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
        setWindowTitle("Mora — DAK");
        setMinimumSize(1120, 720);
        resize(1440, 900);
        loadCatalogue();
        loadShellState();
        buildInterface();
        setNativeShellOpenHandler([this](const QString& id) { openAppWindow(id); });

        QSettings settings("DAK", "Mora");
        const QByteArray geometry = settings.value("shell/geometry").toByteArray();
        if (!geometry.isEmpty()) restoreGeometry(geometry);
        const QString wallpaperId = settings.value("appearance/wallpaperId", "folds-of-light").toString();
        applyWallpaperId(wallpaperId, false);

        auto* clock = new QTimer(this);
        QObject::connect(clock, &QTimer::timeout, this, [this]() { updateClock(); });
        clock->start(30'000);
        updateClock();
    }

    ~DAKDesktopWindow() override
    {
        QSettings settings("DAK", "Mora");
        settings.setValue("shell/geometry", saveGeometry());
        settings.sync();
    }

    bool runSelfTest(QString* failure)
    {
        auto fail = [failure](const QString& reason) {
            if (failure) *failure = reason;
            return false;
        };
        if (!pageStack_ || !homePage_ || !appsPage_ || !workspacePage_ || !appearancePage_ || !systemPage_) {
            return fail("A required desktop page was not created.");
        }
        const QStringList workbenches{
            "reaper-workbench", "pytyliki-workbench",
            "oplague-workbench", "ventusample-workbench",
            "kaskad-k3-workbench"
        };
        for (const QString& id : workbenches) {
            if (!EcosystemWorkbenchLauncher::supports(id)) {
                return fail("An ecosystem workbench is missing from the native launch allowlist.");
            }
        }
        if (EcosystemWorkbenchLauncher::supports("untrusted-command")) {
            return fail("The ecosystem launch allowlist accepts an unknown identifier.");
        }
        const QStringList shellPanelIds{
            "abriganza", "desktop", "mora-boost", "updates", "security", "seu-beu",
            "mora-ai", "ai-copilot", "terminal", "clipboard-vault", "notifications",
            "workspace", "exedotexe", "runtime", "games-hub", "gamecharager", "illidia",
            "game-hud", "gamepad-profiles", "audio-matrix", "concrete-thump",
            "spatial-tiler", "quick-macros"
        };
        QWidget panelHost;
        for (const QString& id : shellPanelIds) {
            if (!supportsNativeShellPanel(id)) return fail("A native shell panel is missing from the allowlist: " + id);
            QWidget* panel = createNativeShellPanel(id, &panelHost);
            if (!panel) return fail("A native shell panel failed to instantiate: " + id);
            delete panel;
        }
        if (supportsNativeShellPanel("untrusted-shell-panel")) return fail("The native shell panel allowlist accepts an unknown identifier.");

        auto* appsButton = findChild<QPushButton*>("nav-apps");
        if (!appsButton) return fail("The native app navigation control is missing.");
        if (!appsSearch_ || !categoryFilter_ || !appGrid_ || !appsCount_) {
            return fail("The app discovery controls were not created.");
        }
        appsButton->click();
        if (pageStack_->currentWidget() != appsPage_) {
            return fail("The Applications navigation action did not change pages.");
        }
        appsSearch_->setText("Reaper");
        QApplication::processEvents();
        if (appGrid_->count() != 1 || !appGrid_->itemAt(0)->widget()
            || appGrid_->itemAt(0)->widget()->property("moraAppId").toString() != "reaper-workbench") {
            return fail("The catalog search did not isolate the Reaper workbench.");
        }
        if (appsCount_->text().isEmpty()) {
            return fail("The catalog result count was not updated.");
        }
        appsSearch_->clear();
        QApplication::processEvents();
        openDesignWorkspace();
        openAppWindow("kaskad-k3-workbench");
        QApplication::processEvents();

        int nativeWindows = 0;
        bool k3CalculatorReady = false;
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (!widget->property("dakAppId").isValid()) continue;
            ++nativeWindows;
            if (widget->property("dakAppId").toString() == "kaskad-k3-workbench") {
                k3CalculatorReady =
                    widget->findChild<QComboBox*>() != nullptr
                    && widget->findChild<QLineEdit*>() != nullptr
                    && widget->findChild<QPushButton*>() != nullptr;
            }
        }
        if (nativeWindows < 4) {
            return fail("The three-window workspace and K3 calculator did not create four native windows.");
        }
        if (!k3CalculatorReady) {
            return fail("The K3 native calculator did not create its operation selector and operand controls.");
        }
        if (nativeWindows < 3 || totalNativeWindows < 7) {
            return fail("The native workspace and four system experience panels must create seven top-level windows.");
        }
        if (windows_.value("setupup").isNull()
            || !windows_.value("setupup")->findChild<QComboBox*>("setupup-profile")) {
            return fail("The first-run experience profile selector is missing.");
        }
        auto* setupSave = windows_.value("setupup")->findChild<QPushButton*>("setupup-save");
        if (!setupSave || setupSave->isEnabled()) {
            return fail("Saving a local experience profile must require explicit scope consent.");
        }
        if (windows_.value("sestem").isNull()
            || !windows_.value("sestem")->findChild<QLabel*>("updates-status")) {
            return fail("The system update status boundary is missing.");
        }
        auto* updateAction = windows_.value("sestem")->findChild<QPushButton*>("updates-check");
        if (!updateAction || updateAction->isEnabled()) {
            return fail("System updates must remain disabled until a native updater exists.");
        }
        if (windows_.value("unify").isNull()
            || !windows_.value("unify")->findChild<QLabel*>("hardware-status")) {
            return fail("The hardware service status boundary is missing.");
        }
        auto* driverActions = windows_.value("unify")->findChild<QPushButton*>("hardware-driver-actions-unavailable");
        if (!driverActions || driverActions->isEnabled()) {
            return fail("Driver installation must remain disabled until a trusted native service exists.");
        }
        if (windows_.value("mora-boost").isNull()
            || !windows_.value("mora-boost")->findChild<QComboBox*>("gaming-profile")) {
            return fail("The local gaming profile control is missing.");
        }

        const QString previousWallpaper = selectedWallpaperId_;
        auto* appearanceButton = findChild<QPushButton*>("nav-appearance");
        auto* copperButton = findChild<QPushButton*>("wallpaper-copper-glass");
        if (!appearanceButton || !copperButton) {
            return fail("The native appearance selector is missing.");
        }
        appearanceButton->click();
        QApplication::processEvents();
        if (pageStack_->currentWidget() != appearancePage_) {
            return fail("The Appearance navigation action did not change pages.");
        }
        copperButton->click();
        if (selectedWallpaperId_ != "copper-glass") {
            return fail("Selecting a Figma wallpaper did not update the active appearance.");
        }
        applyWallpaperId(previousWallpaper);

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
        arrangeWindows("columns");
        showPage(2);
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QMainWindow::resizeEvent(event);
        if (appsPage_ && pageStack_ && pageStack_->currentWidget() == appsPage_) {
            rebuildAppsGrid();
        }
    }

private:
    QVector<AppInfo> apps_;
    QHash<QString, QPointer<AppWindow>> windows_;
    QVector<NotificationEntry> notifications_;
    bool quietMode_ = false;
    QPointer<QDialog> overviewPanel_;
    QPointer<QDialog> notificationPanel_;
    QPointer<QDialog> quickSettingsPanel_;
    QPointer<QDialog> launcherPanel_;
    QPointer<QLineEdit> launcherSearch_;
    QStackedWidget* pageStack_ = nullptr;
    Backdrop* backdrop_ = nullptr;
    QWidget* homePage_ = nullptr;
    QWidget* appsPage_ = nullptr;
    QWidget* workspacePage_ = nullptr;
    QWidget* appearancePage_ = nullptr;
    QWidget* systemPage_ = nullptr;
    QString selectedWallpaperId_ = "folds-of-light";
    QLineEdit* globalSearch_ = nullptr;
    QLineEdit* appsSearch_ = nullptr;
    QComboBox* categoryFilter_ = nullptr;
    QGridLayout* appGrid_ = nullptr;
    QLabel* appsCount_ = nullptr;
    QLabel* dateLabel_ = nullptr;
    QLabel* timeLabel_ = nullptr;
    QButtonGroup* navigationGroup_ = nullptr;

    void loadCatalogue()
    {
        QFile file(QString::fromUtf8(DAK_MORA_CATALOG_PATH));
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

        const QJsonArray nativeShellApps = root.value("native_shell_apps").toArray();
        for (const QJsonValue& value : nativeShellApps) {
            if (!value.isObject()) continue;
            const QJsonObject object = value.toObject();
            AppInfo app{
                object.value("id").toString(),
                object.value("name").toString(),
                object.value("category").toString(),
                object.value("maturity").toString()
            };
            const bool exists = std::any_of(apps_.cbegin(), apps_.cend(),
                [&app](const AppInfo& current) { return current.id == app.id; });
            if (!exists && !app.id.isEmpty() && !app.name.isEmpty()) apps_.push_back(app);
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


    void loadShellState()
    {
        QSettings settings("DuckOS", "Mora");
        quietMode_ = settings.value("shell/quiet-mode", false).toBool();

        const QByteArray stored = settings.value("shell/notifications").toByteArray();
        if (stored.isEmpty()) return;

        QJsonParseError error{};
        const QJsonDocument document = QJsonDocument::fromJson(stored, &error);
        if (error.error != QJsonParseError::NoError || !document.isArray()) return;

        for (const QJsonValue& value : document.array()) {
            if (!value.isObject()) continue;
            const QJsonObject object = value.toObject();
            NotificationEntry entry{
                object.value("source").toString(),
                object.value("title").toString(),
                object.value("body").toString(),
                object.value("time").toString()
            };
            if (!entry.title.isEmpty()) notifications_.push_back(entry);
            if (notifications_.size() >= 24) break;
        }
    }

    void saveNotifications()
    {
        QJsonArray entries;
        for (const NotificationEntry& entry : notifications_) {
            entries.append(QJsonObject{
                {"source", entry.source},
                {"title", entry.title},
                {"body", entry.body},
                {"time", entry.time}
            });
        }
        QSettings settings("DuckOS", "Mora");
        settings.setValue("shell/notifications",
                          QJsonDocument(entries).toJson(QJsonDocument::Compact));
        settings.sync();
    }

    void recordNotification(const QString& source, const QString& title, const QString& body)
    {
        if (quietMode_) return;
        notifications_.prepend(NotificationEntry{
            source, title, body, QDateTime::currentDateTime().toString("HH:mm")
        });
        while (notifications_.size() > 24) notifications_.removeLast();
        saveNotifications();
    }

    QDialog* createShellPanel(const QString& objectName, const QString& title,
                              const QSize& size)
    {
        auto* dialog = new QDialog(this);
        dialog->setObjectName(objectName);
        dialog->setWindowFlag(Qt::Window, true);
        dialog->setAttribute(Qt::WA_DeleteOnClose, true);
        dialog->setWindowTitle(title);
        dialog->setMinimumSize(size);
        dialog->resize(size);
        dialog->setStyleSheet(styleSheet());
        return dialog;
    }

    void openOverview()
    {
        if (overviewPanel_) {
            overviewPanel_->showNormal();
            overviewPanel_->raise();
            overviewPanel_->activateWindow();
            return;
        }

        auto* dialog = createShellPanel("window-overview-panel", "Обзор окон — DuckOS", QSize(760, 520));
        overviewPanel_ = dialog;
        auto* layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(24, 22, 24, 18);
        layout->setSpacing(14);
        layout->addWidget(label("ОБЗОР ОКОН", "eyebrow"));
        layout->addWidget(label("Всё видно. Ничего не теряется.", "title"));
        layout->addWidget(label("Переключайтесь между открытыми окнами Mora.", "muted"));

        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        auto* host = new QWidget;
        auto* grid = new QGridLayout(host);
        grid->setContentsMargins(0, 0, 6, 0);
        grid->setSpacing(12);

        int count = 0;
        for (auto it = windows_.cbegin(); it != windows_.cend(); ++it) {
            const QPointer<AppWindow> window = it.value();
            if (window.isNull() || !window->isVisible()) continue;

            auto* card = panel();
            auto* cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(16, 14, 16, 14);
            cardLayout->setSpacing(8);
            cardLayout->addWidget(label(window->windowTitle(), "heading"));
            cardLayout->addWidget(label(
                window->isActiveWindow() ? "На переднем плане" : "Открыто в локальном сеансе",
                "muted"));
            auto* actions = new QHBoxLayout;
            auto* activate = actionButton("Перейти");
            auto* close = actionButton("Закрыть");
            actions->addWidget(activate, 1);
            actions->addWidget(close);
            cardLayout->addLayout(actions);
            QObject::connect(activate, &QPushButton::clicked, this, [window, dialog]() {
                if (window.isNull()) return;
                window->showNormal();
                window->raise();
                window->activateWindow();
                dialog->close();
            });
            QObject::connect(close, &QPushButton::clicked, this, [window, dialog]() {
                if (!window.isNull()) window->close();
                dialog->close();
            });
            grid->addWidget(card, count / 2, count % 2);
            ++count;
        }

        if (count == 0) {
            grid->addWidget(label("Сейчас нет открытых окон приложений.", "muted"), 0, 0);
        }
        grid->setRowStretch((count + 1) / 2, 1);
        scroll->setWidget(host);
        layout->addWidget(scroll, 1);
        layout->addWidget(label(
            "Окна управляются оконной системой хоста; обзор переключает только окна Mora.",
            "muted"));
        dialog->show();
        dialog->raise();
        dialog->activateWindow();
    }

    void openNotifications()
    {
        if (notificationPanel_) {
            notificationPanel_->showNormal();
            notificationPanel_->raise();
            notificationPanel_->activateWindow();
            return;
        }

        auto* dialog = createShellPanel("notification-center-panel",
                                        "Уведомления — DuckOS", QSize(480, 580));
        notificationPanel_ = dialog;
        auto* layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(22, 20, 22, 18);
        layout->setSpacing(12);

        auto* header = new QHBoxLayout;
        auto* titleColumn = new QVBoxLayout;
        titleColumn->addWidget(label("УВЕДОМЛЕНИЯ", "eyebrow"));
        titleColumn->addWidget(label("Локальный сеанс", "title"));
        header->addLayout(titleColumn, 1);
        auto* clear = actionButton("Очистить");
        clear->setObjectName("clear-notifications");
        header->addWidget(clear, 0, Qt::AlignTop);
        layout->addLayout(header);
        QObject::connect(clear, &QPushButton::clicked, this, [this, dialog]() {
            notifications_.clear();
            saveNotifications();
            dialog->close();
            QTimer::singleShot(0, this, [this]() { openNotifications(); });
        });

        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        auto* host = new QWidget;
        auto* feed = new QVBoxLayout(host);
        feed->setContentsMargins(0, 0, 6, 0);
        feed->setSpacing(10);

        if (notifications_.isEmpty()) {
            feed->addWidget(label("Пока нет уведомлений. События локального сеанса появятся здесь.", "muted"));
        } else {
            for (const NotificationEntry& entry : notifications_) {
                auto* card = panel();
                auto* cardLayout = new QVBoxLayout(card);
                cardLayout->setContentsMargins(14, 12, 14, 12);
                cardLayout->setSpacing(5);
                auto* meta = new QHBoxLayout;
                meta->addWidget(label(entry.source, "eyebrow"));
                meta->addStretch(1);
                meta->addWidget(label(entry.time, "muted"));
                cardLayout->addLayout(meta);
                cardLayout->addWidget(label(entry.title, "heading"));
                cardLayout->addWidget(label(entry.body, "muted"));
                feed->addWidget(card);
            }
        }
        feed->addStretch(1);
        scroll->setWidget(host);
        layout->addWidget(scroll, 1);
        layout->addWidget(label("История ограничена последними 24 событиями и хранится в настройках Mora на этом устройстве.", "muted"));
        dialog->show();
        dialog->raise();
        dialog->activateWindow();
    }

    void openQuickSettings()
    {
        if (quickSettingsPanel_) {
            quickSettingsPanel_->showNormal();
            quickSettingsPanel_->raise();
            quickSettingsPanel_->activateWindow();
            return;
        }

        auto* dialog = createShellPanel("quick-settings-panel",
                                        "Быстрые настройки — DuckOS", QSize(520, 600));
        quickSettingsPanel_ = dialog;
        auto* layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(22, 20, 22, 18);
        layout->setSpacing(12);
        layout->addWidget(label("БЫСТРЫЙ ДОСТУП", "eyebrow"));
        layout->addWidget(label("Быстрые настройки", "title"));

        auto* focusCard = panel();
        auto* focusLayout = new QVBoxLayout(focusCard);
        focusLayout->setContentsMargins(16, 14, 16, 14);
        auto* focus = new QCheckBox("Тихий режим");
        focus->setObjectName("quiet-mode-toggle");
        focus->setChecked(quietMode_);
        focus->setToolTip("Скрывает новые уведомления, создаваемые оболочкой Mora.");
        QFont focusFont = focus->font();
        focusFont.setWeight(QFont::DemiBold);
        focus->setFont(focusFont);
        focusLayout->addWidget(focus);
        focusLayout->addWidget(label(
            "Локальная настройка Mora. Она не управляет системными уведомлениями других приложений.",
            "muted"));
        QObject::connect(focus, &QCheckBox::toggled, this, [this](bool enabled) {
            quietMode_ = enabled;
            QSettings settings("DuckOS", "Mora");
            settings.setValue("shell/quiet-mode", quietMode_);
            settings.sync();
        });
        layout->addWidget(focusCard);

        auto* gridHost = new QWidget;
        auto* grid = new QGridLayout(gridHost);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(10);
        const QList<QPair<QString, QString>> services{
            {"Wi-Fi", "Служба сети не подключена"},
            {"Bluetooth", "Служба устройств не подключена"},
            {"Звук и яркость", "Системный host adapter не подключён"},
            {"Энергия", "Управление питанием хоста не подключено"}
        };
        for (int i = 0; i < services.size(); ++i) {
            auto* card = panel();
            auto* cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(14, 12, 14, 12);
            cardLayout->addWidget(label(services[i].first, "heading"));
            cardLayout->addWidget(label(services[i].second, "muted"));
            cardLayout->addWidget(label("Недоступно в этой сборке", "eyebrow"));
            grid->addWidget(card, i / 2, i % 2);
        }
        layout->addWidget(gridHost, 1);
        layout->addWidget(label(
            "Сетевые, аудио- и энергетические действия намеренно не имитируются без соответствующей системной службы.",
            "muted"));
        auto* done = actionButton("Готово");
        done->setObjectName("quick-settings-done");
        layout->addWidget(done);
        QObject::connect(done, &QPushButton::clicked, dialog, &QDialog::close);
        dialog->show();
        dialog->raise();
        dialog->activateWindow();
    }

    void openAppLauncher(const QString& query = {})
    {
        if (launcherPanel_) {
            launcherPanel_->showNormal();
            launcherPanel_->raise();
            launcherPanel_->activateWindow();
            if (launcherSearch_ && !query.isEmpty()) launcherSearch_->setText(query);
            return;
        }

        auto* dialog = createShellPanel("app-launcher-panel",
                                        "Приложения — DuckOS", QSize(720, 620));
        launcherPanel_ = dialog;
        auto* layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(22, 20, 22, 18);
        layout->setSpacing(12);
        layout->addWidget(label("ЛОКАЛЬНЫЙ ЛАУНЧЕР", "eyebrow"));
        layout->addWidget(label("Приложения", "title"));

        auto* search = new QLineEdit;
        search->setObjectName("launcher-search");
        search->setPlaceholderText("Найти приложение или задачу");
        search->setClearButtonEnabled(true);
        layout->addWidget(search);
        launcherSearch_ = search;

        auto* results = new QListWidget;
        results->setObjectName("launcher-results");
        results->setSelectionMode(QAbstractItemView::SingleSelection);
        results->setSpacing(4);
        QVector<AppInfo> sortedApps = apps_;
        std::sort(sortedApps.begin(), sortedApps.end(), [](const AppInfo& left, const AppInfo& right) {
            return QString::localeAwareCompare(left.name, right.name) < 0;
        });
        for (const AppInfo& app : sortedApps) {
            auto* item = new QListWidgetItem(
                categoryGlyph(app.category) + "   " + app.name
                + "   ·   " + categoryName(app.category), results);
            item->setData(Qt::UserRole, app.id);
            item->setToolTip(maturityText(app.maturity));
        }
        layout->addWidget(results, 1);

        auto filterResults = [results](const QString& value) {
            const QString query = value.trimmed().toCaseFolded();
            int firstVisible = -1;
            for (int i = 0; i < results->count(); ++i) {
                auto* item = results->item(i);
                const bool matches = query.isEmpty() || item->text().toCaseFolded().contains(query);
                item->setHidden(!matches);
                if (matches && firstVisible < 0) firstVisible = i;
            }
            results->setCurrentRow(firstVisible);
        };
        QObject::connect(search, &QLineEdit::textChanged, this, filterResults);

        auto launchCurrent = [this, dialog, results]() {
            QListWidgetItem* selected = results->currentItem();
            if (!selected || selected->isHidden()) {
                selected = nullptr;
                for (int i = 0; i < results->count(); ++i) {
                    if (!results->item(i)->isHidden()) {
                        selected = results->item(i);
                        break;
                    }
                }
            }
            if (!selected) return;
            const QString id = selected->data(Qt::UserRole).toString();
            dialog->close();
            openAppWindow(id);
        };
        QObject::connect(results, &QListWidget::itemActivated, this,
                         [launchCurrent](QListWidgetItem*) { launchCurrent(); });
        QObject::connect(search, &QLineEdit::returnPressed, this, launchCurrent);
        auto* open = actionButton("Открыть");
        open->setObjectName("launcher-open");
        layout->addWidget(open);
        QObject::connect(open, &QPushButton::clicked, this, launchCurrent);

        if (!query.isEmpty()) search->setText(query);
        filterResults(search->text());
        search->setFocus(Qt::OtherFocusReason);
        dialog->show();
        dialog->raise();
        dialog->activateWindow();
    }

    void buildInterface()
    {
        setStyleSheet(applyThemeTokens(QString::fromUtf8(R"(
            QWidget { color: #FFFFFF; font-family: "Segoe UI"; font-size: 10pt; background: transparent; }
            QLabel[role="muted"] { color: #A6A6A6; }
            QLabel[role="warning"] { color: #D69E36; font-weight: 700; }
            QLabel[role="eyebrow"] { color: #FFD700; font-size: 9pt; font-weight: 700; letter-spacing: 1px; }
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
            QScrollBar:vertical { width: 8px; background: transparent; margin: 2px; }
            QScrollBar::handle:vertical { min-height: 28px; border-radius: 4px; background: #3A3A3A; }
            QScrollBar::handle:vertical:hover { background: #FFD400; }
            QToolTip { color: #FFFFFF; background: #151515; border: 1px solid #3A3A3A; padding: 5px 7px; }
        )")));

        backdrop_ = new Backdrop;
        auto* background = backdrop_;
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
        appearancePage_ = buildAppearancePage();
        systemPage_ = buildSystemPage();
        pageStack_->addWidget(homePage_);
        pageStack_->addWidget(appsPage_);
        pageStack_->addWidget(workspacePage_);
        pageStack_->addWidget(appearancePage_);
        pageStack_->addWidget(systemPage_);
        bodyLayout->addWidget(pageStack_, 1);
        outer->addWidget(body, 1);
        outer->addWidget(buildDock());
        setCentralWidget(background);

        auto* searchShortcut = new QShortcut(QKeySequence("Ctrl+K"), this);
        QObject::connect(searchShortcut, &QShortcut::activated, this, [this]() { openAppLauncher(); });
        auto* launcherShortcut = new QShortcut(QKeySequence("Ctrl+Space"), this);
        QObject::connect(launcherShortcut, &QShortcut::activated, this, [this]() { openAppLauncher(); });
        auto* overviewShortcut = new QShortcut(QKeySequence("Ctrl+Tab"), this);
        QObject::connect(overviewShortcut, &QShortcut::activated, this, [this]() { openOverview(); });
        auto* notificationsShortcut = new QShortcut(QKeySequence("Ctrl+Shift+N"), this);
        QObject::connect(notificationsShortcut, &QShortcut::activated, this, [this]() { openNotifications(); });
        auto* quickSettingsShortcut = new QShortcut(QKeySequence("Ctrl+Alt+S"), this);
        QObject::connect(quickSettingsShortcut, &QShortcut::activated, this, [this]() { openQuickSettings(); });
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
        bar->setFixedHeight(56);
        auto* layout = new QHBoxLayout(bar);
        layout->setContentsMargins(22, 4, 22, 4);
        layout->setSpacing(16);

        auto* brand = label("DAK", "eyebrow");
        QFont brandFont = brand->font();
        brandFont.setPointSize(13);
        brandFont.setWeight(QFont::Bold);
        brand->setFont(brandFont);
        layout->addWidget(brand);
        layout->addWidget(label("Mora", "muted"));
        auto* workspace = label("Личное", "muted");
        workspace->setObjectName("current-workspace-label");
        layout->addWidget(workspace);
        layout->addStretch(1);
        layout->addWidget(label("DAK", "muted"));

        globalSearch_ = new QLineEdit;
        globalSearch_->setObjectName("global-search");
        globalSearch_->setPlaceholderText("Найти в DAK   Ctrl+K");
        globalSearch_->setMaximumWidth(270);
        globalSearch_->setClearButtonEnabled(true);
        layout->addWidget(globalSearch_);

        const auto addShellAction = [this, layout](const QString& glyph,
                                                   const QString& objectName,
                                                   const QString& accessibleName,
                                                   auto action) {
            auto* button = new QPushButton(glyph);
            button->setObjectName(objectName);
            button->setAccessibleName(accessibleName);
            button->setToolTip(accessibleName);
            button->setProperty("class", "shellAction");
            button->setCursor(Qt::PointingHandCursor);
            button->setFixedSize(40, 40);
            QFont iconFont = button->font();
            iconFont.setPointSize(15);
            button->setFont(iconFont);
            layout->addWidget(button);
            QObject::connect(button, &QPushButton::clicked, this, action);
        };
        addShellAction("▦", "open-overview", "Обзор окон", [this]() { openOverview(); });
        addShellAction("⌕", "open-app-launcher", "Приложения", [this]() { openAppLauncher(); });
        addShellAction("◷", "open-notifications", "Уведомления", [this]() { openNotifications(); });
        addShellAction("☷", "open-quick-settings", "Быстрые настройки", [this]() { openQuickSettings(); });

        dateLabel_ = label({}, "muted");
        timeLabel_ = label({}, "body");
        layout->addWidget(dateLabel_);
        layout->addWidget(timeLabel_);
        QObject::connect(globalSearch_, &QLineEdit::returnPressed, this, [this]() {
            openAppLauncher(globalSearch_->text());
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
            {"⌂", "Домой"}, {"▦", "Приложения"}, {"▱", "Рабочее пространство"}, {"◈", "Оформление"}
        };
        const QStringList ids{"nav-home", "nav-apps", "nav-workspace", "nav-appearance"};
        for (int i = 0; i < items.size(); ++i) {
            auto* button = new QPushButton(items[i].first);
            button->setObjectName(ids[i]);
            button->setAccessibleName(items[i].second);
            button->setToolTip(items[i].second);
            button->setCheckable(true);
            button->setFixedSize(52, 52);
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
        QObject::connect(settings, &QPushButton::clicked, this, [this]() { showPage(4); });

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
            {"R", "reaper-workbench"}, {"⚙", "setupup"}, {"↻", "sestem"},
            {"⌁", "unify"}, {"⌘", "mora-boost"}, {"✳", "security"}
        };
        for (const auto& item : items) {
            auto* button = new QPushButton(item.first);
            button->setFixedSize(44, 44);
            const AppInfo dockApp = findApp(item.second);
            button->setAccessibleName(dockApp.name);
            button->setToolTip(dockApp.name);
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
        auto* setup = actionButton("Настроить рабочую среду");
        setup->setObjectName("open-setupup");
        quickLayout->addWidget(setup);
        auto* system = actionButton("Центр системы");
        system->setObjectName("open-system-center");
        quickLayout->addWidget(system);
        QObject::connect(openWorkspace, &QPushButton::clicked, this, [this]() { openDesignWorkspace(); });
        QObject::connect(browseApps, &QPushButton::clicked, this, [this]() { showPage(1); });
        QObject::connect(setup, &QPushButton::clicked, this, [this]() { openAppWindow("setupup"); });
        QObject::connect(system, &QPushButton::clicked, this, [this]() { openAppWindow("sestem"); });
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

        auto* catalogueMeta = new QHBoxLayout;
        appsCount_ = label({}, "muted");
        catalogueMeta->addWidget(appsCount_);
        catalogueMeta->addStretch(1);
        catalogueMeta->addWidget(label("ЛОКАЛЬНЫЕ ПРИЛОЖЕНИЯ · БЕЗ СКРЫТЫХ ЗАПУСКОВ", "eyebrow"));
        layout->addLayout(catalogueMeta);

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

        auto* arrangements = new QHBoxLayout;
        auto* gridLayout = actionButton("Сетка 2×2");
        gridLayout->setObjectName("window-layout-grid");
        auto* columns = actionButton("Три колонки");
        columns->setObjectName("window-layout-columns");
        auto* focus = actionButton("Фокусное окно");
        focus->setObjectName("window-layout-focus");
        arrangements->addWidget(gridLayout);
        arrangements->addWidget(columns);
        arrangements->addWidget(focus);
        layout->addLayout(arrangements);
        QObject::connect(gridLayout, &QPushButton::clicked, this, [this]() { arrangeWindows("grid"); });
        QObject::connect(columns, &QPushButton::clicked, this, [this]() { arrangeWindows("columns"); });
        QObject::connect(focus, &QPushButton::clicked, this, [this]() { arrangeWindows("focus"); });

        layout->addWidget(label(
            "Mora создаёт отдельные top-level окна и задаёт им начальную геометрию. Финальное размещение и ограничения окон остаются за host window manager до появления DuckOS Window Manager.",
            "muted"));
        layout->addStretch(1);
        return page;
    }

    bool applyWallpaperId(const QString& id, bool persist = true)
    {
        const auto it = std::find_if(wallpaperPresets().cbegin(), wallpaperPresets().cend(),
            [&id](const WallpaperPreset& preset) { return preset.id == id; });
        if (it == wallpaperPresets().cend() || !backdrop_) return false;

        const QPixmap wallpaper(wallpaperAssetPath(*it));
        if (wallpaper.isNull()) return false;

        backdrop_->setWallpaper(wallpaper);
        selectedWallpaperId_ = it->id;
        if (persist) {
            QSettings settings("DuckOS", "Mora");
            settings.setValue("appearance/wallpaperId", selectedWallpaperId_);
            settings.sync();
        }

        for (QPushButton* button : findChildren<QPushButton*>()) {
            if (button->objectName().startsWith("wallpaper-")) {
                button->setChecked(button->objectName() == "wallpaper-" + selectedWallpaperId_);
            }
        }
        return true;
    }

    QWidget* buildAppearancePage()
    {
        auto* page = new QWidget;
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(18, 12, 18, 14);
        layout->setSpacing(12);
        layout->addWidget(label("DESIGN FOUNDATION", "eyebrow"));
        layout->addWidget(label("Оформление рабочего стола", "title"));
        layout->addWidget(label(
            "Шесть направлений из Figma. Изображения хранятся локально; системные цвета DuckOS остаются чёрными, белыми и жёлтыми.",
            "subtitle"));

        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        auto* content = new QWidget;
        auto* grid = new QGridLayout(content);
        grid->setContentsMargins(0, 8, 8, 8);
        grid->setHorizontalSpacing(12);
        grid->setVerticalSpacing(12);

        int index = 0;
        for (const WallpaperPreset& preset : wallpaperPresets()) {
            const QString path = wallpaperAssetPath(preset);
            auto* card = new QPushButton;
            card->setObjectName("wallpaper-" + preset.id);
            card->setProperty("wallpaperCard", true);
            card->setCheckable(true);
            card->setAccessibleName("Выбрать оформление: " + preset.name);
            card->setMinimumSize(300, 190);

            auto* cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(8, 8, 8, 8);
            cardLayout->setSpacing(6);
            auto* preview = new QLabel;
            preview->setAlignment(Qt::AlignCenter);
            preview->setMinimumHeight(112);
            preview->setMaximumHeight(132);
            preview->setPixmap(QPixmap(path).scaled(
                280, 124, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
            preview->setAttribute(Qt::WA_TransparentForMouseEvents);
            cardLayout->addWidget(preview);

            auto* title = label(preset.name);
            title->setAttribute(Qt::WA_TransparentForMouseEvents);
            cardLayout->addWidget(title);
            auto* description = label(preset.description, "muted");
            description->setAttribute(Qt::WA_TransparentForMouseEvents);
            cardLayout->addWidget(description);

            QObject::connect(card, &QPushButton::clicked, this,
                [this, id = preset.id]() { applyWallpaperId(id); });
            grid->addWidget(card, index / 2, index % 2);
            ++index;
        }
        scroll->setWidget(content);
        layout->addWidget(scroll, 1);
        layout->addWidget(label(
            "Фон не меняет палитру системных состояний, контраст, фокус или цвет действий. Выбор сохраняется в локальных настройках Mora.",
            "muted"));
        return page;
    }

    QWidget* buildSystemPage()
    {
        auto* page = new QWidget;
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(18, 12, 18, 14);
        layout->setSpacing(14);
        layout->addWidget(label("SYSTEM UI", "eyebrow"));
        layout->addWidget(label("Центр управления", "title"));
        layout->addWidget(label("Состояние текущей host-native сессии Mora.", "subtitle"));

        auto* status = panel();
        auto* statusLayout = new QVBoxLayout(status);
        statusLayout->setContentsMargins(18, 16, 18, 18);
        statusLayout->setSpacing(10);
        statusLayout->addWidget(label("НАТИВНАЯ ОБОЛОЧКА", "eyebrow"));
        statusLayout->addWidget(label("Qt 6 Widgets", "heading"));
        statusLayout->addWidget(label("Окна, ввод и фокус обслуживаются оконной системой хостовой ОС.", "muted"));
        statusLayout->addWidget(label("СЛУЖБЫ ЯДРА DUCKOS", "eyebrow"));
        statusLayout->addWidget(label("Не подключены в текущей Stage 1 сессии", "body"));
        statusLayout->addWidget(label("Compositor, Window Manager, process broker и power service остаются отдельными kernel milestones.", "muted"));
        layout->addWidget(status);

        auto* actions = new QHBoxLayout;
        auto* appearance = actionButton("Настроить оформление");
        auto* workspace = actionButton("Рабочее пространство");
        actions->addWidget(appearance);
        actions->addWidget(workspace);
        QObject::connect(appearance, &QPushButton::clicked, this, [this]() { showPage(3); });
        QObject::connect(workspace, &QPushButton::clicked, this, [this]() { showPage(2); });
        layout->addLayout(actions);
        layout->addStretch(1);
        return page;
    }

    QPushButton* makeAppTile(const AppInfo& app, const QString& subtitle)
    {
        auto* tile = new QPushButton;
        tile->setObjectName("appTile");
        tile->setMinimumHeight(appTileHeight());
        tile->setCursor(Qt::PointingHandCursor);

        auto* column = new QVBoxLayout(tile);
        column->setContentsMargins(16, 15, 16, 14);
        column->setSpacing(9);

        auto* top = new QHBoxLayout;
        auto* glyph = label(categoryGlyph(app.category), "tileIcon");
        glyph->setAlignment(Qt::AlignCenter);
        top->addWidget(glyph);
        top->addStretch(1);
        top->addWidget(label(maturityText(app.maturity), "tileMeta"));
        column->addLayout(top);

        auto* name = label(app.name, "tileName");
        column->addWidget(name);
        column->addWidget(label(
            subtitle.isEmpty() ? categoryName(app.category) : subtitle,
            "tileCategory"
        ));

        auto* footer = new QHBoxLayout;
        footer->addWidget(label(categoryName(app.category), "muted"));
        footer->addStretch(1);
        footer->addWidget(label("Открыть  ↗", "tileAction"));
        column->addLayout(footer);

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
        const int availableWidth = appGrid_->parentWidget()
            ? appGrid_->parentWidget()->width()
            : 900;
        const int columns = std::max(1, std::min(4, availableWidth / 270));
        int position = 0;
        const int columns = appGridColumns();
        for (const AppInfo& app : apps_) {
            const QString searchable = (
                app.name + " " + app.id + " " + categoryName(app.category) + " "
                + maturityText(app.maturity)
            ).toCaseFolded();
            if (!query.isEmpty() && !searchable.contains(query)) continue;

            if (category == "creative" && app.category != "creative"
                && app.category != "audio" && app.category != "photos") continue;
            if (category == "work" && app.category != "productivity"
                && app.category != "files" && app.category != "notes"
                && app.category != "knowledge" && app.category != "ecosystem") continue;
            if (category == "system" && app.category != "system"
                && app.category != "security" && app.category != "recovery"
                && app.category != "workspace") continue;

            auto* tile = makeAppTile(app, categoryName(app.category) + " · " + maturityText(app.maturity));
            appGrid_->addWidget(tile, position / columns, position % columns);
            ++position;
        }

        if (appsCount_) {
            appsCount_->setText(QString("Показано %1 из %2").arg(position).arg(apps_.size()));
        }
        if (position == 0) {
            auto* empty = label("Ничего не найдено. Измените запрос или категорию.", "muted");
            appGrid_->addWidget(empty, 0, 0, 1, columns);
        }
        for (int column = 0; column < columns; ++column) appGrid_->setColumnStretch(column, 1);
        appGrid_->setRowStretch((position + columns - 1) / columns, 1);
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
        recordNotification(app.name, "Окно открыто", "Приложение запущено в локальном сеансе Mora.");
        window->setClosedCallback([this, name = app.name]() {
            recordNotification(name, "Окно закрыто", "Окно приложения закрыто пользователем.");
        });
    }

    void showPage(int index)
    {
        if (!pageStack_ || index < 0 || index >= pageStack_->count()) return;
        pageStack_->setCurrentIndex(index);
        if (index == 1) rebuildAppsGrid();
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
    QFont interfaceFont = application.font();
    if (interfaceFont.pointSizeF() < 10.5) interfaceFont.setPointSizeF(10.5);
    application.setFont(interfaceFont);
    loadThemeTokens();
    QApplication::setApplicationName("Mora");
    QApplication::setOrganizationName("DAK");

    const bool selfTest = application.arguments().contains("--self-test");
    DAKDesktopWindow window;
    if (selfTest) {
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
