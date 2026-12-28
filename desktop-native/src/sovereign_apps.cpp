#include "sovereign_apps.hpp"

#include "chrono_vault.hpp"
#include "native_hardware.hpp"
#include "native_hardware_panels.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSet>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QUrl>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>

#include <algorithm>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace {

constexpr qint64 kMaximumEditorBytes = 4 * 1024 * 1024;
constexpr qint64 kMaximumManifestBytes = 16 * 1024 * 1024;
constexpr quint64 kMaximumSealBytes = 2ULL * 1024ULL * 1024ULL * 1024ULL;
constexpr quint64 kMaximumSealFiles = 10000ULL;
constexpr qint64 kMaximumDriverPayloadBytes = 256 * 1024 * 1024;

QDialog *makeWindow(const QString &title, const QString &subtitle,
                    QWidget *parent, QVBoxLayout **outLayout)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(title);
    dialog->resize(920, 660);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog{background:#090909;color:#fff;}"
        "QLabel{color:#fff;}"
        "QLabel#sovereignEyebrow{color:#FFD600;font-weight:800;letter-spacing:2px;}"
        "QLabel#sovereignMuted{color:#B8B8B8;}"
        "QPushButton{background:#191919;color:#fff;border:1px solid #505050;"
        "padding:9px 14px;min-height:32px;font-weight:700;}"
        "QPushButton:hover{border-color:#FFD600;background:#242424;}"
        "QPushButton:disabled{color:#777;border-color:#303030;}"
        "QLineEdit,QComboBox,QPlainTextEdit,QTextEdit,QTableWidget{"
        "background:#101010;color:#fff;border:1px solid #444;padding:7px;}"
        "QLineEdit:focus,QComboBox:focus,QPlainTextEdit:focus,QTextEdit:focus{border:1px solid #FFD600;}"
        "QHeaderView::section{background:#1A1A1A;color:#FFD600;padding:7px;border:0;}"
        "QTableWidget{gridline-color:#303030;selection-background-color:#34300E;}"
        "QScrollBar:vertical{background:#111;width:10px;}"
        "QScrollBar::handle:vertical{background:#555;min-height:24px;}"
    ));

    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(22, 20, 22, 18);
    layout->setSpacing(12);

    auto *eyebrow = new QLabel(QStringLiteral("DAK / SOVEREIGN EDITION 2027"), dialog);
    eyebrow->setObjectName(QStringLiteral("sovereignEyebrow"));
    layout->addWidget(eyebrow);

    auto *heading = new QLabel(title, dialog);
    QFont headingFont = heading->font();
    headingFont.setPointSize(21);
    headingFont.setWeight(QFont::DemiBold);
    heading->setFont(headingFont);
    layout->addWidget(heading);

    auto *detail = new QLabel(subtitle, dialog);
    detail->setObjectName(QStringLiteral("sovereignMuted"));
    detail->setWordWrap(true);
    layout->addWidget(detail);

    auto *rule = new QFrame(dialog);
    rule->setFrameShape(QFrame::HLine);
    rule->setStyleSheet(QStringLiteral("color:#414141;"));
    layout->addWidget(rule);

    *outLayout = layout;
    return dialog;
}

QLabel *addStatus(QVBoxLayout *layout, const QString &message, QWidget *parent)
{
    auto *label = new QLabel(message, parent);
    label->setObjectName(QStringLiteral("sovereignMuted"));
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(label);
    return label;
}

QTableWidget *makeTable(QWidget *parent, const QStringList &headers)
{
    auto *table = new QTableWidget(parent);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setAlternatingRowColors(false);
    return table;
}

void showMessage(QWidget *parent, const QString &title, const QString &message)
{
    QMessageBox::information(parent, title, message);
}

bool readSha256(const QString &path, QByteArray *digest, quint64 maximumBytes,
                QString *error)
{
    if (digest == nullptr) {
        if (error) *error = QStringLiteral("Missing digest output.");
        return false;
    }

    const QFileInfo before(path);
    if (!before.exists() || !before.isFile() || before.isSymLink()
        || before.size() < 0 || static_cast<quint64>(before.size()) > maximumBytes) {
        if (error) *error = QStringLiteral("The selected path must be a bounded regular non-symlink file.");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        const QByteArray block = file.read(1024 * 1024);
        if (block.isEmpty()) {
            if (file.error() != QFileDevice::NoError) {
                if (error) *error = file.errorString();
                return false;
            }
            break;
        }
        hash.addData(block);
    }

    const QFileInfo after(path);
    if (file.error() != QFileDevice::NoError || after.isSymLink()
        || !after.isFile() || after.size() != before.size()
        || after.lastModified() != before.lastModified()) {
        if (error) *error = QStringLiteral("The file changed or became unavailable while it was being hashed.");
        return false;
    }

    *digest = hash.result().toHex();
    return true;
}

bool safeRelativePath(const QString &path)
{
    if (path.isEmpty() || path.startsWith(QLatin1Char('/'))
        || path.startsWith(QLatin1Char('\\')) || path.contains(QLatin1Char('\\'))
        || path.contains(QLatin1Char(':')) || path.contains(QChar::Null)) {
        return false;
    }
    const QStringList parts = path.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    if (parts.isEmpty()) return false;
    for (const QString &part : parts) {
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral(".."))
            return false;
    }
    return true;
}

bool isInsideDirectory(const QString &root, const QString &candidate)
{
    const QString canonicalRoot = QFileInfo(root).canonicalFilePath();
    const QString canonicalCandidate = QFileInfo(candidate).canonicalFilePath();
    if (canonicalRoot.isEmpty() || canonicalCandidate.isEmpty()) return false;
    const QString relative = QDir::fromNativeSeparators(
        QDir(canonicalRoot).relativeFilePath(canonicalCandidate));
    return relative == QStringLiteral(".")
        || (relative != QStringLiteral("..")
            && !relative.startsWith(QStringLiteral("../"))
            && !QDir::isAbsolutePath(relative));
}

bool writeAtomically(const QString &path, const QByteArray &data, QString *error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    if (file.write(data) != data.size()) {
        if (error) *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

void showSovereignMonitor(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Sovereign Monitor"),
        QStringLiteral("Аппаратные показатели через существующий DAK host provider. Неизвестные сенсоры не подменяются расчётными значениями."),
        parent, &layout);
    QWidget *panel = createNativeHardwarePanel(QStringLiteral("hardware-monitor"), dialog);
    if (panel == nullptr) {
        addStatus(layout, QStringLiteral("Аппаратный provider недоступен в этой сборке."), dialog);
    } else {
        layout->addWidget(panel, 1);
    }
    addStatus(layout, QStringLiteral("Границы: host telemetry; температура каждого ядра, AVX occupancy и memory latency доступны только при наличии соответствующего provider."), dialog);
    dialog->show();
}

void showNoiStudio(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Noi Studio"),
        QStringLiteral("Локальная медиатека, техническая инспекция и передача выбранного файла системному проигрывателю."),
        parent, &layout);

    auto *controls = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("Добавить медиафайлы"), dialog);
    auto *open = new QPushButton(QStringLiteral("Открыть выбранное"), dialog);
    controls->addWidget(add);
    controls->addWidget(open);
    controls->addStretch(1);
    layout->addLayout(controls);

    auto *table = makeTable(dialog, {
        QStringLiteral("Файл"), QStringLiteral("Формат"), QStringLiteral("Размер"), QStringLiteral("Изменён")
    });
    layout->addWidget(table, 1);
    addStatus(layout, QStringLiteral("Noi Studio не копирует оригиналы и не обещает собственный HDR/4K decoder или NVDEC zero-copy. Кодеки, color space и stream telemetry пока не подключены к медиа-provider."), dialog);

    QObject::connect(add, &QPushButton::clicked, dialog, [dialog, table] {
        const QStringList paths = QFileDialog::getOpenFileNames(
            dialog, QStringLiteral("Выберите локальные медиафайлы"), QDir::homePath(),
            QStringLiteral("Медиафайлы (*.mp4 *.mkv *.mov *.webm *.avi *.mp3 *.wav *.flac *.ogg);;Все файлы (*)"));
        for (const QString &path : paths) {
            const QFileInfo info(path);
            if (!info.isFile() || info.isSymLink()) continue;
            const int row = table->rowCount();
            table->insertRow(row);
            auto *name = new QTableWidgetItem(info.fileName());
            name->setData(Qt::UserRole, info.canonicalFilePath());
            table->setItem(row, 0, name);
            table->setItem(row, 1, new QTableWidgetItem(info.suffix().toUpper()));
            table->setItem(row, 2, new QTableWidgetItem(
                QStringLiteral("%1 MiB").arg(static_cast<double>(info.size()) / (1024.0 * 1024.0), 0, 'f', 2)));
            table->setItem(row, 3, new QTableWidgetItem(info.lastModified().toString(Qt::ISODate)));
        }
    });
    QObject::connect(open, &QPushButton::clicked, dialog, [dialog, table] {
        const int row = table->currentRow();
        if (row < 0 || table->item(row, 0) == nullptr) {
            showMessage(dialog, QStringLiteral("Noi Studio"), QStringLiteral("Сначала выберите медиафайл."));
            return;
        }
        const QString path = table->item(row, 0)->data(Qt::UserRole).toString();
        const QFileInfo info(path);
        if (!info.isFile() || info.isSymLink()) {
            showMessage(dialog, QStringLiteral("Noi Studio"), QStringLiteral("Файл больше недоступен или не прошёл проверку."));
            return;
        }
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(info.canonicalFilePath()))) {
            showMessage(dialog, QStringLiteral("Noi Studio"), QStringLiteral("Системный проигрыватель не смог открыть выбранный файл."));
        }
    });
    dialog->show();
}

void showManifestKeeper(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Manifest Keeper"),
        QStringLiteral("Создание и проверка локального SHA-256 manifest для выбранного дерева файлов."),
        parent, &layout);

    auto *seal = new QPushButton(QStringLiteral("Создать Seal для папки"), dialog);
    auto *verify = new QPushButton(QStringLiteral("Проверить существующий Seal"), dialog);
    layout->addWidget(seal);
    layout->addWidget(verify);
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setMaximumBlockCount(2000);
    layout->addWidget(output, 1);
    addStatus(layout, QStringLiteral("Seal — контрольный список хешей, а не цифровая подпись. Подмена одновременно каталога и manifest не обнаруживается без доверенного CRI signer/anchor."), dialog);

    QObject::connect(seal, &QPushButton::clicked, dialog, [dialog, output] {
        const QString selected = QFileDialog::getExistingDirectory(
            dialog, QStringLiteral("Корень для проверки целостности"), QDir::homePath());
        if (selected.isEmpty()) return;
        const QFileInfo rootInfo(selected);
        if (!rootInfo.isDir() || rootInfo.isSymLink() || rootInfo.canonicalFilePath().isEmpty()) {
            output->appendPlainText(QStringLiteral("REJECTED · корень должен быть обычной доступной директорией."));
            return;
        }
        const QString root = rootInfo.canonicalFilePath();
        QJsonArray entries;
        quint64 totalBytes = 0u;
        quint64 fileCount = 0u;
        bool failed = false;
        QString failure;

        QDirIterator iterator(root,
            QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot | QDir::NoSymLinks,
            QDirIterator::Subdirectories);
        while (iterator.hasNext()) {
            const QString path = iterator.next();
            const QFileInfo info(path);
            if (!info.isFile() || info.isSymLink()) continue;
            if (fileCount >= kMaximumSealFiles || info.size() < 0) {
                failed = true;
                failure = QStringLiteral("Превышен лимит файлов или обнаружен некорректный размер.");
                break;
            }
            const quint64 size = static_cast<quint64>(info.size());
            if (size > kMaximumSealBytes - totalBytes) {
                failed = true;
                failure = QStringLiteral("Общий объём файлов превышает лимит 2 GiB.");
                break;
            }
            QByteArray digest;
            QString hashError;
            if (!readSha256(path, &digest, kMaximumSealBytes, &hashError)) {
                failed = true;
                failure = QStringLiteral("%1: %2").arg(path, hashError);
                break;
            }
            const QString relative = QDir::fromNativeSeparators(QDir(root).relativeFilePath(path));
            if (!safeRelativePath(relative)) {
                failed = true;
                failure = QStringLiteral("Недопустимый относительный путь в дереве.");
                break;
            }
            entries.append(QJsonObject{
                {QStringLiteral("path"), relative},
                {QStringLiteral("size"), static_cast<double>(size)},
                {QStringLiteral("sha256"), QString::fromLatin1(digest)}
            });
            totalBytes += size;
            ++fileCount;
        }

        if (failed) {
            output->appendPlainText(QStringLiteral("SEAL FAILED · %1").arg(failure));
            return;
        }

        std::vector<QJsonObject> orderedEntries;
        orderedEntries.reserve(static_cast<std::size_t>(entries.size()));
        for (const QJsonValue &value : entries) orderedEntries.push_back(value.toObject());
        std::sort(orderedEntries.begin(), orderedEntries.end(),
            [](const QJsonObject &left, const QJsonObject &right) {
                return left.value(QStringLiteral("path")).toString()
                    < right.value(QStringLiteral("path")).toString();
            });
        QJsonArray sortedEntries;
        for (const QJsonObject &entry : orderedEntries) sortedEntries.append(entry);
        const QJsonObject manifest{
            {QStringLiteral("schema"), QStringLiteral("dak.cri.local-seal.v1")},
            {QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {QStringLiteral("root_name"), rootInfo.fileName()},
            {QStringLiteral("file_count"), static_cast<double>(fileCount)},
            {QStringLiteral("total_bytes"), static_cast<double>(totalBytes)},
            {QStringLiteral("files"), sortedEntries}
        };
        const QString destination = QFileDialog::getSaveFileName(
            dialog, QStringLiteral("Сохранить manifest"), QDir::home().filePath(QStringLiteral("DAK-seal.json")),
            QStringLiteral("DAK seal (*.json)"));
        if (destination.isEmpty()) return;
        const QByteArray bytes = QJsonDocument(manifest).toJson(QJsonDocument::Indented);
        QString writeError;
        if (!writeAtomically(destination, bytes, &writeError)) {
            output->appendPlainText(QStringLiteral("WRITE FAILED · %1").arg(writeError));
            return;
        }
        output->appendPlainText(QStringLiteral("SEALED · %1 files · %2 bytes\n%3")
            .arg(fileCount).arg(totalBytes).arg(QFileInfo(destination).absoluteFilePath()));
    });

    QObject::connect(verify, &QPushButton::clicked, dialog, [dialog, output] {
        const QString manifestPath = QFileDialog::getOpenFileName(
            dialog, QStringLiteral("Открыть manifest"), QDir::homePath(),
            QStringLiteral("DAK seal (*.json);;JSON (*.json)"));
        if (manifestPath.isEmpty()) return;
        const QFileInfo manifestInfo(manifestPath);
        if (!manifestInfo.isFile() || manifestInfo.isSymLink()
            || manifestInfo.size() < 0 || manifestInfo.size() > kMaximumManifestBytes) {
            output->appendPlainText(QStringLiteral("VERIFY REJECTED · manifest отсутствует, является ссылкой или слишком велик."));
            return;
        }
        QFile manifestFile(manifestPath);
        if (!manifestFile.open(QIODevice::ReadOnly)) {
            output->appendPlainText(QStringLiteral("VERIFY FAILED · %1").arg(manifestFile.errorString()));
            return;
        }
        const QJsonDocument document = QJsonDocument::fromJson(manifestFile.readAll());
        if (!document.isObject() || document.object().value(QStringLiteral("schema")).toString()
            != QStringLiteral("dak.cri.local-seal.v1")) {
            output->appendPlainText(QStringLiteral("VERIFY REJECTED · неподдерживаемая схема manifest."));
            return;
        }
        const QJsonArray entries = document.object().value(QStringLiteral("files")).toArray();
        if (entries.size() > static_cast<qsizetype>(kMaximumSealFiles)) {
            output->appendPlainText(QStringLiteral("VERIFY REJECTED · слишком много записей."));
            return;
        }
        const QString rootChoice = QFileDialog::getExistingDirectory(
            dialog, QStringLiteral("Выберите корень для проверки"), QDir::homePath());
        if (rootChoice.isEmpty()) return;
        const QFileInfo rootInfo(rootChoice);
        if (!rootInfo.isDir() || rootInfo.isSymLink()) {
            output->appendPlainText(QStringLiteral("VERIFY REJECTED · недопустимый корень."));
            return;
        }
        const QString root = rootInfo.canonicalFilePath();
        QSet<QString> seen;
        quint64 verified = 0u;
        quint64 mismatched = 0u;
        quint64 totalVerifiedBytes = 0u;
        for (const QJsonValue &value : entries) {
            if (!value.isObject()) {
                ++mismatched;
                continue;
            }
            const QJsonObject entry = value.toObject();
            const QString relative = entry.value(QStringLiteral("path")).toString();
            const QString expected = entry.value(QStringLiteral("sha256")).toString();
            if (!safeRelativePath(relative) || seen.contains(relative)
                || !QRegularExpression(QStringLiteral("^[0-9a-f]{64}$")).match(expected).hasMatch()) {
                ++mismatched;
                continue;
            }
            seen.insert(relative);
            const QString candidate = QDir(root).filePath(relative);
            const QFileInfo candidateInfo(candidate);
            if (!candidateInfo.isFile() || candidateInfo.isSymLink()
                || !isInsideDirectory(root, candidate) || candidateInfo.size() < 0
                || static_cast<quint64>(candidateInfo.size()) > kMaximumSealBytes - totalVerifiedBytes) {
                ++mismatched;
                continue;
            }
            QByteArray actual;
            QString hashError;
            if (!readSha256(candidate, &actual, kMaximumSealBytes, &hashError)
                || actual != expected.toLatin1()
                || candidateInfo.size() < 0
                || static_cast<double>(candidateInfo.size()) != entry.value(QStringLiteral("size")).toDouble(-1.0)) {
                ++mismatched;
                continue;
            }
            totalVerifiedBytes += static_cast<quint64>(candidateInfo.size());
            ++verified;
        }
        output->appendPlainText(QStringLiteral("VERIFY COMPLETE · verified=%1 · mismatched/missing=%2")
            .arg(verified).arg(mismatched));
        if (mismatched == 0u && verified == static_cast<quint64>(entries.size())) {
            output->appendPlainText(QStringLiteral("RESULT · all manifest entries match; unlisted files are not evaluated."));
        }
    });
    dialog->show();
}

void showEpochSwitcher(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Epoch Switcher"),
        QStringLiteral("Chrono Vault: снимки и восстановление отдельных файлов с проверкой хеша и автоматическим recovery snapshot."),
        parent, &layout);

    auto *targetRow = new QHBoxLayout;
    auto *target = new QLineEdit(dialog);
    target->setReadOnly(true);
    target->setPlaceholderText(QStringLiteral("Выберите обычный файл…"));
    auto *choose = new QPushButton(QStringLiteral("Выбрать файл"), dialog);
    targetRow->addWidget(target, 1);
    targetRow->addWidget(choose);
    layout->addLayout(targetRow);

    auto *controls = new QHBoxLayout;
    auto *create = new QPushButton(QStringLiteral("Создать snapshot"), dialog);
    auto *restore = new QPushButton(QStringLiteral("Восстановить"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Удалить snapshot"), dialog);
    controls->addWidget(create);
    controls->addWidget(restore);
    controls->addWidget(remove);
    controls->addStretch(1);
    layout->addLayout(controls);

    auto *table = makeTable(dialog, {
        QStringLiteral("Имя"), QStringLiteral("Размер"), QStringLiteral("Создан"), QStringLiteral("SHA-256")
    });
    layout->addWidget(table, 1);
    auto *status = addStatus(layout, QStringLiteral("Операции ограничены файлами, выбранными пользователем. Это не снимок тома, системный откат или переключаемая версия всей ОС."), dialog);

    auto selectedPath = std::make_shared<QString>();
    auto refresh = [table, status] {
        table->setRowCount(0);
        QString error;
        const auto snapshots = ChronoVault::list(&error);
        if (!error.isEmpty()) {
            status->setText(QStringLiteral("CHRONO VAULT · %1").arg(error));
            return;
        }
        for (const auto &snapshot : snapshots) {
            const int row = table->rowCount();
            table->insertRow(row);
            auto *name = new QTableWidgetItem(snapshot.displayName);
            name->setData(Qt::UserRole, snapshot.id);
            table->setItem(row, 0, name);
            table->setItem(row, 1, new QTableWidgetItem(QString::number(snapshot.sizeBytes)));
            table->setItem(row, 2, new QTableWidgetItem(
                QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(snapshot.timestampMs)).toString(Qt::ISODate)));
            table->setItem(row, 3, new QTableWidgetItem(snapshot.sha256.left(16) + QStringLiteral("…")));
        }
        status->setText(QStringLiteral("%1 файловых snapshot в локальном хранилище.")
            .arg(snapshots.size()));
    };
    QObject::connect(choose, &QPushButton::clicked, dialog, [dialog, target, selectedPath] {
        const QString path = QFileDialog::getOpenFileName(dialog, QStringLiteral("Выберите файл"), QDir::homePath());
        if (path.isEmpty()) return;
        const QFileInfo info(path);
        if (!info.isFile() || info.isSymLink() || info.canonicalFilePath().isEmpty()) {
            showMessage(dialog, QStringLiteral("Epoch Switcher"), QStringLiteral("Разрешены только обычные файлы без symlink."));
            return;
        }
        *selectedPath = info.canonicalFilePath();
        target->setText(*selectedPath);
    });
    QObject::connect(create, &QPushButton::clicked, dialog, [dialog, selectedPath, refresh, status] {
        if (selectedPath->isEmpty()) {
            status->setText(QStringLiteral("Сначала выберите файл."));
            return;
        }
        ChronoVault::Snapshot snapshot;
        QString error;
        if (!ChronoVault::create(*selectedPath, &snapshot, &error)) {
            status->setText(QStringLiteral("SNAPSHOT FAILED · %1").arg(error));
            return;
        }
        status->setText(QStringLiteral("SNAPSHOT CREATED · %1").arg(snapshot.displayName));
        refresh();
    });
    QObject::connect(restore, &QPushButton::clicked, dialog, [dialog, table, selectedPath, refresh, status] {
        const int row = table->currentRow();
        if (row < 0 || table->item(row, 0) == nullptr) {
            status->setText(QStringLiteral("Выберите snapshot."));
            return;
        }
        const QString id = table->item(row, 0)->data(Qt::UserRole).toString();
        const auto answer = QMessageBox::warning(dialog, QStringLiteral("Подтверждение восстановления"),
            QStringLiteral("Текущий файл будет заменён после проверки snapshot. Перед записью Chrono Vault создаст recovery snapshot. Продолжить?"),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes) return;
        QString destination = *selectedPath;
        if (destination.isEmpty()) {
            destination = QFileDialog::getOpenFileName(dialog, QStringLiteral("Выберите исходный файл"), QDir::homePath());
        }
        if (destination.isEmpty()) return;
        QString recoveryId;
        QString error;
        if (!ChronoVault::restore(id, destination, &recoveryId, &error)) {
            status->setText(QStringLiteral("RESTORE REFUSED · %1").arg(error));
            return;
        }
        status->setText(QStringLiteral("RESTORED · recovery snapshot %1").arg(recoveryId));
        refresh();
    });
    QObject::connect(remove, &QPushButton::clicked, dialog, [dialog, table, refresh, status] {
        const int row = table->currentRow();
        if (row < 0 || table->item(row, 0) == nullptr) return;
        const QString id = table->item(row, 0)->data(Qt::UserRole).toString();
        if (QMessageBox::question(dialog, QStringLiteral("Удалить snapshot"),
            QStringLiteral("Удалить выбранный файловый snapshot?"),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
        QString error;
        if (!ChronoVault::remove(id, &error)) {
            status->setText(QStringLiteral("REMOVE FAILED · %1").arg(error));
        } else {
            status->setText(QStringLiteral("Snapshot удалён."));
            refresh();
        }
    });
    refresh();
    dialog->show();
}

void showPowerArchitect(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Power Architect"),
        QStringLiteral("Профили задач DAK: Idle, DSP и Render. На этом этапе сохраняются пользовательские предпочтения, а не аппаратные параметры."),
        parent, &layout);

    auto *form = new QFormLayout;
    auto *workload = new QComboBox(dialog);
    workload->addItems({QStringLiteral("Idle"), QStringLiteral("DSP"), QStringLiteral("Render")});
    auto *policy = new QComboBox(dialog);
    policy->addItems({QStringLiteral("Efficiency"), QStringLiteral("Balanced"), QStringLiteral("Throughput")});
    auto *background = new QComboBox(dialog);
    background->addItems({QStringLiteral("Quiet"), QStringLiteral("Normal"), QStringLiteral("Responsive")});
    form->addRow(QStringLiteral("Workload"), workload);
    form->addRow(QStringLiteral("Scheduling preference"), policy);
    form->addRow(QStringLiteral("Background activity"), background);
    layout->addLayout(form);

    auto *save = new QPushButton(QStringLiteral("Сохранить профиль"), dialog);
    layout->addWidget(save);
    auto *status = addStatus(layout, QStringLiteral("Нет прямого управления voltage/frequency, CPU governor или GPU power limit. Такие операции появятся только после отдельного подписанного provider с capability и подтверждением пользователя."), dialog);
    auto *saved = new QPlainTextEdit(dialog);
    saved->setReadOnly(true);
    layout->addWidget(saved, 1);

    auto *settings = new QSettings(QStringLiteral("DAK"), QStringLiteral("SovereignEdition"), dialog);
    const QString key = QStringLiteral("powerArchitect/profiles");
    const QJsonDocument existing = QJsonDocument::fromJson(settings->value(key).toByteArray());
    if (existing.isObject()) saved->setPlainText(QString::fromUtf8(existing.toJson(QJsonDocument::Indented)));

    QObject::connect(save, &QPushButton::clicked, dialog, [=] {
        QJsonObject profiles;
        const QJsonDocument old = QJsonDocument::fromJson(settings->value(key).toByteArray());
        if (old.isObject()) profiles = old.object();
        profiles.insert(workload->currentText(), QJsonObject{
            {QStringLiteral("policy"), policy->currentText()},
            {QStringLiteral("background"), background->currentText()},
            {QStringLiteral("updated_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {QStringLiteral("authority"), QStringLiteral("user-preference-only")}
        });
        const QByteArray bytes = QJsonDocument(profiles).toJson(QJsonDocument::Indented);
        settings->setValue(key, bytes);
        settings->sync();
        if (settings->status() != QSettings::NoError) {
            status->setText(QStringLiteral("Не удалось сохранить профиль в пользовательском хранилище."));
            return;
        }
        saved->setPlainText(QString::fromUtf8(bytes));
        status->setText(QStringLiteral("Профиль %1 сохранён локально. Hardware governor не изменён.")
            .arg(workload->currentText()));
    });
    dialog->show();
}

void showShieldCommander(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Shield Commander"),
        QStringLiteral("Локальный реестр пользовательских trust pacts для приложений и локальных моделей."),
        parent, &layout);

    auto *form = new QFormLayout;
    auto *identity = new QLineEdit(dialog);
    identity->setMaxLength(96);
    identity->setPlaceholderText(QStringLiteral("model.id или application.id"));
    auto *scope = new QComboBox(dialog);
    scope->addItems({
        QStringLiteral("local-inference"),
        QStringLiteral("external-provider"),
        QStringLiteral("read-model-files"),
        QStringLiteral("write-results")
    });
    form->addRow(QStringLiteral("Identity"), identity);
    form->addRow(QStringLiteral("Permission scope"), scope);
    layout->addLayout(form);

    auto *controls = new QHBoxLayout;
    auto *grant = new QPushButton(QStringLiteral("Добавить pact"), dialog);
    auto *revoke = new QPushButton(QStringLiteral("Удалить выбранный"), dialog);
    controls->addWidget(grant);
    controls->addWidget(revoke);
    controls->addStretch(1);
    layout->addLayout(controls);

    auto *table = makeTable(dialog, {QStringLiteral("Identity"), QStringLiteral("Scope"), QStringLiteral("State")});
    layout->addWidget(table, 1);
    auto *status = addStatus(layout, QStringLiteral("Это локальные декларации предпочтений. NSS не подключён к runtime enforcement, поэтому pact не блокирует реальные NPU/GPU вызовы и не является firewall."), dialog);

    auto *settings = new QSettings(QStringLiteral("DAK"), QStringLiteral("SovereignEdition"), dialog);
    const QString storageKey = QStringLiteral("shieldCommander/pacts");
    auto readPacts = [settings, storageKey]() {
        return settings->value(storageKey).toStringList();
    };
    auto refresh = [table, readPacts] {
        table->setRowCount(0);
        for (const QString &record : readPacts()) {
            const QStringList parts = record.split(QLatin1Char('|'));
            if (parts.size() != 2) continue;
            const int row = table->rowCount();
            table->insertRow(row);
            auto *id = new QTableWidgetItem(parts.at(0));
            id->setData(Qt::UserRole, record);
            table->setItem(row, 0, id);
            table->setItem(row, 1, new QTableWidgetItem(parts.at(1)));
            table->setItem(row, 2, new QTableWidgetItem(QStringLiteral("LOCAL PREFERENCE")));
        }
    };
    QObject::connect(grant, &QPushButton::clicked, dialog, [=] {
        const QString id = identity->text().trimmed();
        static const QRegularExpression validId(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._:-]{0,95}$"));
        if (!validId.match(id).hasMatch()) {
            status->setText(QStringLiteral("Введите допустимый идентификатор приложения или модели."));
            return;
        }
        QStringList pacts = settings->value(storageKey).toStringList();
        const QString record = id + QLatin1Char('|') + scope->currentText();
        if (!pacts.contains(record)) pacts.append(record);
        settings->setValue(storageKey, pacts);
        settings->sync();
        if (settings->status() != QSettings::NoError) {
            status->setText(QStringLiteral("Ошибка записи локальных pact."));
            return;
        }
        identity->clear();
        refresh();
        status->setText(QStringLiteral("Локальный pact сохранён. NSS enforcement не активирован."));
    });
    QObject::connect(revoke, &QPushButton::clicked, dialog, [=] {
        const int row = table->currentRow();
        if (row < 0 || table->item(row, 0) == nullptr) return;
        QStringList pacts = settings->value(storageKey).toStringList();
        pacts.removeAll(table->item(row, 0)->data(Qt::UserRole).toString());
        settings->setValue(storageKey, pacts);
        settings->sync();
        refresh();
        status->setText(QStringLiteral("Локальный pact удалён."));
    });
    refresh();
    dialog->show();
}

void showDriverForge(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Driver Forge"),
        QStringLiteral("Создание ограниченного .udrv JSON descriptor для последующей проверяемой сборки."),
        parent, &layout);

    auto *payload = new QLineEdit(dialog);
    payload->setReadOnly(true);
    payload->setPlaceholderText(QStringLiteral("Файл payload драйвера…"));
    auto *browse = new QPushButton(QStringLiteral("Выбрать payload"), dialog);
    auto *id = new QLineEdit(dialog);
    id->setMaxLength(64);
    id->setPlaceholderText(QStringLiteral("vendor.device.driver"));
    auto *abi = new QComboBox(dialog);
    abi->addItems({QStringLiteral("DABI64-v1")});
    auto *architecture = new QComboBox(dialog);
    architecture->addItems({QStringLiteral("x86_64"), QStringLiteral("any")});
    auto *bus = new QComboBox(dialog);
    bus->addItems({QStringLiteral("pci"), QStringLiteral("usb"), QStringLiteral("i2c"), QStringLiteral("virtual"), QStringLiteral("any")});
    auto *role = new QComboBox(dialog);
    role->addItems({QStringLiteral("device"), QStringLiteral("bus"), QStringLiteral("protocol"), QStringLiteral("feature")});

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("Payload"), payload);
    form->addRow(QStringLiteral("Driver ID"), id);
    form->addRow(QStringLiteral("ABI"), abi);
    form->addRow(QStringLiteral("Architecture"), architecture);
    form->addRow(QStringLiteral("Bus"), bus);
    form->addRow(QStringLiteral("Role"), role);
    layout->addWidget(browse);
    layout->addLayout(form);

    auto *build = new QPushButton(QStringLiteral("Создать unsigned .udrv.json"), dialog);
    layout->addWidget(build);
    auto *status = addStatus(layout, QStringLiteral("Forge не подписывает, не устанавливает и не загружает драйвер. Kernel Driver Fabric сейчас валидирует metadata admission; криптографическая подпись и запуск требуют отдельного trust/lifecycle provider."), dialog);

    auto selectedPath = std::make_shared<QString>();
    QObject::connect(browse, &QPushButton::clicked, dialog, [dialog, payload, selectedPath] {
        const QString path = QFileDialog::getOpenFileName(dialog, QStringLiteral("Выберите payload драйвера"), QDir::homePath());
        if (path.isEmpty()) return;
        const QFileInfo info(path);
        if (!info.isFile() || info.isSymLink() || info.size() < 0 || info.size() > kMaximumDriverPayloadBytes) {
            showMessage(dialog, QStringLiteral("Driver Forge"), QStringLiteral("Payload должен быть обычным файлом не более 256 MiB."));
            return;
        }
        *selectedPath = info.canonicalFilePath();
        payload->setText(*selectedPath);
    });
    QObject::connect(build, &QPushButton::clicked, dialog, [=] {
        static const QRegularExpression validId(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$"));
        if (!validId.match(id->text().trimmed()).hasMatch() || selectedPath->isEmpty()) {
            status->setText(QStringLiteral("Нужны допустимый Driver ID и выбранный payload."));
            return;
        }
        QByteArray digest;
        QString error;
        if (!readSha256(*selectedPath, &digest, static_cast<quint64>(kMaximumDriverPayloadBytes), &error)) {
            status->setText(QStringLiteral("PAYLOAD REJECTED · %1").arg(error));
            return;
        }
        const QFileInfo info(*selectedPath);
        const QJsonObject descriptor{
            {QStringLiteral("schema"), QStringLiteral("dak.udrv.descriptor.v1")},
            {QStringLiteral("id"), id->text().trimmed()},
            {QStringLiteral("abi"), abi->currentText()},
            {QStringLiteral("architecture"), architecture->currentText()},
            {QStringLiteral("bus"), bus->currentText()},
            {QStringLiteral("role"), role->currentText()},
            {QStringLiteral("payload"), QJsonObject{
                {QStringLiteral("file_name"), info.fileName()},
                {QStringLiteral("size_bytes"), static_cast<double>(info.size())},
                {QStringLiteral("sha256"), QString::fromLatin1(digest)}
            }},
            {QStringLiteral("trust"), QJsonObject{
                {QStringLiteral("state"), QStringLiteral("unsigned")},
                {QStringLiteral("signature"), QJsonValue::Null}
            }},
            {QStringLiteral("activation"), QStringLiteral("disabled")}
        };
        const QString destination = QFileDialog::getSaveFileName(
            dialog, QStringLiteral("Сохранить descriptor"), id->text().trimmed() + QStringLiteral(".udrv.json"),
            QStringLiteral("DAK driver descriptor (*.udrv.json)"));
        if (destination.isEmpty()) return;
        if (!writeAtomically(destination, QJsonDocument(descriptor).toJson(QJsonDocument::Indented), &error)) {
            status->setText(QStringLiteral("WRITE FAILED · %1").arg(error));
            return;
        }
        status->setText(QStringLiteral("DESCRIPTOR CREATED · unsigned · activation disabled · %1")
            .arg(QFileInfo(destination).fileName()));
    });
    dialog->show();
}

void showReaperIde(const QString &repositoryRoot, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Reaper IDE"),
        QStringLiteral("Редактор .rpr с проверкой синтаксиса и типов через локальный Reaper reference runtime."),
        parent, &layout);

    auto *controls = new QHBoxLayout;
    auto *open = new QPushButton(QStringLiteral("Открыть .rpr"), dialog);
    auto *save = new QPushButton(QStringLiteral("Сохранить"), dialog);
    auto *check = new QPushButton(QStringLiteral("Reaper --check"), dialog);
    controls->addWidget(open);
    controls->addWidget(save);
    controls->addWidget(check);
    controls->addStretch(1);
    layout->addLayout(controls);

    auto *editor = new QPlainTextEdit(dialog);
    editor->setTabStopDistance(32.0);
    editor->setPlaceholderText(QStringLiteral("Откройте Reaper .rpr файл…"));
    layout->addWidget(editor, 1);
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setMaximumHeight(180);
    layout->addWidget(output);

    auto currentPath = std::make_shared<QString>();
    auto saveSource = [dialog, editor, currentPath, output]() -> bool {
        QString path = *currentPath;
        if (path.isEmpty()) {
            path = QFileDialog::getSaveFileName(dialog, QStringLiteral("Сохранить Reaper source"),
                QDir::home().filePath(QStringLiteral("program.rpr")), QStringLiteral("Reaper source (*.rpr)"));
            if (path.isEmpty()) return false;
        }
        const QFileInfo existing(path);
        if (existing.exists() && (existing.isSymLink() || !existing.isFile())) {
            output->setPlainText(QStringLiteral("SAVE REFUSED · destination is not a regular file."));
            return false;
        }
        const QByteArray bytes = editor->toPlainText().toUtf8();
        if (bytes.size() > kMaximumEditorBytes) {
            output->setPlainText(QStringLiteral("SAVE REFUSED · source exceeds 4 MiB."));
            return false;
        }
        QString error;
        if (!writeAtomically(path, bytes, &error)) {
            output->setPlainText(QStringLiteral("SAVE FAILED · %1").arg(error));
            return false;
        }
        *currentPath = QFileInfo(path).absoluteFilePath();
        output->setPlainText(QStringLiteral("Saved · %1").arg(*currentPath));
        return true;
    };

    QObject::connect(open, &QPushButton::clicked, dialog, [dialog, editor, currentPath, output] {
        const QString path = QFileDialog::getOpenFileName(
            dialog, QStringLiteral("Открыть Reaper source"), QDir::homePath(),
            QStringLiteral("Reaper source (*.rpr);;Все файлы (*)"));
        if (path.isEmpty()) return;
        const QFileInfo info(path);
        if (!info.isFile() || info.isSymLink() || info.size() < 0 || info.size() > kMaximumEditorBytes) {
            output->setPlainText(QStringLiteral("OPEN REFUSED · expected a regular .rpr file up to 4 MiB."));
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            output->setPlainText(QStringLiteral("OPEN FAILED · %1").arg(file.errorString()));
            return;
        }
        editor->setPlainText(QString::fromUtf8(file.readAll()));
        *currentPath = info.canonicalFilePath();
        output->setPlainText(QStringLiteral("Opened · %1").arg(*currentPath));
    });
    QObject::connect(save, &QPushButton::clicked, dialog, [saveSource] { saveSource(); });

    auto *process = new QProcess(dialog);
    process->setProcessChannelMode(QProcess::SeparateChannels);
    QObject::connect(process, &QProcess::readyReadStandardOutput, dialog, [process, output] {
        output->appendPlainText(QString::fromUtf8(process->readAllStandardOutput()));
    });
    QObject::connect(process, &QProcess::readyReadStandardError, dialog, [process, output] {
        output->appendPlainText(QString::fromUtf8(process->readAllStandardError()));
    });
    QObject::connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
        dialog, [check, output](int exitCode, QProcess::ExitStatus exitStatus) {
            check->setEnabled(true);
            const QString state = exitStatus == QProcess::NormalExit && exitCode == 0
                ? QStringLiteral("CHECK PASSED")
                : QStringLiteral("CHECK FAILED");
            output->appendPlainText(QStringLiteral("%1 · exit=%2").arg(state).arg(exitCode));
        });
    QObject::connect(process, &QProcess::errorOccurred, dialog,
        [process, check, output](QProcess::ProcessError) {
            if (process->state() == QProcess::NotRunning) check->setEnabled(true);
            output->appendPlainText(QStringLiteral("PROCESS ERROR · %1").arg(process->errorString()));
        });

    QObject::connect(check, &QPushButton::clicked, dialog,
        [output, process, saveSource, repositoryRoot, check, currentPath] {
            if (process->state() != QProcess::NotRunning || !saveSource()) return;
            const QString projectRoot = QDir(repositoryRoot).filePath(QStringLiteral("projects/reaper"));
            if (!QFileInfo(QDir(projectRoot).filePath(QStringLiteral("reaper/__main__.py"))).isFile()) {
                output->setPlainText(QStringLiteral("REAPER UNAVAILABLE · local reference runtime is missing."));
                return;
            }
#ifdef Q_OS_WIN
            const QString python = QStandardPaths::findExecutable(QStringLiteral("python"));
#else
            QString python = QStandardPaths::findExecutable(QStringLiteral("python3"));
            if (python.isEmpty()) python = QStandardPaths::findExecutable(QStringLiteral("python"));
#endif
            if (python.isEmpty()) {
                output->setPlainText(QStringLiteral("REAPER UNAVAILABLE · Python 3.10+ was not found."));
                return;
            }
            output->clear();
            output->appendPlainText(QStringLiteral("Static parse/type check only · source code will not be executed."));
            check->setEnabled(false);
            process->setWorkingDirectory(projectRoot);
            process->start(python, {
                QStringLiteral("-m"), QStringLiteral("reaper"), QStringLiteral("--check"),
                QFileInfo(*currentPath).absoluteFilePath()
            });
            if (!process->waitForStarted(1500)) {
                check->setEnabled(true);
                output->appendPlainText(QStringLiteral("START FAILED · %1").arg(process->errorString()));
            }
        });
    dialog->show();
}

void showInventoryScout(QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Inventory Scout"),
        QStringLiteral("Read-only инвентаризация устройств через доступный host adapter."),
        parent, &layout);

    auto *refresh = new QPushButton(QStringLiteral("Обновить инвентаризацию"), dialog);
    layout->addWidget(refresh);
    auto *table = makeTable(dialog, {
        QStringLiteral("Устройство"), QStringLiteral("Класс"), QStringLiteral("Производитель"),
        QStringLiteral("Служба"), QStringLiteral("Версия"), QStringLiteral("Состояние")
    });
    layout->addWidget(table, 1);
    auto *status = addStatus(layout, QStringLiteral("Покрытие ограничено устройствами, которые возвращает list_manageable_drivers(). Это не полный сканер PCIe/USB/I2C и не цифровой root-of-trust fingerprint."), dialog);

    QObject::connect(refresh, &QPushButton::clicked, dialog, [table, status] {
        table->setRowCount(0);
        const auto devices = dak::hardware::list_manageable_drivers();
        for (const auto &device : devices) {
            const int row = table->rowCount();
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(QString::fromUtf8(device.description.c_str())));
            table->setItem(row, 1, new QTableWidgetItem(QString::fromUtf8(device.device_class.c_str())));
            table->setItem(row, 2, new QTableWidgetItem(QString::fromUtf8(device.manufacturer.c_str())));
            table->setItem(row, 3, new QTableWidgetItem(QString::fromUtf8(device.driver_service.c_str())));
            table->setItem(row, 4, new QTableWidgetItem(QString::fromUtf8(device.driver_version.c_str())));
            table->setItem(row, 5, new QTableWidgetItem(device.has_problem
                ? QStringLiteral("PROBLEM") : (device.started ? QStringLiteral("STARTED") : QStringLiteral("STOPPED"))));
        }
        status->setText(QStringLiteral("OBSERVED · %1 supported host device records · read-only.")
            .arg(devices.size()));
        if (devices.empty()) {
            status->setText(QStringLiteral("NO DEVICE RECORDS · host adapter unavailable or no devices in its supported allowlist. No empty scan is reported as a clean machine."));
        }
    });
    refresh->click();
    dialog->show();
}

void showSovereignShell(const QString &repositoryRoot, QWidget *parent);

QString actionForShellCommand(const QString &id)
{
    static const QMap<QString, QString> actions{
        {QStringLiteral("monitor"), QStringLiteral("sovereign-monitor")},
        {QStringLiteral("noi-studio"), QStringLiteral("sovereign-noi-studio")},
        {QStringLiteral("manifest-keeper"), QStringLiteral("sovereign-manifest-keeper")},
        {QStringLiteral("epoch-switcher"), QStringLiteral("sovereign-epoch-switcher")},
        {QStringLiteral("power-architect"), QStringLiteral("sovereign-power-architect")},
        {QStringLiteral("shield-commander"), QStringLiteral("sovereign-shield-commander")},
        {QStringLiteral("driver-forge"), QStringLiteral("sovereign-driver-forge")},
        {QStringLiteral("reaper-ide"), QStringLiteral("sovereign-reaper-ide")},
        {QStringLiteral("inventory-scout"), QStringLiteral("sovereign-inventory-scout")},
        {QStringLiteral("shell"), QStringLiteral("sovereign-shell-of-sovereignty")}
    };
    return actions.value(id);
}

void showSovereignShell(const QString &repositoryRoot, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeWindow(
        QStringLiteral("Shell of Sovereignty"),
        QStringLiteral("Локальная командная палитра с фиксированным набором команд. Произвольный shell и выполнение введённых строк запрещены."),
        parent, &layout);

    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setMaximumBlockCount(1000);
    output->appendPlainText(QStringLiteral("DAK Sovereign Shell · type help"));
    layout->addWidget(output, 1);

    auto *row = new QHBoxLayout;
    auto *command = new QLineEdit(dialog);
    command->setPlaceholderText(QStringLiteral("help | status | apps | open <app-id> | clear"));
    auto *run = new QPushButton(QStringLiteral("Выполнить"), dialog);
    row->addWidget(command, 1);
    row->addWidget(run);
    layout->addLayout(row);

    auto execute = [dialog, output, command, repositoryRoot] {
        const QString raw = command->text().trimmed();
        command->clear();
        if (raw.isEmpty() || raw.size() > 240) {
            output->appendPlainText(QStringLiteral("REJECTED · empty or oversized command."));
            return;
        }
        const QStringList parts = raw.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        const QString op = parts.value(0);
        if (op == QStringLiteral("clear") && parts.size() == 1) {
            output->clear();
            return;
        }
        if (op == QStringLiteral("help") && parts.size() == 1) {
            output->appendPlainText(QStringLiteral("help · status · apps · open <monitor|noi-studio|manifest-keeper|epoch-switcher|power-architect|shield-commander|driver-forge|reaper-ide|inventory-scout> · clear"));
            return;
        }
        if (op == QStringLiteral("status") && parts.size() == 1) {
            output->appendPlainText(QStringLiteral("SHELL=ACTIVE · PRIVILEGED_ACTIONS=CAPABILITY_GATED · HOST_SHELL_EXECUTION=DISABLED"));
            return;
        }
        if (op == QStringLiteral("apps") && parts.size() == 1) {
            output->appendPlainText(QStringLiteral("monitor, noi-studio, manifest-keeper, epoch-switcher, power-architect, shield-commander, driver-forge, reaper-ide, inventory-scout"));
            return;
        }
        if (op == QStringLiteral("open") && parts.size() == 2) {
            const QString action = actionForShellCommand(parts.at(1));
            if (action.isEmpty()) {
                output->appendPlainText(QStringLiteral("REJECTED · unknown application id."));
                return;
            }
            output->appendPlainText(QStringLiteral("OPEN · %1").arg(parts.at(1)));
            SovereignApps::open(action, repositoryRoot, dialog);
            return;
        }
        output->appendPlainText(QStringLiteral("REJECTED · only documented built-in commands are accepted."));
    };
    QObject::connect(run, &QPushButton::clicked, dialog, execute);
    QObject::connect(command, &QLineEdit::returnPressed, dialog, execute);
    dialog->show();
}

} // namespace

void SovereignApps::open(const QString &action, const QString &repositoryRoot, QWidget *parent)
{
    if (action == QStringLiteral("sovereign-monitor")) {
        showSovereignMonitor(parent);
    } else if (action == QStringLiteral("sovereign-noi-studio")) {
        showNoiStudio(parent);
    } else if (action == QStringLiteral("sovereign-manifest-keeper")) {
        showManifestKeeper(parent);
    } else if (action == QStringLiteral("sovereign-epoch-switcher")) {
        showEpochSwitcher(parent);
    } else if (action == QStringLiteral("sovereign-power-architect")) {
        showPowerArchitect(parent);
    } else if (action == QStringLiteral("sovereign-shield-commander")) {
        showShieldCommander(parent);
    } else if (action == QStringLiteral("sovereign-driver-forge")) {
        showDriverForge(parent);
    } else if (action == QStringLiteral("sovereign-reaper-ide")) {
        showReaperIde(repositoryRoot, parent);
    } else if (action == QStringLiteral("sovereign-inventory-scout")) {
        showInventoryScout(parent);
    } else if (action == QStringLiteral("sovereign-shell-of-sovereignty")) {
        showSovereignShell(repositoryRoot, parent);
    } else {
        showMessage(parent, QStringLiteral("DAK Sovereign Suite"),
            QStringLiteral("Неизвестное приложение."));
    }
}
