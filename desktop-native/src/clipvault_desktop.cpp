#include "clipvault_desktop.hpp"

#include "clipvault.h"

#include <QApplication>
#include <QByteArray>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariant>
#include <QVBoxLayout>

#include <memory>

namespace {
QString decode(const char *value, uint32_t length)
{
    return QString::fromUtf8(value, static_cast<int>(length));
}

QString suggestedTitle(const QString &text)
{
    QString result = text.section(QLatin1Char('\n'), 0, 0).trimmed();
    if (result.isEmpty()) result = QStringLiteral("Сохранённый фрагмент");
    while (!result.isEmpty() &&
           result.toUtf8().size() > static_cast<int>(DAK_CLIPVAULT_MAX_TITLE_BYTES)) {
        result.chop(1);
    }
    return result;
}

bool encodeField(const QString &value, uint32_t maximum,
                 QByteArray *encoded, QString *error, const QString &label)
{
    if (encoded == nullptr) {
        if (error) *error = QStringLiteral("Internal encoding error.");
        return false;
    }
    *encoded = value.toUtf8();
    if (encoded->isEmpty() || encoded->size() > static_cast<qsizetype>(maximum)) {
        if (error) *error = QStringLiteral("%1 must contain 1–%2 UTF-8 bytes.").arg(label).arg(maximum);
        return false;
    }
    if (encoded->contains('\0')) {
        if (error) *error = QStringLiteral("%1 contains a null character.").arg(label);
        return false;
    }
    return true;
}

QString storagePath()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty()) return {};
    if (!QDir().mkpath(directory)) return {};
    return QDir(directory).filePath(QStringLiteral("clipvault.v1.json"));
}

bool persistStore(const std::shared_ptr<dak_clipvault_store> &store,
                  const QString &path, QString *error)
{
    QJsonArray items;
    const uint32_t count = dak_clipvault_count(store.get());
    for (uint32_t index = 0u; index < count; ++index) {
        dak_clipvault_entry entry{};
        if (dak_clipvault_get_at(store.get(), index, &entry) != DAK_CLIPVAULT_OK) {
            if (error) *error = QStringLiteral("Could not enumerate the local ClipVault.");
            return false;
        }
        QJsonObject item;
        item.insert(QStringLiteral("id"), static_cast<qint64>(entry.id));
        item.insert(QStringLiteral("created_at_ms"), static_cast<qint64>(entry.created_at_ms));
        item.insert(QStringLiteral("title"), decode(entry.title, entry.title_length));
        item.insert(QStringLiteral("text"), decode(entry.text, entry.text_length));
        item.insert(QStringLiteral("pinned"), entry.pinned != 0u);
        items.append(item);
    }

    QJsonObject document;
    document.insert(QStringLiteral("schema"), QStringLiteral("dak.clipvault.v1"));
    document.insert(QStringLiteral("version"), 1);
    document.insert(QStringLiteral("items"), items);

    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        if (error) *error = output.errorString();
        return false;
    }
    const QByteArray payload = QJsonDocument(document).toJson(QJsonDocument::Indented);
    if (output.write(payload) != payload.size() || !output.commit()) {
        if (error) *error = output.errorString();
        return false;
    }
    return true;
}

bool loadStore(const std::shared_ptr<dak_clipvault_store> &store,
               const QString &path, QString *error)
{
    dak_clipvault_init(store.get());
    QFile input(path);
    if (!input.exists()) return true;
    if (!input.open(QIODevice::ReadOnly)) {
        if (error) *error = input.errorString();
        return false;
    }
    if (input.size() < 0 || input.size() > 4 * 1024 * 1024) {
        if (error) *error = QStringLiteral("ClipVault data file exceeds the 4 MiB safety limit.");
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(input.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("ClipVault data is not valid JSON: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.clipvault.v1") ||
        !root.value(QStringLiteral("items")).isArray()) {
        if (error) *error = QStringLiteral("Unsupported ClipVault data schema.");
        return false;
    }

    const QJsonArray items = root.value(QStringLiteral("items")).toArray();
    if (items.size() > static_cast<qsizetype>(DAK_CLIPVAULT_MAX_ITEMS)) {
        if (error) *error = QStringLiteral("ClipVault contains more entries than this build supports.");
        return false;
    }

    for (const QJsonValue &value : items) {
        if (!value.isObject()) continue;
        const QJsonObject item = value.toObject();
        const QString itemTitle = item.value(QStringLiteral("title")).toString();
        const QString itemText = item.value(QStringLiteral("text")).toString();
        QByteArray titleBytes;
        QByteArray textBytes;
        QString fieldError;
        if (!encodeField(itemTitle, DAK_CLIPVAULT_MAX_TITLE_BYTES, &titleBytes,
                         &fieldError, QStringLiteral("Title")) ||
            !encodeField(itemText, DAK_CLIPVAULT_MAX_TEXT_BYTES, &textBytes,
                         &fieldError, QStringLiteral("Text"))) {
            if (error) *error = QStringLiteral("Invalid saved ClipVault entry: %1").arg(fieldError);
            return false;
        }

        const qint64 rawId = item.value(QStringLiteral("id")).toInteger();
        const qint64 rawTimestamp = item.value(QStringLiteral("created_at_ms")).toInteger();
        const uint64_t id = rawId > 0 ? static_cast<uint64_t>(rawId) : 0u;
        const uint64_t timestamp = rawTimestamp > 0 ? static_cast<uint64_t>(rawTimestamp) : 0u;
        const uint8_t pinned = item.value(QStringLiteral("pinned")).toBool(true) ? 1u : 0u;
        uint64_t ignoredId = 0u;
        const dak_clipvault_status addResult = dak_clipvault_add(store.get(), titleBytes.constData(),
            static_cast<uint32_t>(titleBytes.size()), textBytes.constData(),
            static_cast<uint32_t>(textBytes.size()), timestamp, pinned, id, &ignoredId);
        if (addResult != DAK_CLIPVAULT_OK) {
            if (error) *error = QStringLiteral("Could not restore an entry from the ClipVault file (code %1).")
                .arg(static_cast<int>(addResult));
            return false;
        }
    }
    return true;
}
}

void openClipVaultDesktop(QWidget *parent)
{
    const QString path = storagePath();
    if (path.isEmpty()) {
        QMessageBox::warning(parent, QStringLiteral("ClipVault"),
                             QStringLiteral("Не удалось определить локальный каталог для сохранения."));
        return;
    }

    auto store = std::make_shared<dak_clipvault_store>();
    QString loadError;
    if (!loadStore(store, path, &loadError)) {
        QMessageBox::warning(parent, QStringLiteral("ClipVault · локальное хранилище"),
            QStringLiteral("Данные не загружены; исходный файл не будет перезаписан.\n\n%1").arg(loadError));
        return;
    }

    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("ClipVault · постоянные текстовые фрагменты"));
    dialog->resize(1040, 700);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog, QWidget { background:#080808; color:#FFFFFF; }"
        "QLineEdit, QPlainTextEdit, QListWidget { background:#151515; color:#FFFFFF;"
        " border:1px solid #454545; border-radius:8px; padding:8px; }"
        "QPushButton { background:#202020; color:#FFFFFF; border:1px solid #505050;"
        " border-radius:8px; padding:8px 12px; }"
        "QPushButton:hover { border-color:#FFE600; }"
        "QPushButton#primary { background:#FFE600; color:#080808; font-weight:700; border:0; }"));

    auto *layout = new QVBoxLayout(dialog);
    auto *heading = new QLabel(QStringLiteral("CLIPVAULT  /  ЛИЧНАЯ БИБЛИОТЕКА ТЕКСТА"), dialog);
    heading->setStyleSheet(QStringLiteral("color:#FFE600; font-size:15px; font-weight:800; letter-spacing:1px;"));
    auto *hint = new QLabel(
        QStringLiteral("Сохраняй выбранные фрагменты вручную. Буфер не перехватывается автоматически."),
        dialog);
    hint->setStyleSheet(QStringLiteral("color:#BDBDBD;"));
    auto *search = new QLineEdit(dialog);
    search->setPlaceholderText(QStringLiteral("Поиск по названию и содержимому…"));

    auto *columns = new QHBoxLayout;
    auto *list = new QListWidget(dialog);
    list->setMinimumWidth(300);
    auto *editorPanel = new QVBoxLayout;
    auto *title = new QLineEdit(dialog);
    title->setMaxLength(96);
    title->setPlaceholderText(QStringLiteral("Название фрагмента"));
    auto *text = new QPlainTextEdit(dialog);
    text->setPlaceholderText(QStringLiteral("Вставь текст сюда или сначала скопируй выделенное из другого приложения…"));
    text->setTabChangesFocus(false);
    editorPanel->addWidget(new QLabel(QStringLiteral("НАЗВАНИЕ"), dialog));
    editorPanel->addWidget(title);
    editorPanel->addWidget(new QLabel(QStringLiteral("ТЕКСТ"), dialog));
    editorPanel->addWidget(text, 1);
    columns->addWidget(list, 1);
    columns->addLayout(editorPanel, 2);

    auto *actions = new QHBoxLayout;
    auto *fromClipboard = new QPushButton(QStringLiteral("Взять из буфера"), dialog);
    auto *save = new QPushButton(QStringLiteral("Запомнить навсегда"), dialog);
    save->setObjectName(QStringLiteral("primary"));
    auto *copy = new QPushButton(QStringLiteral("Скопировать"), dialog);
    auto *pin = new QPushButton(QStringLiteral("Закрепить / открепить"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Удалить"), dialog);
    actions->addWidget(fromClipboard);
    actions->addWidget(save);
    actions->addWidget(copy);
    actions->addWidget(pin);
    actions->addWidget(remove);

    auto *status = new QLabel(dialog);
    status->setStyleSheet(QStringLiteral("color:#BDBDBD;"));
    layout->addWidget(heading);
    layout->addWidget(hint);
    layout->addWidget(search);
    layout->addLayout(columns, 1);
    layout->addLayout(actions);
    layout->addWidget(status);

    const auto persist = [store, path, dialog, status]() {
        QString error;
        if (!persistStore(store, path, &error)) {
            QMessageBox::warning(dialog, QStringLiteral("ClipVault · запись не выполнена"),
                QStringLiteral("Изменение осталось в памяти приложения, но файл не сохранён.\n\n%1").arg(error));
            status->setText(QStringLiteral("LOCAL FILE / WRITE FAILED"));
            return false;
        }
        status->setText(QStringLiteral("LOCAL FILE / SAVED · %1").arg(path));
        return true;
    };

    const auto refresh = [store, list, search, status]() {
        const QString query = search->text().trimmed();
        uint64_t selectedId = 0u;
        if (list->currentItem() != nullptr) {
            selectedId = static_cast<uint64_t>(list->currentItem()->data(Qt::UserRole).toULongLong());
        }
        list->clear();
        const uint32_t count = dak_clipvault_count(store.get());
        uint32_t pinnedCount = 0u;
        for (uint32_t index = 0u; index < count; ++index) {
            dak_clipvault_entry entry{};
            if (dak_clipvault_get_at(store.get(), index, &entry) != DAK_CLIPVAULT_OK) continue;
            if (entry.pinned != 0u) ++pinnedCount;
            const QString itemTitle = decode(entry.title, entry.title_length);
            const QString itemText = decode(entry.text, entry.text_length);
            if (!query.isEmpty() &&
                !itemTitle.contains(query, Qt::CaseInsensitive) &&
                !itemText.contains(query, Qt::CaseInsensitive)) continue;
            QString preview = itemText.simplified();
            if (preview.size() > 110) preview = preview.left(107) + QStringLiteral("…");
            const QString marker = entry.pinned != 0u ? QStringLiteral("◆ ") : QStringLiteral("◇ ");
            auto *item = new QListWidgetItem(marker + itemTitle + QStringLiteral("\n") + preview, list);
            item->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(static_cast<qulonglong>(entry.id)));
        }
        for (int row = 0; row < list->count(); ++row) {
            if (static_cast<uint64_t>(list->item(row)->data(Qt::UserRole).toULongLong()) == selectedId) {
                list->setCurrentRow(row);
                break;
            }
        }
        status->setText(QStringLiteral("%1 фрагментов · %2 закреплено · локальное хранилище")
                            .arg(static_cast<qulonglong>(count))
                            .arg(static_cast<qulonglong>(pinnedCount)));
    };

    const auto loadSelected = [store, list, title, text, pin]() {
        QListWidgetItem *selected = list->currentItem();
        if (selected == nullptr) return;
        const uint64_t id = static_cast<uint64_t>(selected->data(Qt::UserRole).toULongLong());
        dak_clipvault_entry entry{};
        if (dak_clipvault_get_by_id(store.get(), id, &entry) != DAK_CLIPVAULT_OK) return;
        title->setText(decode(entry.title, entry.title_length));
        text->setPlainText(decode(entry.text, entry.text_length));
        pin->setText(entry.pinned != 0u
            ? QStringLiteral("Снять закрепление") : QStringLiteral("Закрепить"));
    };

    const auto saveEntry = [store, list, title, text, persist, refresh, dialog]() {
        QString entryTitle = title->text().trimmed();
        const QString entryText = text->toPlainText();
        if (entryTitle.isEmpty()) entryTitle = suggestedTitle(entryText);
        QByteArray titleBytes;
        QByteArray textBytes;
        QString error;
        if (!encodeField(entryTitle, DAK_CLIPVAULT_MAX_TITLE_BYTES, &titleBytes,
                         &error, QStringLiteral("Название")) ||
            !encodeField(entryText, DAK_CLIPVAULT_MAX_TEXT_BYTES, &textBytes,
                         &error, QStringLiteral("Текст"))) {
            QMessageBox::warning(dialog, QStringLiteral("ClipVault"), error);
            return;
        }

        uint64_t id = 0u;
        const QListWidgetItem *selected = list->currentItem();
        if (selected != nullptr) id = static_cast<uint64_t>(selected->data(Qt::UserRole).toULongLong());

        dak_clipvault_status result = DAK_CLIPVAULT_OK;
        if (id != 0u) {
            result = dak_clipvault_update(store.get(), id, titleBytes.constData(),
                static_cast<uint32_t>(titleBytes.size()), textBytes.constData(),
                static_cast<uint32_t>(textBytes.size()));
        } else {
            result = dak_clipvault_add(store.get(), titleBytes.constData(),
                static_cast<uint32_t>(titleBytes.size()), textBytes.constData(),
                static_cast<uint32_t>(textBytes.size()),
                static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()), 1u, 0u, &id);
        }
        if (result != DAK_CLIPVAULT_OK) {
            const QString message = result == DAK_CLIPVAULT_FULL
                ? QStringLiteral("Хранилище заполнено: все записи закреплены. Открепи ненужные или удали их.")
                : QStringLiteral("Не удалось сохранить фрагмент (код %1).").arg(static_cast<int>(result));
            QMessageBox::warning(dialog, QStringLiteral("ClipVault"), message);
            return;
        }
        refresh();
        (void)persist();
        for (int row = 0; row < list->count(); ++row) {
            if (static_cast<uint64_t>(list->item(row)->data(Qt::UserRole).toULongLong()) == id) {
                list->setCurrentRow(row);
                break;
            }
        }
    };

    QObject::connect(search, &QLineEdit::textChanged, dialog, [refresh] { refresh(); });
    QObject::connect(list, &QListWidget::currentRowChanged, dialog,
                     [loadSelected](int) { loadSelected(); });
    QObject::connect(fromClipboard, &QPushButton::clicked, dialog,
                     [list, title, text, dialog] {
        const QString clipboardText = QApplication::clipboard()->text(QClipboard::Clipboard);
        if (clipboardText.trimmed().isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("ClipVault"),
                                     QStringLiteral("В системном буфере нет текста."));
            return;
        }
        list->setCurrentRow(-1);
        title->setText(suggestedTitle(clipboardText));
        text->setPlainText(clipboardText);
        text->setFocus();
    });
    QObject::connect(save, &QPushButton::clicked, dialog, [saveEntry] { saveEntry(); });
    QObject::connect(copy, &QPushButton::clicked, dialog,
                     [text] { QApplication::clipboard()->setText(text->toPlainText(), QClipboard::Clipboard); });
    QObject::connect(pin, &QPushButton::clicked, dialog,
                     [store, list, persist, refresh, loadSelected, dialog] {
        QListWidgetItem *selected = list->currentItem();
        if (selected == nullptr) return;
        const uint64_t id = static_cast<uint64_t>(selected->data(Qt::UserRole).toULongLong());
        dak_clipvault_entry entry{};
        if (dak_clipvault_get_by_id(store.get(), id, &entry) != DAK_CLIPVAULT_OK) return;
        const dak_clipvault_status result =
            dak_clipvault_set_pinned(store.get(), id, entry.pinned == 0u ? 1u : 0u);
        if (result != DAK_CLIPVAULT_OK) {
            QMessageBox::warning(dialog, QStringLiteral("ClipVault"),
                                 QStringLiteral("Не удалось изменить закрепление."));
            return;
        }
        refresh();
        loadSelected();
        (void)persist();
    });
    QObject::connect(remove, &QPushButton::clicked, dialog,
                     [store, list, persist, refresh, title, text, dialog] {
        QListWidgetItem *selected = list->currentItem();
        if (selected == nullptr) return;
        const auto answer = QMessageBox::question(dialog, QStringLiteral("Удалить фрагмент?"),
            QStringLiteral("Фрагмент будет удалён из локального хранилища."));
        if (answer != QMessageBox::Yes) return;
        const uint64_t id = static_cast<uint64_t>(selected->data(Qt::UserRole).toULongLong());
        if (dak_clipvault_remove(store.get(), id) != DAK_CLIPVAULT_OK) return;
        title->clear();
        text->clear();
        refresh();
        (void)persist();
    });

    refresh();
    status->setText(QStringLiteral("LOCAL FILE / %1").arg(path));
    dialog->show();
}
