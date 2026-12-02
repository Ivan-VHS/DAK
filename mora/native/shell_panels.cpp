#include "shell_panels.hpp"
#include "shell_backend.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <QClipboard>
#include <QFileInfo>
#include <QStringList>
#include <QFont>
#include <QVariant>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace {

std::function<void(const QString&)> g_openApplicationHandler;

using dak::shell::Backend;
namespace fs = std::filesystem;

Backend& backend()
{
    static Backend instance;
    return instance;
}

std::string toUtf8(const QString& value)
{
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

QString fromUtf8(const std::string& value)
{
    return QString::fromUtf8(value.data(), static_cast<int>(value.size()));
}

fs::path toPath(const QString& value)
{
#ifdef _WIN32
    return fs::path(value.toStdWString());
#else
    return fs::u8path(toUtf8(value));
#endif
}

QWidget* headerWidget(const QString& title, const QString& detail = {})
{
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 6);
    layout->setSpacing(4);
    auto* titleLabel = new QLabel(title);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(17);
    titleFont.setWeight(QFont::DemiBold);
    titleLabel->setFont(titleFont);
    layout->addWidget(titleLabel);
    if (!detail.isEmpty()) {
        auto* detailLabel = new QLabel(detail);
        detailLabel->setWordWrap(true);
        detailLabel->setStyleSheet("color:#A6A6A6;");
        layout->addWidget(detailLabel);
    }
    return box;
}

QPushButton* action(const QString& text)
{
    auto* button = new QPushButton(text);
    button->setMinimumHeight(38);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QTableWidget* table(const QStringList& headers)
{
    auto* result = new QTableWidget;
    result->setColumnCount(headers.size());
    result->setHorizontalHeaderLabels(headers);
    result->setSelectionBehavior(QAbstractItemView::SelectRows);
    result->setSelectionMode(QAbstractItemView::SingleSelection);
    result->setEditTriggers(QAbstractItemView::NoEditTriggers);
    result->setAlternatingRowColors(true);
    result->verticalHeader()->setVisible(false);
    result->horizontalHeader()->setStretchLastSection(true);
    result->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    result->setMinimumHeight(180);
    return result;
}

void setCell(QTableWidget* target, int row, int column, const QString& value)
{
    auto* item = new QTableWidgetItem(value);
    item->setToolTip(value);
    target->setItem(row, column, item);
}

QWidget* makeFileExplorer(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Файлы и локальный поиск",
        "Поиск по именам и содержимому текстовых файлов в выбранной папке. Символические ссылки пропускаются; удаление и запуск файлов здесь не выполняются."));

    auto* pathRow = new QHBoxLayout;
    auto* path = new QLineEdit(QDir::homePath());
    path->setPlaceholderText("Папка для индексации");
    auto* browse = action("Папка…");
    auto* scan = action("Обновить");
    pathRow->addWidget(path, 1);
    pathRow->addWidget(browse);
    pathRow->addWidget(scan);
    layout->addLayout(pathRow);

    auto* queryRow = new QHBoxLayout;
    auto* query = new QLineEdit;
    query->setPlaceholderText("Название или фраза в документе");
    auto* content = new QCheckBox("Искать внутри текста");
    auto* search = action("Найти");
    queryRow->addWidget(query, 1);
    queryRow->addWidget(content);
    queryRow->addWidget(search);
    layout->addLayout(queryRow);

    auto* results = table({"Имя", "Тип", "Размер", "Полный путь"});
    layout->addWidget(results, 1);
    auto* status = new QLabel("Выберите папку и нажмите «Обновить».");
    status->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(status);

    auto populate = [path, results, status]() {
        const auto rows = backend().listFiles(toPath(path->text()), 256);
        results->setRowCount(static_cast<int>(rows.size()));
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];
            setCell(results, i, 0, fromUtf8(row.name));
            setCell(results, i, 1, fromUtf8(row.type));
            setCell(results, i, 2, row.directory ? QStringLiteral("—") : QString::number(row.size_bytes));
            setCell(results, i, 3, fromUtf8(row.path.u8string()));
        }
        status->setText(QString("Элементов: %1 · Лимит вывода: 256").arg(rows.size()));
    };
    QObject::connect(browse, &QPushButton::clicked, root, [root, path]() {
        const QString selected = QFileDialog::getExistingDirectory(root, "Выберите папку", path->text());
        if (!selected.isEmpty()) path->setText(selected);
    });
    QObject::connect(scan, &QPushButton::clicked, root, populate);
    QObject::connect(search, &QPushButton::clicked, root, [path, query, content, results, status]() {
        const auto rows = backend().searchFiles(toPath(path->text()), toUtf8(query->text()), content->isChecked(), 256);
        results->setRowCount(static_cast<int>(rows.size()));
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];
            setCell(results, i, 0, fromUtf8(row.name));
            setCell(results, i, 1, row.matched_content ? "Совпадение в тексте" : "Имя файла");
            setCell(results, i, 2, QString::number(row.size_bytes));
            setCell(results, i, 3, fromUtf8(row.path.u8string()));
        }
        status->setText(QString("Найдено: %1 · просмотр ограничен защитным лимитом").arg(rows.size()));
    });
    QObject::connect(query, &QLineEdit::returnPressed, search, &QPushButton::click);
    populate();
    return root;
}

QWidget* makeTaskManager(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Состояние системы и процессы",
        "Чтение показателей хостовой ОС. Значения CPU/GPU/NPU не подменяются фиктивной телеметрией; этот модуль измеряет ОЗУ и список процессов."));
    auto* summary = new QLabel;
    summary->setWordWrap(true);
    summary->setStyleSheet("background:#171717;border:1px solid #343434;border-radius:10px;padding:12px;");
    layout->addWidget(summary);
    auto* controls = new QHBoxLayout;
    auto* refresh = action("Обновить процессы");
    controls->addWidget(refresh);
    controls->addStretch(1);
    layout->addLayout(controls);
    auto* processes = table({"PID", "Процесс", "ОЗУ"});
    layout->addWidget(processes, 1);
    auto refreshAll = [summary, processes]() {
        const auto state = backend().systemSnapshot();
        summary->setText(QString("%1 · %2 · %3 логических процессоров\nОЗУ: %4 МиБ всего / %5 МиБ доступно\nДиск /: %6 ГиБ всего / %7 ГиБ свободно")
            .arg(fromUtf8(state.operating_system), fromUtf8(state.architecture))
            .arg(state.logical_processors)
            .arg(state.total_memory_bytes / (1024ULL * 1024ULL))
            .arg(state.available_memory_bytes / (1024ULL * 1024ULL))
            .arg(state.disk_total_bytes / (1024ULL * 1024ULL * 1024ULL))
            .arg(state.disk_free_bytes / (1024ULL * 1024ULL * 1024ULL)));
        const auto rows = backend().listProcesses(128);
        processes->setRowCount(static_cast<int>(rows.size()));
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];
            setCell(processes, i, 0, QString::number(row.pid));
            setCell(processes, i, 1, fromUtf8(row.name));
            setCell(processes, i, 2, QString::number(row.resident_memory_bytes / (1024ULL * 1024ULL)) + " МиБ");
        }
    };
    QObject::connect(refresh, &QPushButton::clicked, root, refreshAll);
    refreshAll();
    return root;
}

QWidget* makeTerminal(QWidget* parent, bool assistantMode)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget(assistantMode ? "Mora AI · локальный помощник" : "Терминал DAK",
        assistantMode
            ? "Локальный справочник действий и диагностика. Это не облачная или генеративная модель: выполняются только явно разрешённые команды backend."
            : "Командная строка с allowlist. Произвольные команды Windows/Linux и shell chaining отклоняются."));
    auto* output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setPlainText(assistantMode
        ? "Я могу показать состояние хоста, процессы, снимки, уведомления и найти файлы.\nНапишите: status, processes, snapshots, notifications или help."
        : "DAK Shell Backend v1\nВведите help для списка разрешённых команд.");
    layout->addWidget(output, 1);
    auto* row = new QHBoxLayout;
    auto* input = new QLineEdit;
    input->setPlaceholderText(assistantMode ? "Спросите о состоянии системы…" : "help / status / processes …");
    auto* run = action(assistantMode ? "Спросить" : "Выполнить");
    row->addWidget(input, 1);
    row->addWidget(run);
    layout->addLayout(row);
    auto execute = [output, input, assistantMode]() {
        QString command = input->text().trimmed();
        if (command.isEmpty()) return;
        if (assistantMode) {
            const QString lowered = command.toLower();
            if (lowered.contains("процесс") || lowered.contains("process")) command = "processes";
            else if (lowered.contains("сним") || lowered.contains("snapshot")) command = "snapshots";
            else if (lowered.contains("уведом") || lowered.contains("notification")) command = "notifications";
            else if (lowered.contains("статус") || lowered.contains("состояни") || lowered.contains("status")) command = "status";
            else if (lowered.contains("помощ") || lowered == "help") command = "help";
            else command = "help";
        }
        output->appendPlainText(QStringLiteral("\n> ") + input->text());
        output->appendPlainText(fromUtf8(backend().runSafeCommand(toUtf8(command))));
        input->clear();
    };
    QObject::connect(run, &QPushButton::clicked, root, execute);
    QObject::connect(input, &QLineEdit::returnPressed, run, &QPushButton::click);
    return root;
}

QWidget* makeClipboard(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Локальное хранилище буфера",
        "Никакого скрытого перехвата: текст добавляется только после нажатия кнопки. Сначала включите эту функцию в панели приватности."));
    auto* preview = new QPlainTextEdit;
    preview->setPlaceholderText("Вставьте или введите текст для ручного сохранения…");
    preview->setMaximumHeight(110);
    layout->addWidget(preview);
    auto* controls = new QHBoxLayout;
    auto* capture = action("Сохранить введённый текст");
    auto* fromSystem = action("Сохранить системный буфер");
    auto* clear = action("Очистить vault");
    controls->addWidget(capture);
    controls->addWidget(fromSystem);
    controls->addWidget(clear);
    layout->addLayout(controls);
    auto* items = table({"Время", "Текст"});
    layout->addWidget(items, 1);
    auto refresh = [items]() {
        const auto rows = backend().listClipboardEntries();
        items->setRowCount(static_cast<int>(rows.size()));
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];
            setCell(items, i, 0, QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(row.created_unix_ms)).toString("yyyy-MM-dd HH:mm:ss"));
            setCell(items, i, 1, fromUtf8(row.text.substr(0, 512)));
        }
    };
    QObject::connect(capture, &QPushButton::clicked, root, [root, preview, refresh]() {
        const auto result = backend().saveClipboardText(toUtf8(preview->toPlainText()));
        QMessageBox::information(root, "Буфер DAK", fromUtf8(result.message));
        if (result.succeeded) { preview->clear(); refresh(); }
    });
    QObject::connect(fromSystem, &QPushButton::clicked, root, [root, preview, refresh]() {
        const QString text = QApplication::clipboard()->text();
        const auto result = backend().saveClipboardText(toUtf8(text));
        QMessageBox::information(root, "Буфер DAK", fromUtf8(result.message));
        if (result.succeeded) refresh();
    });
    QObject::connect(clear, &QPushButton::clicked, root, [root, refresh]() {
        if (QMessageBox::question(root, "Очистить буфер", "Удалить локальные записи буфера?") != QMessageBox::Yes) return;
        const auto result = backend().clearClipboardVault();
        QMessageBox::information(root, "Буфер DAK", fromUtf8(result.message));
        refresh();
    });
    QObject::connect(items, &QTableWidget::cellDoubleClicked, root, [items](int row, int) {
        if (row < 0) return;
        const auto entries = backend().listClipboardEntries();
        if (static_cast<std::size_t>(row) < entries.size()) QApplication::clipboard()->setText(fromUtf8(entries[static_cast<std::size_t>(row)].text));
    });
    refresh();
    return root;
}

QWidget* makeSnapshots(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Снимки и откат файлов", "Снимок копирует выбранную папку в локальное хранилище DAK. Восстановление требует подтверждения, текущая версия сохраняется рядом как rollback."));
    auto* pathRow = new QHBoxLayout;
    auto* path = new QLineEdit(QDir::homePath());
    auto* browse = action("Выбрать папку");
    auto* create = action("Создать снимок");
    pathRow->addWidget(path, 1);
    pathRow->addWidget(browse);
    pathRow->addWidget(create);
    layout->addLayout(pathRow);
    auto* label = new QLineEdit;
    label->setPlaceholderText("Метка снимка (необязательно)");
    layout->addWidget(label);
    auto* snapshots = table({"Создан", "Метка", "Файлы", "Размер", "ID"});
    layout->addWidget(snapshots, 1);
    auto* actions = new QHBoxLayout;
    auto* refresh = action("Обновить список");
    auto* restore = action("Восстановить выбранный снимок");
    actions->addWidget(refresh);
    actions->addWidget(restore);
    actions->addStretch(1);
    layout->addLayout(actions);
    auto refreshRows = [snapshots]() {
        const auto rows = backend().listSnapshots();
        snapshots->setRowCount(static_cast<int>(rows.size()));
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];
            setCell(snapshots, i, 0, QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(row.created_unix_ms)).toString("yyyy-MM-dd HH:mm"));
            setCell(snapshots, i, 1, fromUtf8(row.label));
            setCell(snapshots, i, 2, QString::number(row.files));
            setCell(snapshots, i, 3, QString::number(row.bytes / (1024ULL * 1024ULL)) + " МиБ");
            setCell(snapshots, i, 4, fromUtf8(row.id));
        }
    };
    QObject::connect(browse, &QPushButton::clicked, root, [root, path]() {
        const QString selected = QFileDialog::getExistingDirectory(root, "Папка для снимка", path->text());
        if (!selected.isEmpty()) path->setText(selected);
    });
    QObject::connect(create, &QPushButton::clicked, root, [root, path, label, refreshRows]() {
        if (QMessageBox::question(root, "Создать снимок", "Скопировать выбранную папку в локальное хранилище DAK? Исходные файлы не изменяются.") != QMessageBox::Yes) return;
        const auto result = backend().createSnapshot(toPath(path->text()), toUtf8(label->text()));
        QMessageBox::information(root, "Снимки DAK", fromUtf8(result.message));
        refreshRows();
    });
    QObject::connect(refresh, &QPushButton::clicked, root, refreshRows);
    QObject::connect(restore, &QPushButton::clicked, root, [root, snapshots, refreshRows]() {
        const int row = snapshots->currentRow();
        if (row < 0 || !snapshots->item(row, 4)) {
            QMessageBox::warning(root, "Снимки DAK", "Сначала выберите снимок.");
            return;
        }
        const QString id = snapshots->item(row, 4)->text();
        if (QMessageBox::warning(root, "Подтвердить откат",
            "Заменить исходную папку содержимым снимка? Текущая версия будет сохранена в соседнем .dak-rollback-* каталоге.",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        const auto result = backend().restoreSnapshot(toUtf8(id), true);
        QMessageBox::information(root, "Снимки DAK", fromUtf8(result.message));
        refreshRows();
    });
    refreshRows();
    return root;
}

QWidget* makePrivacy(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Приватность и локальная политика", "Параметры сохраняются локально. Они управляют функциями DAK, но не заменяют разрешения Windows, firewall, драйверы или аппаратные блокировки."));
    struct Setting { const char* key; const char* title; const char* description; const char* fallback; };
    const Setting settings[] = {
        {"privacy.clipboard_capture", "Хранилище буфера", "Разрешить ручное сохранение записей в локальный clipboard vault.", "false"},
        {"privacy.agent_offline", "Только локальные действия AI-панели", "Не отправлять содержимое из панели в сетевой сервис (сетевой AI-провайдер здесь не подключён).", "true"},
        {"privacy.confirm_file_deletion", "Подтверждать операции с файлами", "Настройка политики UI; файловая панель сейчас не удаляет файлы.", "true"},
        {"notifications.quiet_mode", "Тихий режим уведомлений", "Подавлять уведомления DAK в локальных поверхностях, не меняя системные уведомления ОС.", "false"}
    };
    for (const auto& setting : settings) {
        auto* check = new QCheckBox(QString::fromUtf8(setting.title));
        check->setChecked(backend().preference(setting.key, setting.fallback) == "true");
        auto* note = new QLabel(QString::fromUtf8(setting.description));
        note->setWordWrap(true);
        note->setStyleSheet("color:#A6A6A6;margin-left:24px;");
        layout->addWidget(check);
        layout->addWidget(note);
        QObject::connect(check, &QCheckBox::toggled, root, [setting, root](bool enabled) {
            if (!backend().setPreference(setting.key, enabled ? "true" : "false"))
                QMessageBox::warning(root, "Приватность DAK", "Параметр не прошёл проверку схемы.");
        });
    }
    layout->addStretch(1);
    return root;
}

QWidget* makeNotifications(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Центр уведомлений", "Локальная лента DAK: сообщения не публикуются в системном Notification Center и не синхронизируются между устройствами."));
    auto* title = new QLineEdit;
    title->setPlaceholderText("Заголовок");
    auto* body = new QLineEdit;
    body->setPlaceholderText("Сообщение");
    auto* post = action("Добавить уведомление");
    layout->addWidget(title);
    layout->addWidget(body);
    layout->addWidget(post);
    auto* rowsTable = table({"Время", "Статус", "Заголовок", "Сообщение", "ID"});
    layout->addWidget(rowsTable, 1);
    auto refreshRows = [rowsTable]() {
        const auto rows = backend().listNotifications();
        rowsTable->setRowCount(static_cast<int>(rows.size()));
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];
            setCell(rowsTable, i, 0, QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(row.created_unix_ms)).toString("HH:mm:ss dd.MM"));
            setCell(rowsTable, i, 1, row.read ? "Прочитано" : "Новое");
            setCell(rowsTable, i, 2, fromUtf8(row.title));
            setCell(rowsTable, i, 3, fromUtf8(row.body));
            setCell(rowsTable, i, 4, fromUtf8(row.id));
        }
    };
    QObject::connect(post, &QPushButton::clicked, root, [root, title, body, refreshRows]() {
        const auto result = backend().postNotification(toUtf8(title->text()), toUtf8(body->text()));
        if (!result.succeeded) QMessageBox::warning(root, "Уведомления DAK", fromUtf8(result.message));
        else { title->clear(); body->clear(); refreshRows(); }
    });
    QObject::connect(rowsTable, &QTableWidget::cellDoubleClicked, root, [rowsTable, refreshRows](int row, int) {
        if (row < 0 || !rowsTable->item(row, 4)) return;
        backend().markNotificationRead(toUtf8(rowsTable->item(row, 4)->text()), true);
        refreshRows();
    });
    refreshRows();
    return root;
}

QWidget* makeSettings(QWidget* parent, const QString& applicationId)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Центр управления DAK", "Реальные локальные профили интерфейса, аудиопроекта и игрового режима. Частоты CPU/GPU, яркость, VRR и управление драйверами здесь не изменяются."));
    auto* form = new QFormLayout;
    auto* theme = new QComboBox;
    theme->addItem("Тёмная", "dark"); theme->addItem("Светлая", "light");
    theme->setCurrentIndex(theme->findData(QString::fromStdString(backend().preference("ui.theme", "dark"))));
    auto* sample = new QComboBox;
    for (const auto& value : {"44100", "48000", "88200", "96000"}) sample->addItem(QString::fromLatin1(value) + " Hz", value);
    sample->setCurrentIndex(sample->findData(QString::fromStdString(backend().preference("audio.sample_rate", "48000"))));
    auto* buffer = new QComboBox;
    for (const auto& value : {"64", "128", "256", "512", "1024"}) buffer->addItem(QString::fromLatin1(value) + " samples", value);
    buffer->setCurrentIndex(buffer->findData(QString::fromStdString(backend().preference("audio.buffer_size", "256"))));
    auto* profile = new QComboBox;
    profile->addItem("Balanced", "balanced"); profile->addItem("Focus", "focus"); profile->addItem("Creator", "creator"); profile->addItem("Gaming", "gaming");
    profile->setCurrentIndex(profile->findData(QString::fromStdString(backend().preference("workspace.last_profile", "balanced"))));
    auto* focus = new QCheckBox("Focus mode"); focus->setChecked(backend().preference("ui.focus_mode", "false") == "true");
    auto* comfort = new QCheckBox("Comfort mode"); comfort->setChecked(backend().preference("ui.comfort_mode", "false") == "true");
    auto* gameMode = new QCheckBox("Game mode preference"); gameMode->setChecked(backend().preference("game.mode_enabled", "false") == "true");
    auto* vrr = new QCheckBox("VRR preference (сохранённый профиль, не применяет драйвер) "); vrr->setChecked(backend().preference("game.vrr_enabled", "false") == "true");
    auto* adaptive = new QCheckBox("Adaptive triggers preference"); adaptive->setChecked(backend().preference("game.adaptive_triggers", "false") == "true");
    auto* leftDeadzone = new QComboBox; auto* rightDeadzone = new QComboBox;
    for (int i = 0; i <= 50; i += 5) { leftDeadzone->addItem(QString::number(i) + "%", i); rightDeadzone->addItem(QString::number(i) + "%", i); }
    leftDeadzone->setCurrentIndex(leftDeadzone->findData(QString::fromStdString(backend().preference("game.left_deadzone", "10")).toInt()));
    rightDeadzone->setCurrentIndex(rightDeadzone->findData(QString::fromStdString(backend().preference("game.right_deadzone", "10")).toInt()));
    form->addRow("Тема", theme); form->addRow("Частота аудиопроекта", sample); form->addRow("Размер буфера", buffer); form->addRow("Профиль", profile);
    form->addRow(focus); form->addRow(comfort); form->addRow(gameMode); form->addRow(vrr); form->addRow(adaptive);
    form->addRow("Левая мёртвая зона", leftDeadzone); form->addRow("Правая мёртвая зона", rightDeadzone);
    layout->addLayout(form);
    auto* save = action("Сохранить настройки");
    layout->addWidget(save);
    auto* status = new QLabel("Настройки применяются как сохранённые предпочтения DAK.");
    status->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(status);
    QObject::connect(save, &QPushButton::clicked, root,
        [theme, sample, buffer, profile, focus, comfort, gameMode, vrr, adaptive, leftDeadzone, rightDeadzone, status]() {
        bool ok = true;
        ok &= backend().setPreference("ui.theme", toUtf8(theme->currentData().toString()));
        ok &= backend().setPreference("audio.sample_rate", toUtf8(sample->currentData().toString()));
        ok &= backend().setPreference("audio.buffer_size", toUtf8(buffer->currentData().toString()));
        ok &= backend().setPreference("workspace.last_profile", toUtf8(profile->currentData().toString()));
        ok &= backend().setPreference("ui.focus_mode", focus->isChecked() ? "true" : "false");
        ok &= backend().setPreference("ui.comfort_mode", comfort->isChecked() ? "true" : "false");
        ok &= backend().setPreference("game.mode_enabled", gameMode->isChecked() ? "true" : "false");
        ok &= backend().setPreference("game.vrr_enabled", vrr->isChecked() ? "true" : "false");
        ok &= backend().setPreference("game.adaptive_triggers", adaptive->isChecked() ? "true" : "false");
        ok &= backend().setPreference("game.left_deadzone", toUtf8(leftDeadzone->currentData().toString()));
        ok &= backend().setPreference("game.right_deadzone", toUtf8(rightDeadzone->currentData().toString()));
        status->setText(ok ? "Сохранено локально. Аппаратные настройки не изменялись." : "Некоторые значения отклонены схемой параметров.");
    });
    layout->addStretch(1);
    Q_UNUSED(applicationId);
    return root;
}

QWidget* makePeInspector(QWidget* parent, bool allowLaunch)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget(allowLaunch ? "EXE Runner · инспектор" : "PE / DLL Inspector",
        "Проверка PE/COFF заголовков и таблицы импортов без загрузки кода. Запуск возможен только для выбранного пользователем EXE после отдельного подтверждения."));
    auto* pathRow = new QHBoxLayout;
    auto* path = new QLineEdit;
    path->setPlaceholderText("Выберите EXE или DLL");
    auto* browse = action("Выбрать файл");
    auto* inspect = action("Проверить PE");
    pathRow->addWidget(path, 1); pathRow->addWidget(browse); pathRow->addWidget(inspect);
    layout->addLayout(pathRow);
    auto* report = new QPlainTextEdit; report->setReadOnly(true);
    layout->addWidget(report, 1);
    auto* launch = action("Запустить выбранный EXE");
    launch->setVisible(allowLaunch);
    layout->addWidget(launch);
    QObject::connect(browse, &QPushButton::clicked, root, [root, path]() {
        const QString file = QFileDialog::getOpenFileName(root, "Выберите PE файл", QDir::homePath(), "Windows binaries (*.exe *.dll);;All files (*.*)");
        if (!file.isEmpty()) path->setText(file);
    });
    QObject::connect(inspect, &QPushButton::clicked, root, [path, report]() {
        const auto info = backend().inspectPortableExecutable(toPath(path->text()));
        if (!info.valid) { report->setPlainText(fromUtf8(info.error)); return; }
        QString text = QString("Формат: %1\nАрхитектура: %2\nПодсистема: %3\nСекций: %4\nMachine: 0x%5\n\nИмпортируемые DLL:\n")
            .arg(fromUtf8(info.format), fromUtf8(info.architecture), fromUtf8(info.subsystem_name))
            .arg(info.sections).arg(info.machine, 4, 16, QLatin1Char('0'));
        for (const auto& dll : info.imported_dlls) text += "• " + fromUtf8(dll) + "\n";
        if (info.imported_dlls.empty()) text += "(таблица импортов отсутствует или не содержит известных DLL)\n";
        report->setPlainText(text);
    });
    QObject::connect(launch, &QPushButton::clicked, root, [root, path, report]() {
        if (QMessageBox::warning(root, "Запуск внешнего EXE",
            "Запустить выбранный исполняемый файл отдельным пользовательским процессом хостовой ОС? Код EXE не проверяется на безопасность.",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        const auto result = backend().launchExecutable(toPath(path->text()), true);
        report->appendPlainText("\n" + fromUtf8(result.message) + (result.id.empty() ? QString{} : " · PID " + fromUtf8(result.id)));
    });
    return root;
}

QWidget* makeGameHub(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Игровой центр и HUD telemetry", "Открытие игры — только по выбранному EXE и явному подтверждению. HUD читает импортированный CSV; живого GPU/NPU/gamepad API в этой сборке нет."));
    auto* launchRow = new QHBoxLayout;
    auto* executable = new QLineEdit;
    executable->setPlaceholderText("Путь к игре / EXE");
    auto* browseExe = action("EXE…");
    auto* launch = action("Запустить");
    launchRow->addWidget(executable, 1); launchRow->addWidget(browseExe); launchRow->addWidget(launch);
    layout->addLayout(launchRow);
    auto* telemetryRow = new QHBoxLayout;
    auto* telemetryPath = new QLineEdit;
    telemetryPath->setPlaceholderText("CSV: fps, frame_time_ms, gpu_percent, cpu_percent");
    auto* browseCsv = action("CSV…");
    auto* importCsv = action("Импортировать телеметрию");
    telemetryRow->addWidget(telemetryPath, 1); telemetryRow->addWidget(browseCsv); telemetryRow->addWidget(importCsv);
    layout->addLayout(telemetryRow);
    auto* report = new QPlainTextEdit; report->setReadOnly(true); layout->addWidget(report, 1);
    QObject::connect(browseExe, &QPushButton::clicked, root, [root, executable]() {
        const QString file = QFileDialog::getOpenFileName(root, "Выберите исполняемый файл", QDir::homePath(), "Executables (*.exe);;All files (*.*)");
        if (!file.isEmpty()) executable->setText(file);
    });
    QObject::connect(launch, &QPushButton::clicked, root, [root, executable, report]() {
        if (QMessageBox::question(root, "Запуск игры", "Запустить выбранный EXE отдельным процессом?") != QMessageBox::Yes) return;
        const auto result = backend().launchExecutable(toPath(executable->text()), true);
        report->appendPlainText(fromUtf8(result.message) + (result.id.empty() ? QString{} : " · PID " + fromUtf8(result.id)));
    });
    QObject::connect(browseCsv, &QPushButton::clicked, root, [root, telemetryPath]() {
        const QString file = QFileDialog::getOpenFileName(root, "Выберите CSV телеметрии", QDir::homePath(), "CSV (*.csv);;All files (*.*)");
        if (!file.isEmpty()) telemetryPath->setText(file);
    });
    QObject::connect(importCsv, &QPushButton::clicked, root, [telemetryPath, report]() {
        const auto data = backend().readFrameTelemetryCsv(toPath(telemetryPath->text()));
        if (!data.valid) { report->setPlainText(fromUtf8(data.error)); return; }
        report->setPlainText(QString("Сэмплов: %1\nПоследний FPS: %2\nСредний FPS: %3\nFrame time: %4 ms\nGPU из файла: %5\nCPU из файла: %6")
            .arg(data.samples).arg(data.latest_fps, 0, 'f', 1).arg(data.average_fps, 0, 'f', 1)
            .arg(data.latest_frame_time_ms, 0, 'f', 2)
            .arg(data.gpu_percent < 0 ? "н/д" : QString::number(data.gpu_percent, 'f', 1) + "%")
            .arg(data.cpu_percent < 0 ? "н/д" : QString::number(data.cpu_percent, 'f', 1) + "%"));
    });
    return root;
}

QWidget* makeAudioMatrix(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Audio Matrix · параметры сессии", "Параметры проекта сохраняются локально и могут использоваться подключённым аудиоприложением. Управление аудиодрайвером и воспроизведение в этой панели не реализованы."));
    auto* sample = new QComboBox; for (const auto& v : {"44100", "48000", "88200", "96000"}) sample->addItem(QString::fromLatin1(v) + " Hz", QString::fromLatin1(v));
    auto* buffer = new QComboBox; for (const auto& v : {"64", "128", "256", "512", "1024"}) buffer->addItem(QString::fromLatin1(v) + " samples", QString::fromLatin1(v));
    auto* form = new QFormLayout; form->addRow("Sample rate", sample); form->addRow("Buffer size", buffer); layout->addLayout(form);
    sample->setCurrentIndex(sample->findData(QString::fromStdString(backend().preference("audio.sample_rate", "48000"))));
    buffer->setCurrentIndex(buffer->findData(QString::fromStdString(backend().preference("audio.buffer_size", "256"))));
    auto* save = action("Сохранить профиль аудио"); layout->addWidget(save);
    auto* status = new QLabel("Хостовый аудио backend не подключён этой панелью."); status->setWordWrap(true); status->setStyleSheet("color:#A6A6A6;"); layout->addWidget(status); layout->addStretch(1);
    QObject::connect(save, &QPushButton::clicked, root, [sample, buffer, status]() {
        const bool ok = backend().setPreference("audio.sample_rate", toUtf8(sample->currentData().toString())) &&
                        backend().setPreference("audio.buffer_size", toUtf8(buffer->currentData().toString()));
        status->setText(ok ? "Аудиопрофиль сохранён локально. Чтобы применить его, используйте аудиодвижок приложения." : "Профиль отклонён схемой.");
    });
    return root;
}

QWidget* makeMacros(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Быстрые действия и макросы", "Макросы сохраняют только типизированные команды allowlist. Они не могут запускать shell, PowerShell, произвольные программы или удалять данные."));
    auto* name = new QLineEdit; name->setPlaceholderText("Название набора действий"); layout->addWidget(name);
    auto* actionsBox = new QComboBox;
    actionsBox->addItem("Открыть файловую панель", "open:abriganza");
    actionsBox->addItem("Открыть заметки", "open:poi");
    actionsBox->addItem("Открыть Reaper Workbench", "open:reaper-workbench");
    actionsBox->addItem("Открыть терминал DAK", "open:terminal");
    actionsBox->addItem("Включить Focus mode", "preference:ui.focus_mode=true");
    actionsBox->addItem("Включить тихие уведомления", "preference:notifications.quiet_mode=true");
    layout->addWidget(actionsBox);
    auto* controls = new QHBoxLayout;
    auto* save = action("Сохранить действие как макрос");
    auto* run = action("Выполнить выбранный макрос");
    controls->addWidget(save); controls->addWidget(run); controls->addStretch(1);
    layout->addLayout(controls);
    auto* selector = new QComboBox; layout->addWidget(selector);
    auto* rows = table({"Название", "Действия", "ID"}); layout->addWidget(rows, 1);
    auto refreshRows = [rows, selector]() {
        const auto macros = backend().listMacros();
        rows->setRowCount(static_cast<int>(macros.size()));
        const QString previous = selector->currentData().toString();
        selector->clear();
        for (int i = 0; i < static_cast<int>(macros.size()); ++i) {
            const auto& macro = macros[static_cast<std::size_t>(i)];
            setCell(rows, i, 0, fromUtf8(macro.name));
            QStringList acts; for (const auto& item : macro.actions) acts << fromUtf8(item);
            setCell(rows, i, 1, acts.join(" · ")); setCell(rows, i, 2, fromUtf8(macro.id));
            selector->addItem(fromUtf8(macro.name), fromUtf8(macro.id));
        }
        const int oldIndex = selector->findData(previous);
        if (oldIndex >= 0) selector->setCurrentIndex(oldIndex);
    };
    QObject::connect(save, &QPushButton::clicked, root, [root, name, actionsBox, refreshRows]() {
        const auto result = backend().saveMacro(toUtf8(name->text()), {toUtf8(actionsBox->currentData().toString())});
        if (!result.succeeded) QMessageBox::warning(root, "Макрос DAK", fromUtf8(result.message));
        else { name->clear(); refreshRows(); }
    });
    QObject::connect(run, &QPushButton::clicked, root, [root, selector]() {
        const auto actions = backend().macroActions(toUtf8(selector->currentData().toString()));
        if (actions.empty()) { QMessageBox::warning(root, "Макрос DAK", "Выберите сохранённый макрос."); return; }
        QStringList results;
        for (const auto& raw : actions) {
            const QString command = fromUtf8(raw);
            if (command.startsWith("open:")) {
                const QString applicationId = command.mid(5);
                openNativeShellApplication(applicationId);
                results << ("Открыть: " + applicationId);
            } else if (command.startsWith("preference:")) {
                const QString assignment = command.mid(QStringLiteral("preference:").size());
                const int separator = assignment.indexOf('=');
                if (separator > 0) {
                    const bool saved = backend().setPreference(toUtf8(assignment.left(separator)), toUtf8(assignment.mid(separator + 1)));
                    results << (saved ? "Сохранено: " + assignment.left(separator) : "Отклонено: " + assignment.left(separator));
                }
            }
        }
        QMessageBox::information(root, "Макрос DAK", results.join("\n"));
    });
    refreshRows();
    return root;
}

QWidget* makeWindowTiler(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headerWidget("Пространственные окна", "Команды раскладки меняют геометрию уже открытых окон DAK в текущем host desktop. Это не управление чужими окнами ОС."));
    auto* info = new QLabel("Откройте несколько окон из Dock или каталога приложений, затем выберите раскладку."); info->setWordWrap(true); layout->addWidget(info);
    auto* row = new QHBoxLayout;
    auto* halves = action("Две колонки"); auto* grid = action("Сетка 2×2"); auto* cascade = action("Каскад"); row->addWidget(halves); row->addWidget(grid); row->addWidget(cascade); layout->addLayout(row); layout->addStretch(1);
    auto arrange = [root, info](int mode) {
        QList<QWidget*> windows;
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (!widget || widget == root->window() || !widget->property("dakAppId").isValid() || !widget->isVisible()) continue;
            windows.push_back(widget);
        }
        if (windows.isEmpty()) { info->setText("Нет открытых окон DAK для раскладки."); return; }
        QScreen* screen = QApplication::primaryScreen();
        const QRect area = screen ? screen->availableGeometry() : QRect(0, 0, 1440, 900);
        for (int i = 0; i < windows.size(); ++i) {
            QRect geometry;
            if (mode == 0) {
                const int width = area.width() / 2;
                geometry = QRect(area.x() + (i % 2) * width, area.y(), width, area.height());
            } else if (mode == 1) {
                const int width = area.width() / 2, height = area.height() / 2;
                geometry = QRect(area.x() + (i % 2) * width, area.y() + ((i / 2) % 2) * height, width, height);
            } else {
                geometry = QRect(area.x() + 44 * i, area.y() + 36 * i, area.width() * 3 / 4, area.height() * 3 / 4);
            }
            windows[i]->showNormal(); windows[i]->setGeometry(geometry);
        }
        info->setText(QString("Раскладка применена к окнам: %1").arg(windows.size()));
    };
    QObject::connect(halves, &QPushButton::clicked, root, [arrange]() { arrange(0); });
    QObject::connect(grid, &QPushButton::clicked, root, [arrange]() { arrange(1); });
    QObject::connect(cascade, &QPushButton::clicked, root, [arrange]() { arrange(2); });
    return root;
}

} // namespace

bool supportsNativeShellPanel(const QString& applicationId)
{
    static const QStringList ids{
        "abriganza", "desktop", "mora-boost", "updates", "security", "seu-beu",
        "mora-ai", "ai-copilot", "terminal", "clipboard-vault", "notifications", "workspace",
        "exedotexe", "runtime", "games-hub", "gamecharager", "illidia",
        "game-hud", "gamepad-profiles", "audio-matrix", "concrete-thump",
        "spatial-tiler", "quick-macros"
    };
    return ids.contains(applicationId);
}

void setNativeShellOpenHandler(std::function<void(const QString&)> handler)
{
    g_openApplicationHandler = std::move(handler);
}

void openNativeShellApplication(const QString& applicationId)
{
    if (g_openApplicationHandler) g_openApplicationHandler(applicationId);
}

QWidget* createNativeShellPanel(const QString& applicationId, QWidget* parent)
{
    if (applicationId == "abriganza") return makeFileExplorer(parent);
    if (applicationId == "desktop" || applicationId == "mora-boost") return makeTaskManager(parent);
    if (applicationId == "updates") return makeSnapshots(parent);
    if (applicationId == "security" || applicationId == "seu-beu") return makePrivacy(parent);
    if (applicationId == "mora-ai" || applicationId == "ai-copilot") return makeTerminal(parent, true);
    if (applicationId == "terminal") return makeTerminal(parent, false);
    if (applicationId == "clipboard-vault") return makeClipboard(parent);
    if (applicationId == "notifications") return makeNotifications(parent);
    if (applicationId == "workspace" || applicationId == "gamepad-profiles") return makeSettings(parent, applicationId);
    if (applicationId == "exedotexe") return makePeInspector(parent, true);
    if (applicationId == "runtime") return makePeInspector(parent, false);
    if (applicationId == "games-hub" || applicationId == "gamecharager" || applicationId == "illidia" || applicationId == "game-hud") return makeGameHub(parent);
    if (applicationId == "audio-matrix" || applicationId == "concrete-thump") return makeAudioMatrix(parent);
    if (applicationId == "spatial-tiler") return makeWindowTiler(parent);
    if (applicationId == "quick-macros") return makeMacros(parent);

    auto* fallback = new QWidget(parent);
    auto* layout = new QVBoxLayout(fallback);
    layout->addWidget(new QLabel("Для этой панели нет подключённой функции."));
    return fallback;
}