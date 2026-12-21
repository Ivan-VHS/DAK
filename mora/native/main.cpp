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
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QSet>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>

#ifndef DAK_MORA_CATALOG_PATH
#define DAK_MORA_CATALOG_PATH "mora/apps.json"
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
    QFile file(QString::fromUtf8(DAK_MORA_CATALOG_PATH));
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open Mora application catalogue: %1").arg(file.errorString());
        return {};
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("Invalid Mora catalogue JSON: %1").arg(parseError.errorString());
        return {};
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

int main(int argc, char *argv[])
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
        QMessageBox::critical(nullptr, QStringLiteral("Mora"), error);
        return 2;
    }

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
    });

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
