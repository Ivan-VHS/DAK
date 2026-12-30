#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "system_readiness.hpp"

#include <QDateTime>
#include <QKeySequence>
#include <QLineEdit>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSize>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QScreen>
#include <QGuiApplication>
#include <QListWidgetItem>

using namespace blackline_ui;


void BlacklineShellWindow::openCommandPalette()
{
    struct PaletteCommand {
        QString title;
        QString detail;
        QString searchText;
        QString action;
    };

    const QStringList pageTitles = {
        QStringLiteral("Командный центр"),
        QStringLiteral("Приложения"),
        QStringLiteral("Файлы"),
        QStringLiteral("Терминал"),
        QStringLiteral("Система"),
        QStringLiteral("Настройки"),
        QStringLiteral("Магазин"),
        QStringLiteral("Рабочие столы"),
        QStringLiteral("Уведомления"),
        QStringLiteral("Центр управления")
    };
    const QStringList pageDetails = {
        QStringLiteral("Главный экран и сводка"),
        QStringLiteral("Каталог и запуск приложений"),
        QStringLiteral("Локальные файлы"),
        QStringLiteral("Инструменты командной строки"),
        QStringLiteral("Сведения о host-платформе"),
        QStringLiteral("Внешний вид и параметры сеанса"),
        QStringLiteral("Каталог программного обеспечения"),
        QStringLiteral("Локальные профили рабочих пространств"),
        QStringLiteral("История событий оболочки"),
        QStringLiteral("Системные компоненты и архитектура")
    };

    QList<PaletteCommand> commands;
    for (int index = 0; index < pageTitles.size(); ++index) {
        if (pages_ == nullptr || index >= pages_->count()) break;
        const QString title = pageTitles.at(index);
        const QString detail = pageDetails.at(index);
        commands.append({
            title,
            detail,
            (title + QLatin1Char(' ') + detail).toCaseFolded(),
            QStringLiteral("page:%1").arg(index)
        });
    }

    for (size_t index = 0U; index < dak_blackline_profile_count(); ++index) {
        const dak_blackline_profile *profile = dak_blackline_profile_at(index);
        if (profile == nullptr ||
            dak_blackline_profile_validate(profile) != DAK_BLACKLINE_PROFILE_ISSUE_NONE) {
            continue;
        }

        const QString id = QString::fromUtf8(profile->id);
        const QString name = QString::fromUtf8(profile->name);
        const QString detail = QStringLiteral("Профиль оформления");
        commands.append({
            name,
            detail,
            (name + QLatin1Char(' ') + detail + QLatin1Char(' ') + id).toCaseFolded(),
            QStringLiteral("profile:%1").arg(id)
        });
    }

    for (const ApplicationInfo &application : catalog_.applications()) {
        const QString state = !application.nativeAction.isEmpty()
            ? QStringLiteral("NATIVE ACTION")
            : (application.launchable
                ? QStringLiteral("READY")
                : QStringLiteral("NOT CONNECTED"));
        const QString detail = QStringLiteral("%1 · %2").arg(application.category, state);
        const QString searchable = application.name + QLatin1Char(' ') +
            application.category + QLatin1Char(' ') +
            application.description + QLatin1Char(' ') + application.id;
        commands.append({
            application.name,
            detail,
            searchable.toCaseFolded(),
            QStringLiteral("app:%1").arg(application.id)
        });
    }

    QDialog dialog(this);
    dialog.setObjectName(QStringLiteral("moraCommandPalette"));
    dialog.setWindowTitle(QStringLiteral("Mora Command Palette"));
    dialog.setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    dialog.setWindowFlag(Qt::FramelessWindowHint, true);
    dialog.setWindowModality(Qt::WindowModal);
    dialog.setMinimumSize(620, 460);
    dialog.resize(760, 560);
    dialog.setStyleSheet(QStringLiteral(
        "QDialog#moraCommandPalette { background:#080808; color:#FFFFFF; border:1px solid #FFD400; border-radius:18px; }"
        "QLabel#commandPaletteHeading { color:#FFD400; font-size:12pt; font-weight:900; }"
        "QLabel#commandPaletteHint { color:#A6A6A6; font-size:8pt; }"
        "QLineEdit#commandPaletteSearch { background:#151515; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:10px; padding:12px 14px; selection-background-color:#FFD400; selection-color:#080808; }"
        "QLineEdit#commandPaletteSearch:focus { border-color:#FFD400; }"
        "QListWidget#commandPaletteResults { background:#101010; color:#FFFFFF; border:1px solid #333333; border-radius:12px; outline:0; padding:5px; }"
        "QListWidget#commandPaletteResults::item { padding:11px 12px; border-bottom:1px solid #242424; }"
        "QListWidget#commandPaletteResults::item:selected { background:#3A3100; color:#FFD400; border-left:3px solid #FFD400; }"
        "QLabel#commandPaletteEmpty { color:#A6A6A6; padding:12px; }"
    ));

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(12);

    auto *heading = new QLabel(QStringLiteral("MORA  /  COMMAND PALETTE"), &dialog);
    heading->setObjectName(QStringLiteral("commandPaletteHeading"));
    auto *hint = new QLabel(
        QStringLiteral("РАЗДЕЛЫ  ·  ПРИЛОЖЕНИЯ  ·  ПРОФИЛИ  ·  Ctrl+K"),
        &dialog);
    hint->setObjectName(QStringLiteral("commandPaletteHint"));

    auto *search = new QLineEdit(&dialog);
    search->setObjectName(QStringLiteral("commandPaletteSearch"));
    search->setPlaceholderText(QStringLiteral("Найти приложение, раздел или профиль…"));
    search->setClearButtonEnabled(true);
    search->setMinimumHeight(48);

    auto *results = new QListWidget(&dialog);
    results->setObjectName(QStringLiteral("commandPaletteResults"));
    results->setSelectionMode(QAbstractItemView::SingleSelection);
    results->setUniformItemSizes(true);
    results->setWordWrap(true);
    results->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *empty = new QLabel(QStringLiteral("Ничего не найдено. Попробуй другое название."), &dialog);
    empty->setObjectName(QStringLiteral("commandPaletteEmpty"));
    empty->setAlignment(Qt::AlignCenter);

    layout->addWidget(heading);
    layout->addWidget(hint);
    layout->addWidget(search);
    layout->addWidget(results, 1);
    layout->addWidget(empty, 1);

    const auto refreshResults = [commands, results, empty](const QString &rawQuery) {
        results->clear();
        const QString query = rawQuery.simplified().toCaseFolded();
        for (const PaletteCommand &command : commands) {
            if (!query.isEmpty() && !command.searchText.contains(query)) continue;

            auto *item = new QListWidgetItem(
                QStringLiteral("%1   ·   %2").arg(command.title, command.detail),
                results);
            item->setData(Qt::UserRole, command.action);
            item->setToolTip(command.searchText);
            item->setSizeHint(QSize(0, 48));
            if (results->count() >= 40) break;
        }

        const bool hasResults = results->count() > 0;
        results->setVisible(hasResults);
        empty->setVisible(!hasResults);
        if (hasResults) results->setCurrentRow(0);
    };

    const auto activateCurrent = [this, &dialog, results] {
        QListWidgetItem *selected = results->currentItem();
        if (selected == nullptr && results->count() > 0) selected = results->item(0);
        if (selected == nullptr) return;

        const QString target = selected->data(Qt::UserRole).toString();
        const int separator = target.indexOf(QLatin1Char(':'));
        if (separator <= 0) return;

        const QString kind = target.left(separator);
        const QString value = target.mid(separator + 1);
        dialog.accept();

        if (kind == QStringLiteral("page")) {
            bool ok = false;
            const int page = value.toInt(&ok);
            if (ok) navigateTo(page);
        } else if (kind == QStringLiteral("app")) {
            openApplication(value);
        } else if (kind == QStringLiteral("profile")) {
            applyProfile(value);
        }
    };

    connect(search, &QLineEdit::textChanged, &dialog, refreshResults);
    connect(search, &QLineEdit::returnPressed, &dialog, activateCurrent);
    connect(results, &QListWidget::itemActivated, &dialog,
        [activateCurrent](QListWidgetItem *) { activateCurrent(); });

    auto *moveDown = new QShortcut(QKeySequence(Qt::Key_Down), &dialog);
    moveDown->setContext(Qt::WidgetWithChildrenShortcut);
    connect(moveDown, &QShortcut::activated, &dialog, [results] {
        if (results->count() == 0) return;
        const int current = qMax(0, results->currentRow());
        results->setCurrentRow(qMin(results->count() - 1, current + 1));
    });

    auto *moveUp = new QShortcut(QKeySequence(Qt::Key_Up), &dialog);
    moveUp->setContext(Qt::WidgetWithChildrenShortcut);
    connect(moveUp, &QShortcut::activated, &dialog, [results] {
        if (results->count() == 0) return;
        const int current = results->currentRow() < 0 ? 0 : results->currentRow();
        results->setCurrentRow(qMax(0, current - 1));
    });

    refreshResults(QString());
    search->setFocus(Qt::ShortcutFocusReason);

    QScreen *screen = QGuiApplication::screenAt(mapToGlobal(rect().center()));
    if (screen == nullptr) screen = QGuiApplication::primaryScreen();
    if (screen != nullptr) {
        dialog.move(screen->availableGeometry().center() - dialog.rect().center());
    }

    if (dialog.exec() != QDialog::Accepted) return;
}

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
    const QString snapshot = settings.value(QStringLiteral("notifications/records_v1")).toString();

    if (!snapshot.isEmpty()) {
        if (!notificationModel_.load(snapshot.toUtf8())) {
            settings.setValue(QStringLiteral("notifications/invalid_backup"), snapshot.left(32768));
            notificationModel_.clear();
            settings.setValue(
                QStringLiteral("notifications/records_v1"),
                QString::fromUtf8(notificationModel_.save()));
            settings.sync();
        }
    } else {
        const QStringList legacy = settings.value(QStringLiteral("notifications/history")).toStringList();
        if (!legacy.isEmpty()) {
            notificationModel_.loadLegacy(legacy);
            settings.setValue(
                QStringLiteral("notifications/records_v1"),
                QString::fromUtf8(notificationModel_.save()));
            settings.remove(QStringLiteral("notifications/history"));
            settings.sync();
        }
    }

    focusModeActive_ = settings.value(QStringLiteral("notifications/focus_mode"), false).toBool();
    if (focusMode_ != nullptr && focusMode_->isChecked() != focusModeActive_) {
        const QSignalBlocker blocker(focusMode_);
        focusMode_->setChecked(focusModeActive_);
    }

    notificationList_->clear();
    dak::notifications::Filter filter = dak::notifications::Filter::All;
    if (notificationFilter_ != nullptr) {
        const int value = notificationFilter_->currentData().toInt();
        if (value == static_cast<int>(dak::notifications::Filter::Unread)) {
            filter = dak::notifications::Filter::Unread;
        } else if (value == static_cast<int>(dak::notifications::Filter::Important)) {
            filter = dak::notifications::Filter::Important;
        }
    }

    const QVector<dak::notifications::Entry> entries = notificationModel_.visible(filter);
    for (const dak::notifications::Entry &entry : entries) {
        const QString timestamp = entry.createdAtUtc.toLocalTime().toString(QStringLiteral("dd.MM · HH:mm"));
        const QString state = entry.read ? QStringLiteral("ПРОЧИТАНО") : QStringLiteral("НОВОЕ");
        QString label = QStringLiteral("%1  ·  %2\n%3  /  %4  ·  %5")
            .arg(timestamp,
                 dak::notifications::Model::severityLabel(entry.severity),
                 entry.source,
                 entry.title,
                 state);
        if (entry.severity == dak::notifications::Severity::Error) {
            label.prepend(QStringLiteral("●  "));
        } else if (entry.severity == dak::notifications::Severity::Warning) {
            label.prepend(QStringLiteral("▲  "));
        } else {
            label.prepend(QStringLiteral("○  "));
        }

        auto *item = new QListWidgetItem(label, notificationList_);
        item->setData(Qt::UserRole, entry.id);
        item->setToolTip(entry.body);
        QFont font = item->font();
        font.setBold(!entry.read);
        item->setFont(font);
    }

    if (entries.isEmpty()) {
        auto *empty = new QListWidgetItem(
            filter == dak::notifications::Filter::Unread
                ? QStringLiteral("Непрочитанных событий нет.")
                : filter == dak::notifications::Filter::Important
                    ? QStringLiteral("Важных событий нет.")
                    : QStringLiteral("Локальная история пока пуста."),
            notificationList_);
        empty->setFlags(Qt::NoItemFlags);
    }

    if (notificationButton_ != nullptr) {
        const int unread = notificationModel_.unreadCount();
        notificationButton_->setText(QStringLiteral("◉  %1").arg(unread));
        notificationButton_->setToolTip(
            unread > 0
                ? QStringLiteral("%1 непрочитанных событий · открыть Attention Center").arg(unread)
                : QStringLiteral("Все события прочитаны · открыть Attention Center"));
    }
}

void BlacklineShellWindow::persistNotifications()
{
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    settings.setValue(
        QStringLiteral("notifications/records_v1"),
        QString::fromUtf8(notificationModel_.save()));
    settings.sync();
}

void BlacklineShellWindow::postNotification(
    const QString &message,
    const QString &source,
    dak::notifications::Severity severity)
{
    const QString clean = message.trimmed().left(240);
    if (clean.isEmpty()) return;

    const QString origin = source.trimmed().isEmpty()
        ? QStringLiteral("Mora Shell")
        : source.trimmed().left(64);

    dak::notifications::Entry entry;
    entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    entry.title = origin.left(80);
    entry.body = clean;
    entry.source = origin;
    entry.severity = severity;
    entry.createdAtUtc = QDateTime::currentDateTimeUtc();
    entry.read = false;

    if (!notificationModel_.post(entry)) return;
    persistNotifications();
    refreshNotifications();

    if (!focusModeActive_
        && trayIcon_ != nullptr
        && trayIcon_->isVisible()
        && QSystemTrayIcon::supportsMessages()) {
        QSystemTrayIcon::MessageIcon icon = QSystemTrayIcon::Information;
        if (severity == dak::notifications::Severity::Warning) {
            icon = QSystemTrayIcon::Warning;
        } else if (severity == dak::notifications::Severity::Error) {
            icon = QSystemTrayIcon::Critical;
        }
        trayIcon_->showMessage(entry.title, entry.body, icon, 4500);
    }
}

void BlacklineShellWindow::openApplication(const QString &id)
{
    const ApplicationInfo *app = catalog_.find(id);
    if (app == nullptr) {
        postNotification(QStringLiteral("Приложение отсутствует в текущем каталоге."),
                         QStringLiteral("Application Launcher"), dak::notifications::Severity::Warning);
        QMessageBox::warning(this, QStringLiteral("DAK"), QStringLiteral("Приложение отсутствует в текущем каталоге."));
        return;
    }
    if (!app->nativeAction.isEmpty()) {
        NativeApps::open(app->nativeAction, app->id, app->name, catalog_.rootPath(), this);
        postNotification(QStringLiteral("Открыто приложение: %1").arg(app->name), app->name, dak::notifications::Severity::Success);
        return;
    }
    if (app->launchable) {
        launchProcess(*app);
        return;
    }
    postNotification(QStringLiteral("Нативная реализация приложения пока не подключена."),
                     app->name, dak::notifications::Severity::Warning);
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
        postNotification(error.trimmed().isEmpty()
                ? QStringLiteral("Не удалось запустить приложение.")
                : error,
            app.name, dak::notifications::Severity::Error);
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
