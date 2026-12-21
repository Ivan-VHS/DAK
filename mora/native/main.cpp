#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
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
#include <QFileInfo>
#include <QProcess>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>

#ifndef DAK_MORA_CATALOG_PATH
#define DAK_MORA_CATALOG_PATH "mora/apps.json"
#endif

#ifndef DAK_POTREBY_EXECUTABLE_PATH
#define DAK_POTREBY_EXECUTABLE_PATH ""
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

    const QJsonArray applications = document.object().value(QStringLiteral("built_in_apps")).toArray();
    if (applications.isEmpty()) {
        if (error) *error = QStringLiteral("Mora catalogue contains no built-in applications.");
        return {};
    }

    for (qsizetype index = 0; index < applications.size(); ++index) {
        const QJsonObject app = applications.at(index).toObject();
        if (app.value(QStringLiteral("id")).toString().isEmpty()
            || app.value(QStringLiteral("name")).toString().isEmpty()) {
            if (error) *error = QStringLiteral("Mora catalogue entry %1 is missing an id or name.").arg(index);
            return {};
        }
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
