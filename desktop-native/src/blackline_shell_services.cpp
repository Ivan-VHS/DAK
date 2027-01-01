#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"

#include <QDateTime>
#include <QDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QScreen>
#include <QGuiApplication>

using namespace blackline_ui;

void BlacklineShellWindow::refreshSystemFacts()
{
    const QStorageInfo storage = QStorageInfo::root();
    QString storageText = QStringLiteral("STORAGE · UNKNOWN");
    if (storage.isValid() && storage.isReady() && storage.bytesTotal() > 0) {
        const quint64 total = static_cast<quint64>(storage.bytesTotal());
        const quint64 available = static_cast<quint64>(qMax<qint64>(0, storage.bytesAvailable()));
        storageText = QStringLiteral("ROOT · %1 FREE / %2 TOTAL")
            .arg(humanBytes(available), humanBytes(total));
    }
    if (status_ != nullptr) status_->setToolTip(storageText);

    const auto setMetric = [this](const QString &name, const QString &value) {
        if (auto *label = findChild<QLabel *>(name)) label->setText(value);
    };

    setMetric(QStringLiteral("intelligenceSnapshotTimestamp"),
        QStringLiteral("OBSERVED · %1").arg(QDateTime::currentDateTime().toString(Qt::ISODate)));
    setMetric(QStringLiteral("intelligenceHostOs"), QSysInfo::prettyProductName());
    setMetric(QStringLiteral("intelligenceHostKernel"), QSysInfo::kernelVersion());
    setMetric(QStringLiteral("intelligenceArchitecture"), QSysInfo::currentCpuArchitecture());

    const int logicalThreads = QThread::idealThreadCount();
    setMetric(QStringLiteral("intelligenceCpuThreads"),
        logicalThreads > 0 ? QString::number(logicalThreads) : QStringLiteral("UNKNOWN"));
    setMetric(QStringLiteral("intelligenceStorage"), storageStatusText());
    setMetric(QStringLiteral("intelligenceSessionStore"),
        continuumStore_ != nullptr
            ? QStringLiteral("HOST-SIDE STORE ATTACHED · NOT KERNEL TELEMETRY")
            : QStringLiteral("NOT AVAILABLE"));
}

QString BlacklineShellWindow::systemStatusText() const
{
    QStringList facts;
    facts << QStringLiteral("OS: %1").arg(QSysInfo::prettyProductName());
    facts << QStringLiteral("Kernel: %1").arg(QSysInfo::kernelVersion());
    facts << QStringLiteral("Architecture: %1").arg(QSysInfo::currentCpuArchitecture());
    const int logicalThreads = QThread::idealThreadCount();
    facts << (logicalThreads > 0
        ? QStringLiteral("Logical CPU threads: %1").arg(logicalThreads)
        : QStringLiteral("Logical CPU threads: unknown"));
    facts << QStringLiteral("Continuum store: %1").arg(continuumStore_ != nullptr
        ? QStringLiteral("available; no kernel desktop provider attached")
        : QStringLiteral("unavailable"));
    QScreen *active = QGuiApplication::primaryScreen();
    if (active != nullptr) {
        facts << QStringLiteral("Display: %1 x %2 @ %3 DPI")
            .arg(active->geometry().width()).arg(active->geometry().height())
            .arg(active->logicalDotsPerInch(), 0, 'f', 1);
    } else {
        facts << QStringLiteral("Display: unknown");
    }
    return facts.join(QLatin1Char('\n'));
}

QString BlacklineShellWindow::storageStatusText() const
{
    const QStorageInfo storage = QStorageInfo::root();
    if (!storage.isValid() || !storage.isReady() || storage.bytesTotal() <= 0) {
        return QStringLiteral("Unknown · root storage provider unavailable");
    }
    const quint64 total = static_cast<quint64>(storage.bytesTotal());
    const quint64 available = static_cast<quint64>(qMax<qint64>(0, storage.bytesAvailable()));
    const quint64 used = total > available ? total - available : 0U;
    return QStringLiteral("%1 used / %2 total · %3 free")
        .arg(humanBytes(used), humanBytes(total), humanBytes(available));
}

void BlacklineShellWindow::refreshNotifications()
{
    if (notificationList_ == nullptr) return;
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    const QStringList history = settings.value(QStringLiteral("notifications/history")).toStringList();
    notificationList_->clear();
    for (const QString &entry : history) notificationList_->addItem(entry);
    if (history.isEmpty()) notificationList_->addItem(QStringLiteral("Нет локальных событий."));
}

void BlacklineShellWindow::postNotification(const QString &message)
{
    const QString clean = message.trimmed().left(240);
    if (clean.isEmpty()) return;
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    QStringList history = settings.value(QStringLiteral("notifications/history")).toStringList();
    history.prepend(QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))
        + QStringLiteral(" · ") + clean);
    while (history.size() > 100) history.removeLast();
    settings.setValue(QStringLiteral("notifications/history"), history);
    settings.sync();
    refreshNotifications();
}

void BlacklineShellWindow::openApplication(const QString &id)
{
    const ApplicationInfo *app = catalog_.find(id);
    if (app == nullptr) {
        QMessageBox::warning(this, QStringLiteral("DAK"), QStringLiteral("Приложение отсутствует в текущем каталоге."));
        return;
    }
    if (!app->nativeAction.isEmpty()) {
        NativeApps::open(app->nativeAction, app->id, app->name, catalog_.rootPath(), this);
        postNotification(QStringLiteral("Открыто приложение: %1").arg(app->name));
        return;
    }
    if (app->launchable) {
        launchProcess(*app);
        return;
    }
    QMessageBox::information(this, app->name,
        QStringLiteral("%1\n\nНативная реализация пока не подключена. Запуск браузерного прототипа не подменяет нативное приложение.")
            .arg(app->description));
}

void BlacklineShellWindow::launchProcess(const ApplicationInfo &app)
{
    QString error;
    QProcess *process = launcher_.start(app, &error);
    if (process == nullptr) {
        QMessageBox::warning(this, QStringLiteral("DAK · %1").arg(app.name), error);
        return;
    }
    postNotification(QStringLiteral("Запущен процесс: %1").arg(app.name));
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("%1 · Process output").arg(app.name));
    dialog->resize(820, 560);
    auto *layout = new QVBoxLayout(dialog);
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setMaximumBlockCount(2000);
    auto *close = makeAction(QStringLiteral("ЗАКРЫТЬ ВЫВОД"), dialog);
    layout->addWidget(output, 1);
    layout->addWidget(close);
    connect(process, &QProcess::readyReadStandardOutput, dialog, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(process->readAllStandardOutput()));
    });
    connect(process, &QProcess::finished, dialog, [process, output](int exitCode, QProcess::ExitStatus) {
        output->appendPlainText(QStringLiteral("\n[process finished: %1]").arg(exitCode));
        process->deleteLater();
    });
    connect(process, &QProcess::errorOccurred, dialog, [process, output](QProcess::ProcessError) {
        output->appendPlainText(QStringLiteral("\n[process error: %1]").arg(process->errorString()));
    });
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    dialog->show();
}
