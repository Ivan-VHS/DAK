#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "system_readiness.hpp"

#include <QDateTime>
#include <QDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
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
    if (status_ == nullptr) return;

    const QStorageInfo storage = QStorageInfo::root();
    QString storageText = QStringLiteral("STORAGE · UNKNOWN");
    dak::desktop::SignalState storageSignal = dak::desktop::SignalState::unknown;
    std::optional<unsigned> usedPercent;
    quint64 availableBytes = 0U;
    quint64 totalBytes = 0U;
    if (storage.isValid() && storage.isReady() && storage.bytesTotal() > 0) {
        totalBytes = static_cast<quint64>(storage.bytesTotal());
        availableBytes = static_cast<quint64>(qMax<qint64>(0, storage.bytesAvailable()));
        usedPercent = dak::desktop::storage_used_percent(totalBytes, availableBytes);
        storageSignal = dak::desktop::storage_signal_state(totalBytes, availableBytes);
        if (usedPercent.has_value()) {
            storageText = QStringLiteral("ROOT · %1% USED / %2 FREE")
                .arg(*usedPercent).arg(humanBytes(availableBytes));
        }
    }
    status_->setToolTip(storageText);

    const int totalApps = static_cast<int>(catalog_.applications().size());
    const int nativeApps = catalog_.nativeCount();
    const int processApps = catalog_.launchableCount();
    const int catalogueOnlyApps = qMax(0, totalApps - nativeApps - processApps);
    if (applicationInventory_ != nullptr) {
        applicationInventory_->setText(QStringLiteral("%1 total · %2 native · %3 process · %4 catalogue-only")
            .arg(totalApps).arg(nativeApps).arg(processApps).arg(catalogueOnlyApps));
    }
    if (continuumValue_ != nullptr) {
        continuumValue_->setText(continuumStore_ != nullptr
            ? QStringLiteral("HOST STORE ATTACHED · KERNEL PROVIDER NOT ATTACHED")
            : QStringLiteral("HOST STORE UNAVAILABLE"));
    }

    if (storageValue_ != nullptr && storageProgress_ != nullptr) {
        if (usedPercent.has_value()) {
            storageValue_->setText(QStringLiteral("%1% used · %2 free · %3 total")
                .arg(*usedPercent).arg(humanBytes(availableBytes)).arg(humanBytes(totalBytes)));
            storageProgress_->setValue(static_cast<int>(*usedPercent));
        } else {
            storageValue_->setText(QStringLiteral("Storage capacity unavailable"));
            storageProgress_->setValue(0);
        }
    }

    const dak::desktop::SignalState sessionSignal = dak::desktop::SignalState::ready;
    const dak::desktop::SignalState kernelSignal = dak::desktop::SignalState::limited;
    const dak::desktop::SignalState applicationSignal = totalApps > 0
        ? dak::desktop::SignalState::ready
        : dak::desktop::SignalState::unavailable;
    const dak::desktop::SignalState continuumSignal = continuumStore_ != nullptr
        ? dak::desktop::SignalState::limited
        : dak::desktop::SignalState::unavailable;
    const dak::desktop::SignalState networkSignal = dak::desktop::SignalState::unknown;
    const dak::desktop::SignalState computeSignal = dak::desktop::SignalState::unknown;
    const dak::desktop::SignalState securitySignal = dak::desktop::SignalState::unavailable;

    const auto setState = [](QLabel *label, dak::desktop::SignalState state) {
        if (label == nullptr) return;
        label->setText(QString::fromLatin1(dak::desktop::signal_state_name(state)));
        const QString color = state == dak::desktop::SignalState::ready
            ? QStringLiteral("#FFFFFF")
            : state == dak::desktop::SignalState::limited
                ? QStringLiteral("#FFE600")
                : QStringLiteral("#A6A6A6");
        label->setStyleSheet(QStringLiteral(
            "font-size:10px;font-weight:800;letter-spacing:1px;color:%1;").arg(color));
    };

    setState(sessionState_, sessionSignal);
    setState(kernelState_, kernelSignal);
    setState(applicationState_, applicationSignal);
    setState(continuumState_, continuumSignal);
    setState(storageState_, storageSignal);
    setState(networkState_, networkSignal);
    setState(computeState_, computeSignal);
    setState(securityState_, securitySignal);

    const dak::desktop::SignalSummary summary = dak::desktop::summarize_signals({
        sessionSignal, kernelSignal, applicationSignal, continuumSignal,
        storageSignal, networkSignal, computeSignal, securitySignal
    });
    if (systemPulseSummary_ != nullptr) {
        systemPulseSummary_->setText(QStringLiteral(
            "%1 READY   /   %2 LIMITED   /   %3 UNAVAILABLE   /   %4 UNKNOWN")
            .arg(static_cast<qulonglong>(summary.ready))
            .arg(static_cast<qulonglong>(summary.limited))
            .arg(static_cast<qulonglong>(summary.unavailable))
            .arg(static_cast<qulonglong>(summary.unknown)));
    }
    if (systemPulseUpdated_ != nullptr) {
        systemPulseUpdated_->setText(QStringLiteral("UPDATED · %1")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))));
    }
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
