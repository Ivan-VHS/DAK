#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"

#include <QDateTime>
#include <QKeySequence>
#include <QLineEdit>
#include <QDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSize>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QScreen>
#include <QGuiApplication>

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
