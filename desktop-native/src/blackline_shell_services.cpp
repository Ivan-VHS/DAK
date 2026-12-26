#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"

#include <QDateTime>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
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
    if (storage.isValid() && storage.isReady() && storage.bytesTotal() > 0) {
        const quint64 total = static_cast<quint64>(storage.bytesTotal());
        const quint64 available = static_cast<quint64>(qMax<qint64>(0, storage.bytesAvailable()));
        storageText = QStringLiteral("ROOT · %1 FREE / %2 TOTAL")
            .arg(humanBytes(available), humanBytes(total));
    }
    status_->setToolTip(storageText);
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

void BlacklineShellWindow::refreshActivity()
{
    const std::size_t activeCount = activityModel_.activeCount();
    const std::size_t totalCount = activityModel_.records().size();
    const std::size_t finishedCount = totalCount >= activeCount ? totalCount - activeCount : 0U;

    if (activityBadge_ != nullptr) {
        activityBadge_->setText(QStringLiteral("PULSE · %1").arg(static_cast<qulonglong>(activeCount)));
        activityBadge_->setToolTip(QStringLiteral("Native app processes currently tracked by Mora Live Pulse."));
    }
    if (homeActivitySummary_ != nullptr) {
        homeActivitySummary_->setText(activeCount == 0U
            ? QStringLiteral("LIVE PULSE · QUIET · NO ACTIVE APP PROCESSES")
            : QStringLiteral("LIVE PULSE · %1 ACTIVE APP PROCESS(ES)").arg(static_cast<qulonglong>(activeCount)));
    }
    if (activitySummary_ != nullptr) {
        activitySummary_->setText(QStringLiteral("%1 ACTIVE · %2 RECENT")
            .arg(static_cast<qulonglong>(activeCount))
            .arg(static_cast<qulonglong>(finishedCount)));
    }
    if (activityList_ == nullptr) return;

    activityList_->clear();
    const std::int64_t nowMs = static_cast<std::int64_t>(QDateTime::currentMSecsSinceEpoch());
    const auto &records = activityModel_.records();
    if (records.empty()) {
        auto *empty = new QListWidgetItem(QStringLiteral(
            "Нет запусков в этой сессии. Запустите доступное приложение из каталога DAK."));
        empty->setFlags(Qt::NoItemFlags);
        activityList_->addItem(empty);
        return;
    }

    const auto formatDuration = [](std::int64_t durationMs) {
        const qint64 seconds = static_cast<qint64>(durationMs / 1000);
        const qint64 hours = seconds / 3600;
        const qint64 minutes = (seconds % 3600) / 60;
        const qint64 remainder = seconds % 60;
        return QStringLiteral("%1:%2:%3")
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(remainder, 2, 10, QLatin1Char('0'));
    };

    for (auto it = records.rbegin(); it != records.rend(); ++it) {
        const LiveActivityRecord &record = *it;
        const bool running = record.state == LiveActivityState::Running;
        auto *item = new QListWidgetItem(activityList_);
        auto *row = new QFrame(activityList_);
        row->setObjectName(QStringLiteral("blacklinePanel"));
        row->setMinimumHeight(62);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(12, 8, 12, 8);
        rowLayout->setSpacing(16);

        auto *copy = new QVBoxLayout;
        copy->setSpacing(3);
        const QString name = QString::fromUtf8(record.label.data(),
            static_cast<qsizetype>(record.label.size()));
        auto *title = new QLabel(name, row);
        title->setObjectName(QStringLiteral("eyebrow"));
        copy->addWidget(title);

        const QString started = QDateTime::fromMSecsSinceEpoch(
            static_cast<qint64>(record.startedAtMs)).toString(QStringLiteral("HH:mm:ss"));
        const QString pid = record.processId > 0
            ? QString::number(static_cast<qlonglong>(record.processId))
            : QStringLiteral("UNKNOWN");
        auto *details = new QLabel(QStringLiteral("PID %1 · STARTED %2").arg(pid, started), row);
        details->setObjectName(QStringLiteral("mutedText"));
        copy->addWidget(details);
        rowLayout->addLayout(copy, 1);

        QString stateText;
        switch (record.state) {
        case LiveActivityState::Running:
            stateText = QStringLiteral("RUNNING · %1")
                .arg(formatDuration(LiveActivityModel::elapsedMs(record, nowMs)));
            break;
        case LiveActivityState::Completed:
            stateText = QStringLiteral("COMPLETED · EXIT %1 · %2")
                .arg(record.exitCode)
                .arg(formatDuration(LiveActivityModel::elapsedMs(record, nowMs)));
            break;
        case LiveActivityState::Failed:
            stateText = QStringLiteral("FAILED · EXIT %1 · %2")
                .arg(record.exitCode)
                .arg(formatDuration(LiveActivityModel::elapsedMs(record, nowMs)));
            break;
        case LiveActivityState::Crashed:
            stateText = QStringLiteral("CRASHED · %1")
                .arg(formatDuration(LiveActivityModel::elapsedMs(record, nowMs)));
            break;
        }
        auto *state = new QLabel(stateText, row);
        state->setObjectName(running ? QStringLiteral("eyebrow") : QStringLiteral("mutedText"));
        rowLayout->addWidget(state);

        if (running) {
            const QPointer<QProcess> process = activityProcesses_.value(static_cast<quint64>(record.id));
            if (!process.isNull()) {
                auto *stop = makeAction(QStringLiteral("ОСТАНОВИТЬ"), row);
                connect(stop, &QPushButton::clicked, this,
                    [this, id = static_cast<quint64>(record.id)] { requestStopActivity(id); });
                rowLayout->addWidget(stop);
            }
        }

        item->setSizeHint(QSize(720, 72));
        activityList_->setItemWidget(item, row);
    }
}

void BlacklineShellWindow::trackProcess(const ApplicationInfo &application, QProcess *process)
{
    if (process == nullptr) return;
    const std::uint64_t id = activityModel_.begin(
        application.name.toUtf8().toStdString(),
        static_cast<std::int64_t>(QDateTime::currentMSecsSinceEpoch()),
        static_cast<std::int64_t>(process->processId()));
    if (id == 0U) {
        process->terminate();
        QPointer<QProcess> guarded(process);
        QTimer::singleShot(2500, this, [guarded] {
            if (guarded && guarded->state() != QProcess::NotRunning) guarded->kill();
        });
        QMessageBox::warning(this, QStringLiteral("Mora Live Pulse"),
            QStringLiteral("Невозможно зарегистрировать процесс в ограниченном журнале активности. "
                           "Запуск остановлен, чтобы не оставлять незарегистрированный процесс."));
        return;
    }

    const quint64 activityId = static_cast<quint64>(id);
    activityProcesses_.insert(activityId, QPointer<QProcess>(process));
    connect(process, &QProcess::finished, this,
        [this, activityId](int exitCode, QProcess::ExitStatus exitStatus) {
            activityModel_.complete(static_cast<std::uint64_t>(activityId), exitCode,
                exitStatus == QProcess::CrashExit,
                static_cast<std::int64_t>(QDateTime::currentMSecsSinceEpoch()));
            activityProcesses_.remove(activityId);
            refreshActivity();
        });
    refreshActivity();
}

void BlacklineShellWindow::requestStopActivity(quint64 activityId)
{
    const QPointer<QProcess> process = activityProcesses_.value(activityId);
    if (process.isNull() || process->state() == QProcess::NotRunning) return;

    QString applicationName = QStringLiteral("selected application");
    for (const LiveActivityRecord &record : activityModel_.records()) {
        if (record.id == static_cast<std::uint64_t>(activityId)) {
            applicationName = QString::fromUtf8(record.label.data(),
                static_cast<qsizetype>(record.label.size()));
            break;
        }
    }
    const auto answer = QMessageBox::question(this, QStringLiteral("STOP PROCESS"),
        QStringLiteral("Отправить запрос на завершение процесса %1?").arg(applicationName),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes) return;

    process->terminate();
    QPointer<QProcess> guarded(process);
    QTimer::singleShot(2500, this, [guarded] {
        if (guarded && guarded->state() != QProcess::NotRunning) guarded->kill();
    });
    postNotification(QStringLiteral("Отправлен запрос на остановку: %1").arg(applicationName));
}

void BlacklineShellWindow::launchProcess(const ApplicationInfo &app)
{
    if (activityModel_.activeCount() >= LiveActivityModel::MaxRecords) {
        QMessageBox::information(this, QStringLiteral("Mora Live Pulse"),
            QStringLiteral("Достигнут предел в 32 одновременно отслеживаемых процесса. "
                           "Завершите один из запусков перед следующим."));
        return;
    }
    QString error;
    QProcess *process = launcher_.start(app, &error);
    if (process == nullptr) {
        QMessageBox::warning(this, QStringLiteral("DAK · %1").arg(app.name), error);
        return;
    }
    trackProcess(app, process);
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
