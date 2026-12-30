#include "native_product_panels.hpp"
#include "native_apps.hpp"

#define DAK_APPROVAL_MONEY_BUILD 1
#include "dak/approval/money.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFont>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QMap>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>

#include <cstdint>
#include <memory>
#include <limits>

namespace {
constexpr qint64 kMaximumStateBytes = 2 * 1024 * 1024;
constexpr int kMaximumRows = 1000;
constexpr int kMaximumLedgerRows = 2000;
constexpr qint64 kMaximumTransferBytes = 20 * 1024 * 1024;
constexpr qsizetype kMaximumClipDataLength = 16 * 1024 * 1024;

QString appDataDirectory()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString path = QDir(base).filePath(QStringLiteral("apps"));
    QDir().mkpath(path);
    return path;
}

QString stateFile(const QString &appId)
{
    return QDir(appDataDirectory()).filePath(appId + QStringLiteral(".v1.json"));
}

QJsonObject emptyState(const QString &schema)
{
    return {
        {QStringLiteral("schema"), schema},
        {QStringLiteral("version"), 1}
    };
}

bool loadState(const QString &path, const QString &schema, QJsonObject *state, QString *error,
                qint64 maximumBytes = kMaximumStateBytes)
{
    if (state == nullptr || error == nullptr) return false;
    *state = emptyState(schema);
    error->clear();

    QFileInfo info(path);
    if (!info.exists()) return true;
    if (!info.isFile() || info.size() < 1 || info.size() > maximumBytes) {
        *error = QStringLiteral("Local state is not a regular file or exceeds 2 MiB.");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("Cannot read local state: %1").arg(file.errorString());
        return false;
    }

    const QByteArray payload = file.read(maximumBytes + 1);
    if (file.error() != QFileDevice::NoError || payload.size() > maximumBytes) {
        *error = QStringLiteral("Local state exceeded its read limit.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("Local state is invalid JSON: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("schema")).toString() != schema
        || object.value(QStringLiteral("version")).toInt(-1) != 1) {
        *error = QStringLiteral("Local state has an unsupported schema or version.");
        return false;
    }

    *state = object;
    return true;
}

bool saveState(const QString &path, const QJsonObject &state, QString *error,
                qint64 maximumBytes = kMaximumStateBytes)
{
    if (error == nullptr) return false;
    error->clear();

    const QByteArray payload = QJsonDocument(state).toJson(QJsonDocument::Compact);
    if (payload.isEmpty() || payload.size() > maximumBytes) {
        *error = QStringLiteral("The local state is empty or exceeds 2 MiB.");
        return false;
    }

    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        *error = QStringLiteral("Cannot open local state for writing: %1").arg(output.errorString());
        return false;
    }
    if (output.write(payload) != payload.size() || !output.commit()) {
        *error = QStringLiteral("Atomic save failed: %1").arg(output.errorString());
        return false;
    }
    return true;
}

QDialog *makeDialog(const QString &title, const QString &subtitle, QWidget *parent,
                    QVBoxLayout **layoutOut)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(title);
    dialog->resize(1000, 700);
    dialog->setMinimumSize(760, 520);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog{background:#080808;color:#fff;}"
        "QFrame#glassHero{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 rgba(255,255,255,24),stop:0.46 rgba(255,255,255,7),stop:1 rgba(255,212,0,16));"
        "border:1px solid rgba(255,212,0,110);border-top:1px solid rgba(255,255,255,125);border-radius:17px;}"
        "QFrame#vhsScanline{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 rgba(255,212,0,0),stop:0.25 rgba(255,212,0,235),stop:0.72 rgba(255,255,255,160),stop:1 rgba(255,212,0,0));border:0;min-height:2px;max-height:2px;}"
        "QLabel#signalTag{background:rgba(255,212,0,24);color:#ffd400;border:1px solid rgba(255,212,0,105);border-radius:7px;padding:5px 9px;font-size:9px;font-weight:900;}"

        "QLabel{color:#f5f5f5;}"
        "QLabel#kicker{color:#ffd400;font-size:10px;font-weight:800;letter-spacing:2px;}"
        "QLabel#muted{color:#b9b9b9;}"
        "QFrame#surface{background:#151515;border:1px solid #393939;border-radius:14px;}"
        "QLineEdit,QComboBox,QListWidget,QTableWidget{background:#111;color:#fff;"
        "border:1px solid #454545;border-radius:8px;padding:8px;selection-background-color:#3a3100;}"
        "QHeaderView::section{background:#202020;color:#ffd400;border:0;padding:8px;font-weight:700;}"
        "QPushButton{background:#ffd400;color:#080808;border:1px solid #ffe45c;"
        "border-radius:9px;padding:9px 15px;font-weight:800;}"
        "QPushButton:hover{background:#ffe45c;}"
        "QPushButton:disabled{background:#292929;color:#888;border-color:#393939;}"
        "QDialogButtonBox QPushButton{min-width:90px;}"
    ));

    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(22, 20, 22, 20);
    layout->setSpacing(12);

    auto *hero = new QFrame(dialog);
    hero->setObjectName(QStringLiteral("glassHero"));
    auto *heroLayout = new QVBoxLayout(hero);
    heroLayout->setContentsMargins(18, 14, 18, 15);
    heroLayout->setSpacing(8);

    auto *heroTop = new QHBoxLayout;
    auto *kicker = new QLabel(QStringLiteral("IVAN-VHS  /  MORA NATIVE WORKSPACE"), hero);
    kicker->setObjectName(QStringLiteral("kicker"));
    auto *signalTag = new QLabel(QStringLiteral("VHS SIGNAL  //  LOCAL"), hero);
    signalTag->setObjectName(QStringLiteral("signalTag"));
    heroTop->addWidget(kicker);
    heroTop->addStretch();
    heroTop->addWidget(signalTag);

    auto *heading = new QLabel(title, hero);
    QFont font = heading->font();
    font.setPixelSize(25);
    font.setWeight(QFont::Bold);
    heading->setFont(font);
    auto *hint = new QLabel(subtitle, hero);
    hint->setObjectName(QStringLiteral("muted"));
    hint->setWordWrap(true);
    auto *scanline = new QFrame(hero);
    scanline->setObjectName(QStringLiteral("vhsScanline"));
    heroLayout->addLayout(heroTop);
    heroLayout->addWidget(heading);
    heroLayout->addWidget(hint);
    heroLayout->addWidget(scanline);

    auto *glow = new QGraphicsDropShadowEffect(hero);
    glow->setBlurRadius(30.0);
    glow->setColor(QColor(255, 212, 0, 28));
    glow->setOffset(0.0, 7.0);
    hero->setGraphicsEffect(glow);
    layout->addWidget(hero);
    *layoutOut = layout;
    return dialog;
}

bool validHttpUrl(const QString &value)
{
    if (value.size() > 2048 || value.trimmed() != value || value.isEmpty()) return false;
    const QUrl url(value);
    const QString scheme = url.scheme().toLower();
    return url.isValid()
        && (scheme == QStringLiteral("https") || scheme == QStringLiteral("http"))
        && !url.host().isEmpty()
        && url.userInfo().isEmpty()
        && url.port(-1) == -1;
}

QJsonObject itemObject(const QListWidgetItem *item)
{
    if (item == nullptr) return {};
    QJsonParseError parseError;
    const QByteArray bytes = item->data(Qt::UserRole).toByteArray();
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    return parseError.error == QJsonParseError::NoError && document.isObject()
        ? document.object() : QJsonObject{};
}

QListWidgetItem *addRecord(QListWidget *list, const QJsonObject &record, const QString &label)
{
    auto *item = new QListWidgetItem(label, list);
    item->setData(Qt::UserRole, QJsonDocument(record).toJson(QJsonDocument::Compact));
    return item;
}

void showError(QWidget *parent, const QString &title, const QString &message)
{
    QMessageBox::warning(parent, title, message);
}

void openKavun(const QString &appName, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeDialog(appName,
        QStringLiteral("Локальная фототека: ссылки на выбранные файлы, поиск, проверка доступности и открытие через системное приложение. Оригиналы не загружаются."),
        parent, &layout);

    const QString path = stateFile(QStringLiteral("kavun"));
    QJsonObject state;
    QString error;
    const bool stateLoaded = loadState(path, QStringLiteral("dak.kavun.library.v1"), &state, &error);
    if (!stateLoaded) {
        showError(dialog, appName, error + QStringLiteral("\nНовая пустая библиотека не перезапишет повреждённый файл."));
    }

    auto *search = new QLineEdit(dialog);
    search->setPlaceholderText(QStringLiteral("Поиск по имени или пути…"));
    search->setClearButtonEnabled(true);
    auto *list = new QListWidget(dialog);
    list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto *actions = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("Добавить фото…"), dialog);
    auto *open = new QPushButton(QStringLiteral("Открыть выбранное"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Убрать из библиотеки"), dialog);
    auto *save = new QPushButton(QStringLiteral("Сохранить библиотеку"), dialog);
    add->setEnabled(stateLoaded);
    remove->setEnabled(stateLoaded);
    save->setEnabled(stateLoaded);
    actions->addWidget(add);
    actions->addWidget(open);
    actions->addWidget(remove);
    actions->addStretch();
    actions->addWidget(save);

    const QJsonArray photos = state.value(QStringLiteral("photos")).toArray();
    for (const QJsonValue &value : photos) {
        if (!value.isObject()) continue;
        const QJsonObject photo = value.toObject();
        const QString filePath = photo.value(QStringLiteral("path")).toString();
        const QString name = photo.value(QStringLiteral("name")).toString();
        if (filePath.isEmpty() || name.isEmpty()) continue;
        addRecord(list, photo, name + QStringLiteral("  ·  ") + filePath);
    }

    const auto persist = [list, path, dialog, appName] {
        if (list->count() > kMaximumRows) {
            showError(dialog, appName, QStringLiteral("В библиотеке допускается не более 1000 изображений."));
            return;
        }
        QJsonArray entries;
        for (int index = 0; index < list->count(); ++index) entries.append(itemObject(list->item(index)));
        QJsonObject document = emptyState(QStringLiteral("dak.kavun.library.v1"));
        document.insert(QStringLiteral("photos"), entries);
        QString saveError;
        if (!saveState(path, document, &saveError, kMaximumTransferBytes)) showError(dialog, appName, saveError);
        else QMessageBox::information(dialog, appName, QStringLiteral("Фототека сохранена атомарно."));
    };

    QObject::connect(add, &QPushButton::clicked, dialog, [list, dialog, appName] {
        const QStringList files = QFileDialog::getOpenFileNames(
            dialog, QStringLiteral("Выбрать изображения"), QDir::homePath(),
            QStringLiteral("Images (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.tif *.tiff)"));
        for (const QString &selected : files) {
            const QFileInfo info(selected);
            const QString canonical = info.canonicalFilePath();
            if (canonical.isEmpty() || !info.isFile()) continue;
            bool duplicate = false;
            for (int row = 0; row < list->count(); ++row) {
                if (itemObject(list->item(row)).value(QStringLiteral("path")).toString() == canonical) {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate) continue;
            if (list->count() >= kMaximumRows) {
                showError(dialog, appName, QStringLiteral("Достигнут предел в 1000 изображений."));
                break;
            }
            const QFileInfo canonicalInfo(canonical);
            QJsonObject photo{
                {QStringLiteral("path"), canonical},
                {QStringLiteral("name"), canonicalInfo.fileName()},
                {QStringLiteral("bytes"), QString::number(canonicalInfo.size())},
                {QStringLiteral("modifiedAt"), canonicalInfo.lastModified().toUTC().toString(Qt::ISODate)}
            };
            addRecord(list, photo,
                canonicalInfo.fileName() + QStringLiteral("  ·  ")
                + QString::number(canonicalInfo.size()) + QStringLiteral(" B  ·  ")
                + canonical);
        }
    });

    QObject::connect(search, &QLineEdit::textChanged, dialog, [list](const QString &query) {
        const QString needle = query.trimmed().toCaseFolded();
        for (int row = 0; row < list->count(); ++row)
            list->item(row)->setHidden(!list->item(row)->text().toCaseFolded().contains(needle));
    });
    QObject::connect(open, &QPushButton::clicked, dialog, [list, dialog, appName] {
        const QList<QListWidgetItem *> selected = list->selectedItems();
        if (selected.isEmpty()) return;
        int opened = 0;
        for (const QListWidgetItem *item : selected) {
            const QString path = itemObject(item).value(QStringLiteral("path")).toString();
            const QFileInfo info(path);
            if (info.exists() && info.isFile()
                && QDesktopServices::openUrl(QUrl::fromLocalFile(info.canonicalFilePath()))) ++opened;
        }
        if (opened == 0) showError(dialog, appName, QStringLiteral("Выбранные файлы недоступны."));
    });
    QObject::connect(remove, &QPushButton::clicked, dialog, [list] {
        const auto selected = list->selectedItems();
        for (QListWidgetItem *item : selected) delete list->takeItem(list->row(item));
    });
    QObject::connect(save, &QPushButton::clicked, dialog, persist);

    layout->addWidget(search);
    layout->addWidget(list, 1);
    layout->addLayout(actions);
    dialog->show();
}

bool parseAmountMinor(const QString &text, qint64 *outMinor)
{
    if (outMinor == nullptr || text.size() > 24) return false;
    const QString normalized = text.trimmed();
    const int dot = normalized.indexOf(QLatin1Char('.'));
    const QString whole = dot < 0 ? normalized : normalized.left(dot);
    QString fraction = dot < 0 ? QString() : normalized.mid(dot + 1);
    if (whole.isEmpty() || whole.size() > 16 || fraction.size() > 2) return false;
    for (const QChar c : whole) if (!c.isDigit()) return false;
    for (const QChar c : fraction) if (!c.isDigit()) return false;
    if (fraction.size() == 1) fraction.append(QLatin1Char('0'));
    if (fraction.isEmpty()) fraction = QStringLiteral("00");

    bool ok = false;
    const qint64 major = whole.toLongLong(&ok);
    if (!ok || major > (std::numeric_limits<qint64>::max() - 99) / 100) return false;
    const qint64 minor = major * 100 + fraction.toLongLong(&ok);
    if (!ok) return false;
    *outMinor = minor;
    return true;
}

QString formatAmount(qint64 minor)
{
    const bool negative = minor < 0;
    const quint64 magnitude = negative
        ? static_cast<quint64>(-(minor + 1)) + 1U
        : static_cast<quint64>(minor);
    const quint64 whole = magnitude / 100U;
    const quint64 fraction = magnitude % 100U;
    return QStringLiteral("%1%2.%3").arg(negative ? QStringLiteral("-") : QString())
        .arg(whole).arg(fraction, 2, 10, QLatin1Char('0'));
}

void openKabon(const QString &appName, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeDialog(appName,
        QStringLiteral("Локальный журнал доходов и расходов. Суммы хранятся целыми minor units; смешение валют запрещено."),
        parent, &layout);

    const QString path = stateFile(QStringLiteral("kabon"));
    QJsonObject state;
    QString error;
    const bool stateLoaded = loadState(path, QStringLiteral("dak.kabon.ledger.v1"), &state, &error);
    if (!stateLoaded)
        showError(dialog, appName, error);

    auto *table = new QTableWidget(dialog);
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({
        QStringLiteral("Дата"), QStringLiteral("Тип"), QStringLiteral("Запись"),
        QStringLiteral("Категория"), QStringLiteral("Сумма")
    });
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auto *summary = new QLabel(dialog);
    summary->setObjectName(QStringLiteral("muted"));

    const QJsonArray entries = state.value(QStringLiteral("entries")).toArray();
    for (const QJsonValue &value : entries) {
        if (!value.isObject() || table->rowCount() >= kMaximumLedgerRows) continue;
        const QJsonObject entry = value.toObject();
        bool ok = false;
        const std::int64_t minor = entry.value(QStringLiteral("amountMinor")).toString().toLongLong(&ok);
        const QString currency = entry.value(QStringLiteral("currency")).toString();
        const QByteArray currencyBytes = currency.toLatin1();
        if (!ok || dak_approval_money_validate(minor, 2, currencyBytes.constData()) != DAK_APPROVAL_OK) continue;
        const int row = table->rowCount();
        table->insertRow(row);
        const QString kind = entry.value(QStringLiteral("kind")).toString();
        const QString signedAmount = (kind == QStringLiteral("expense") ? QStringLiteral("-") : QStringLiteral("+"))
            + formatAmount(minor) + QLatin1Char(' ') + currency;
        const QStringList columns{
            entry.value(QStringLiteral("date")).toString(),
            kind == QStringLiteral("income") ? QStringLiteral("Доход") : QStringLiteral("Расход"),
            entry.value(QStringLiteral("title")).toString(),
            entry.value(QStringLiteral("category")).toString(),
            signedAmount
        };
        for (int column = 0; column < columns.size(); ++column) {
            auto *cell = new QTableWidgetItem(columns.at(column));
            if (column == 0) cell->setData(Qt::UserRole, QJsonDocument(entry).toJson(QJsonDocument::Compact));
            table->setItem(row, column, cell);
        }
    }

    const auto refreshSummary = [table, summary] {
        QMap<QString, std::int64_t> totals;
        for (int row = 0; row < table->rowCount(); ++row) {
            const QJsonObject entry = QJsonDocument::fromJson(
                table->item(row, 0)->data(Qt::UserRole).toByteArray()).object();
            bool ok = false;
            const qint64 amount = entry.value(QStringLiteral("amountMinor")).toString().toLongLong(&ok);
            const QString currency = entry.value(QStringLiteral("currency")).toString();
            if (!ok) continue;
            const qint64 signedAmount = entry.value(QStringLiteral("kind")).toString() == QStringLiteral("expense")
                ? -amount : amount;
            const QByteArray code = currency.toLatin1();
            std::int64_t total = totals.value(currency, 0);
            std::int32_t scale = 2;
            if (dak_approval_money_add(total, 2, code.constData(), signedAmount, 2, code.constData(),
                                       &total, &scale) == DAK_APPROVAL_OK) totals.insert(currency, total);
        }
        QStringList values;
        for (auto it = totals.cbegin(); it != totals.cend(); ++it)
            values.append(it.key() + QStringLiteral("  ") + formatAmount(it.value()));
        summary->setText(values.isEmpty()
            ? QStringLiteral("Итог: пока нет записей.")
            : QStringLiteral("Итоговый баланс: ") + values.join(QStringLiteral("   ·   ")));
    };
    refreshSummary();

    auto *actions = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("Новая операция"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Удалить выбранную"), dialog);
    auto *save = new QPushButton(QStringLiteral("Сохранить журнал"), dialog);
    add->setEnabled(stateLoaded);
    remove->setEnabled(stateLoaded);
    save->setEnabled(stateLoaded);
    actions->addWidget(add);
    actions->addWidget(remove);
    actions->addStretch();
    actions->addWidget(save);

    QObject::connect(add, &QPushButton::clicked, dialog, [table, summary, refreshSummary, dialog, appName] {
        QDialog form(dialog);
        form.setWindowTitle(QStringLiteral("Новая операция · Ka-bon"));
        auto *formLayout = new QFormLayout(&form);
        auto *title = new QLineEdit(&form);
        auto *amount = new QLineEdit(&form);
        amount->setPlaceholderText(QStringLiteral("125.50"));
        auto *currency = new QComboBox(&form);
        currency->addItems({QStringLiteral("UAH"), QStringLiteral("USD"), QStringLiteral("EUR")});
        auto *category = new QComboBox(&form);
        category->setEditable(true);
        category->addItems({QStringLiteral("Еда"), QStringLiteral("Транспорт"),
                            QStringLiteral("Дом"), QStringLiteral("Работа"),
                            QStringLiteral("Покупки"), QStringLiteral("Другое")});
        auto *kind = new QComboBox(&form);
        kind->addItem(QStringLiteral("Расход"), QStringLiteral("expense"));
        kind->addItem(QStringLiteral("Доход"), QStringLiteral("income"));
        formLayout->addRow(QStringLiteral("Название"), title);
        formLayout->addRow(QStringLiteral("Сумма"), amount);
        formLayout->addRow(QStringLiteral("Валюта"), currency);
        formLayout->addRow(QStringLiteral("Категория"), category);
        formLayout->addRow(QStringLiteral("Тип"), kind);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &form);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &form, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &form, &QDialog::reject);
        formLayout->addRow(buttons);

        if (form.exec() != QDialog::Accepted) return;
        qint64 minor = 0;
        const QString recordTitle = title->text().trimmed();
        const QByteArray currencyCode = currency->currentText().toLatin1();
        if (recordTitle.isEmpty() || recordTitle.size() > 120
            || category->currentText().trimmed().isEmpty()
            || !parseAmountMinor(amount->text(), &minor)
            || dak_approval_money_validate(minor, 2, currencyCode.constData()) != DAK_APPROVAL_OK) {
            showError(dialog, appName, QStringLiteral("Проверьте название, сумму и трёхбуквенный код валюты."));
            return;
        }
        if (table->rowCount() >= kMaximumLedgerRows) {
            showError(dialog, appName, QStringLiteral("Журнал ограничен 2000 операциями."));
            return;
        }
        QJsonObject record{
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("date"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {QStringLiteral("title"), recordTitle},
            {QStringLiteral("amountMinor"), QString::number(minor)},
            {QStringLiteral("scale"), 2},
            {QStringLiteral("currency"), QString::fromLatin1(currencyCode)},
            {QStringLiteral("category"), category->currentText().trimmed()},
            {QStringLiteral("kind"), kind->currentData().toString()}
        };
        const int row = table->rowCount();
        table->insertRow(row);
        const QStringList columns{
            record.value(QStringLiteral("date")).toString(),
            record.value(QStringLiteral("kind")).toString() == QStringLiteral("income")
                ? QStringLiteral("Доход") : QStringLiteral("Расход"),
            recordTitle,
            record.value(QStringLiteral("category")).toString(),
            (record.value(QStringLiteral("kind")).toString() == QStringLiteral("expense")
                ? QStringLiteral("-") : QStringLiteral("+")) + formatAmount(minor)
                + QLatin1Char(' ') + QString::fromLatin1(currencyCode)
        };
        for (int column = 0; column < columns.size(); ++column) {
            auto *cell = new QTableWidgetItem(columns.at(column));
            if (column == 0) cell->setData(Qt::UserRole, QJsonDocument(record).toJson(QJsonDocument::Compact));
            table->setItem(row, column, cell);
        }
        refreshSummary();
    });

    QObject::connect(remove, &QPushButton::clicked, dialog, [table, refreshSummary] {
        const int row = table->currentRow();
        if (row >= 0) table->removeRow(row);
        refreshSummary();
    });
    QObject::connect(save, &QPushButton::clicked, dialog, [table, path, dialog, appName] {
        QJsonArray rows;
        for (int row = 0; row < table->rowCount(); ++row)
            rows.append(QJsonDocument::fromJson(table->item(row, 0)->data(Qt::UserRole).toByteArray()).object());
        QJsonObject document = emptyState(QStringLiteral("dak.kabon.ledger.v1"));
        document.insert(QStringLiteral("entries"), rows);
        QString saveError;
        if (!saveState(path, document, &saveError)) showError(dialog, appName, saveError);
        else QMessageBox::information(dialog, appName, QStringLiteral("Журнал Ka-bon сохранён."));
    });

    layout->addWidget(summary);
    layout->addWidget(table, 1);
    layout->addLayout(actions);
    dialog->show();
}

void openGloverty(const QString &appName, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeDialog(appName,
        QStringLiteral("Локальная мастерская правил. Сейчас поддерживаются хранение, фильтрация и dry-run; выполнение внешних команд не подключено."),
        parent, &layout);
    const QString path = stateFile(QStringLiteral("gloverty"));
    QJsonObject state;
    QString error;
    const bool stateLoaded = loadState(path, QStringLiteral("dak.gloverty.rules.v1"), &state, &error);
    if (!stateLoaded)
        showError(dialog, appName, error);

    auto *table = new QTableWidget(dialog);
    table->setColumnCount(4);
    table->setHorizontalHeaderLabels({
        QStringLiteral("Правило"), QStringLiteral("Триггер"),
        QStringLiteral("Действие"), QStringLiteral("Состояние")
    });
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    const QStringList allowedTriggers{
        QStringLiteral("app-opened"), QStringLiteral("workspace-entered"),
        QStringLiteral("file-imported"), QStringLiteral("manual-review")
    };
    const QStringList allowedActions{
        QStringLiteral("notification-preview"), QStringLiteral("workspace-shortcut"),
        QStringLiteral("checkpoint-preview")
    };

    const auto appendRule = [table](const QJsonObject &rule) {
        const int row = table->rowCount();
        table->insertRow(row);
        const QStringList values{
            rule.value(QStringLiteral("name")).toString(),
            rule.value(QStringLiteral("trigger")).toString(),
            rule.value(QStringLiteral("action")).toString(),
            rule.value(QStringLiteral("enabled")).toBool() ? QStringLiteral("Включено") : QStringLiteral("Пауза")
        };
        for (int column = 0; column < values.size(); ++column) {
            auto *cell = new QTableWidgetItem(values.at(column));
            if (column == 0) cell->setData(Qt::UserRole, QJsonDocument(rule).toJson(QJsonDocument::Compact));
            table->setItem(row, column, cell);
        }
    };

    for (const QJsonValue &value : state.value(QStringLiteral("rules")).toArray()) {
        if (!value.isObject()) continue;
        const QJsonObject rule = value.toObject();
        if (!allowedTriggers.contains(rule.value(QStringLiteral("trigger")).toString())
            || !allowedActions.contains(rule.value(QStringLiteral("action")).toString())
            || rule.value(QStringLiteral("name")).toString().trimmed().isEmpty()) continue;
        appendRule(rule);
    }

    auto *actions = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("Создать правило"), dialog);
    auto *dryRun = new QPushButton(QStringLiteral("Dry-run выбранного"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Удалить"), dialog);
    auto *save = new QPushButton(QStringLiteral("Сохранить правила"), dialog);
    add->setEnabled(stateLoaded);
    remove->setEnabled(stateLoaded);
    save->setEnabled(stateLoaded);
    actions->addWidget(add);
    actions->addWidget(dryRun);
    actions->addWidget(remove);
    actions->addStretch();
    actions->addWidget(save);

    QObject::connect(add, &QPushButton::clicked, dialog,
        [table, allowedTriggers, allowedActions, dialog, appName, appendRule] {
            QDialog form(dialog);
            form.setWindowTitle(QStringLiteral("Новое правило · Gloverty"));
            auto *formLayout = new QFormLayout(&form);
            auto *name = new QLineEdit(&form);
            name->setMaxLength(80);
            auto *trigger = new QComboBox(&form);
            trigger->addItems(allowedTriggers);
            auto *action = new QComboBox(&form);
            action->addItems(allowedActions);
            auto *enabled = new QCheckBox(QStringLiteral("Включено в локальном плане"), &form);
            enabled->setChecked(true);
            formLayout->addRow(QStringLiteral("Название"), name);
            formLayout->addRow(QStringLiteral("Триггер"), trigger);
            formLayout->addRow(QStringLiteral("Действие"), action);
            formLayout->addRow(QString(), enabled);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &form);
            QObject::connect(buttons, &QDialogButtonBox::accepted, &form, &QDialog::accept);
            QObject::connect(buttons, &QDialogButtonBox::rejected, &form, &QDialog::reject);
            formLayout->addRow(buttons);
            if (form.exec() != QDialog::Accepted) return;
            const QString label = name->text().trimmed();
            if (label.isEmpty() || table->rowCount() >= 500) {
                showError(dialog, appName, QStringLiteral("Название обязательно; максимум 500 правил."));
                return;
            }
            appendRule({
                {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                {QStringLiteral("name"), label},
                {QStringLiteral("trigger"), trigger->currentText()},
                {QStringLiteral("action"), action->currentText()},
                {QStringLiteral("enabled"), enabled->isChecked()},
                {QStringLiteral("execution"), QStringLiteral("dry-run-only")}
            });
        });

    QObject::connect(dryRun, &QPushButton::clicked, dialog, [table, dialog] {
        const int row = table->currentRow();
        if (row < 0) return;
        const QJsonObject rule = QJsonDocument::fromJson(table->item(row, 0)->data(Qt::UserRole).toByteArray()).object();
        QMessageBox::information(dialog, QStringLiteral("Gloverty · Dry-run"),
            QStringLiteral("Правило: %1\nТриггер: %2\nДействие: %3\n\nНикакая команда не запускалась. Планировщик и исполнитель остаются отдельной стадией.")
                .arg(rule.value(QStringLiteral("name")).toString(),
                     rule.value(QStringLiteral("trigger")).toString(),
                     rule.value(QStringLiteral("action")).toString()));
    });
    QObject::connect(remove, &QPushButton::clicked, dialog, [table] {
        if (table->currentRow() >= 0) table->removeRow(table->currentRow());
    });
    QObject::connect(save, &QPushButton::clicked, dialog, [table, path, dialog, appName] {
        QJsonArray rules;
        for (int row = 0; row < table->rowCount(); ++row)
            rules.append(QJsonDocument::fromJson(table->item(row, 0)->data(Qt::UserRole).toByteArray()).object());
        QJsonObject document = emptyState(QStringLiteral("dak.gloverty.rules.v1"));
        document.insert(QStringLiteral("rules"), rules);
        QString saveError;
        if (!saveState(path, document, &saveError)) showError(dialog, appName, saveError);
        else QMessageBox::information(dialog, appName, QStringLiteral("Правила сохранены. Выполнение не запускалось."));
    });

    layout->addWidget(table, 1);
    layout->addLayout(actions);
    dialog->show();
}

void openPo(const QString &appName, const QString &repositoryRoot, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeDialog(appName,
        QStringLiteral("Поиск по разрешённым действиям DAK и защищённые внешние ссылки. Никакого shell-выполнения или автоматической навигации."),
        parent, &layout);

    auto *search = new QLineEdit(dialog);
    search->setPlaceholderText(QStringLiteral("Поиск: Kavun, журнал, transfer, workspace…"));
    search->setClearButtonEnabled(true);
    auto *commands = new QListWidget(dialog);
    const QList<QPair<QString, QString>> builtIns{
        {QStringLiteral("app.kavun"), QStringLiteral("Открыть Kavun · локальная фототека")},
        {QStringLiteral("app.kabon"), QStringLiteral("Открыть Ka-bon · журнал финансов")},
        {QStringLiteral("app.gloverty"), QStringLiteral("Открыть Gloverty · правила")},
        {QStringLiteral("app.illidia"), QStringLiteral("Открыть Illidia · игровая библиотека")},
        {QStringLiteral("app.unify"), QStringLiteral("Открыть Unify · перенос данных")},
        {QStringLiteral("system.status"), QStringLiteral("Показать состояние приложения DAK")}
    };
    for (const auto &command : builtIns) {
        auto *item = new QListWidgetItem(command.second, commands);
        item->setData(Qt::UserRole, command.first);
    }

    auto *linkTitle = new QLineEdit(dialog);
    linkTitle->setPlaceholderText(QStringLiteral("Название внешней ссылки"));
    auto *url = new QLineEdit(dialog);
    url->setPlaceholderText(QStringLiteral("https://example.com"));
    auto *permission = new QComboBox(dialog);
    permission->addItem(QStringLiteral("Всегда спрашивать"), QStringLiteral("ask"));
    permission->addItem(QStringLiteral("Разрешить открытие"), QStringLiteral("allow"));
    permission->addItem(QStringLiteral("Запретить открытие"), QStringLiteral("deny"));
    auto *session = new QComboBox(dialog);
    session->addItem(QStringLiteral("Обычная сессия"), QStringLiteral("normal"));
    session->addItem(QStringLiteral("Частная (только метка)"), QStringLiteral("private"));
    auto *addLink = new QPushButton(QStringLiteral("Сохранить ссылку"), dialog);
    auto *openLink = new QPushButton(QStringLiteral("Открыть выбранную ссылку…"), dialog);

    const QString path = stateFile(QStringLiteral("po"));
    QJsonObject state;
    QString error;
    const bool stateLoaded = loadState(path, QStringLiteral("dak.po.compass.v1"), &state, &error);
    if (!stateLoaded)
        showError(dialog, appName, error);
    auto *links = new QListWidget(dialog);
    for (const QJsonValue &value : state.value(QStringLiteral("links")).toArray()) {
        if (!value.isObject()) continue;
        const QJsonObject link = value.toObject();
        const QString address = link.value(QStringLiteral("url")).toString();
        const QString policy = link.value(QStringLiteral("permission")).toString();
        if (!validHttpUrl(address) || !QStringList{QStringLiteral("ask"), QStringLiteral("allow"), QStringLiteral("deny")}.contains(policy)) continue;
        addRecord(links, link, link.value(QStringLiteral("title")).toString() + QStringLiteral("  ·  ") + address
            + QStringLiteral("  ·  ") + policy);
    }

    QObject::connect(search, &QLineEdit::textChanged, dialog, [commands](const QString &query) {
        const QString needle = query.trimmed().toCaseFolded();
        for (int i = 0; i < commands->count(); ++i)
            commands->item(i)->setHidden(!commands->item(i)->text().toCaseFolded().contains(needle));
    });
    QObject::connect(commands, &QListWidget::itemDoubleClicked, dialog,
        [commands, dialog, parent, appName, repositoryRoot](QListWidgetItem *item) {
            const QString command = item ? item->data(Qt::UserRole).toString() : QString();
            const QMap<QString, QString> appIds{
                {QStringLiteral("app.kavun"), QStringLiteral("kavun")},
                {QStringLiteral("app.kabon"), QStringLiteral("kabon")},
                {QStringLiteral("app.gloverty"), QStringLiteral("gloverty")},
                {QStringLiteral("app.illidia"), QStringLiteral("illidia")},
                {QStringLiteral("app.unify"), QStringLiteral("unify")}
            };
            if (command == QStringLiteral("system.status")) {
                QMessageBox::information(dialog, appName,
                    QStringLiteral("Po registry: local command index is ready; privileged operations are unavailable."));
                return;
            }
            const QString target = appIds.value(command);
            if (target.isEmpty()) return;
            dialog->close();
            const QString targetAction = target == QStringLiteral("illidia")
                ? QStringLiteral("gaming-center") : QStringLiteral("native-product");
            NativeApps::open(targetAction, target, target, repositoryRoot, parent);
        });
    QObject::connect(addLink, &QPushButton::clicked, dialog,
        [links, linkTitle, url, permission, session, dialog, appName] {
            const QString address = url->text().trimmed();
            const QString title = linkTitle->text().trimmed();
            if (!validHttpUrl(address) || title.isEmpty() || title.size() > 120) {
                showError(dialog, appName, QStringLiteral("Введите название и корректный HTTP(S)-адрес без логина, пароля и нестандартного порта."));
                return;
            }
            if (links->count() >= 500) {
                showError(dialog, appName, QStringLiteral("Хранится не более 500 ссылок."));
                return;
            }
            QJsonObject link{
                {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                {QStringLiteral("title"), title},
                {QStringLiteral("url"), address},
                {QStringLiteral("permission"), permission->currentData().toString()},
                {QStringLiteral("session"), session->currentData().toString()},
                {QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}
            };
            addRecord(links, link, title + QStringLiteral("  ·  ") + address
                + QStringLiteral("  ·  ") + permission->currentData().toString());
            linkTitle->clear();
            url->clear();
        });
    QObject::connect(openLink, &QPushButton::clicked, dialog, [links, dialog, appName] {
        const QJsonObject link = itemObject(links->currentItem());
        if (link.isEmpty()) return;
        const QString policy = link.value(QStringLiteral("permission")).toString();
        if (policy == QStringLiteral("deny")) {
            showError(dialog, appName, QStringLiteral("Для этой ссылки сохранён запрет."));
            return;
        }
        if (policy == QStringLiteral("ask")
            && QMessageBox::question(dialog, appName, QStringLiteral("Открыть внешнюю ссылку?"))
                != QMessageBox::Yes) return;
        if (link.value(QStringLiteral("session")).toString() == QStringLiteral("private")
            && QMessageBox::warning(dialog, appName,
                QStringLiteral("Сохранена метка private, но системный браузер не гарантирует частную сессию. Продолжить?"),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        const QUrl target(link.value(QStringLiteral("url")).toString());
        if (!validHttpUrl(target.toString()) || !QDesktopServices::openUrl(target))
            showError(dialog, appName, QStringLiteral("Системный браузер не смог открыть выбранный адрес."));
    });

    auto *save = new QPushButton(QStringLiteral("Сохранить ссылки"), dialog);
    addLink->setEnabled(stateLoaded);
    save->setEnabled(stateLoaded);
    QObject::connect(save, &QPushButton::clicked, dialog, [links, path, dialog, appName] {
        QJsonArray rows;
        for (int i = 0; i < links->count(); ++i) rows.append(itemObject(links->item(i)));
        QJsonObject document = emptyState(QStringLiteral("dak.po.compass.v1"));
        document.insert(QStringLiteral("links"), rows);
        QString saveError;
        if (!saveState(path, document, &saveError)) showError(dialog, appName, saveError);
        else QMessageBox::information(dialog, appName, QStringLiteral("Список ссылок сохранён локально."));
    });

    layout->addWidget(search);
    layout->addWidget(commands, 1);
    layout->addWidget(new QLabel(QStringLiteral("ЗАКЛАДКИ И РАЗРЕШЕНИЯ"), dialog));
    layout->addWidget(links, 1);
    auto *linkForm = new QFormLayout;
    linkForm->addRow(QStringLiteral("Название"), linkTitle);
    linkForm->addRow(QStringLiteral("Адрес"), url);
    linkForm->addRow(QStringLiteral("Политика"), permission);
    linkForm->addRow(QStringLiteral("Сессия"), session);
    layout->addLayout(linkForm);
    auto *linkActions = new QHBoxLayout;
    linkActions->addWidget(addLink);
    linkActions->addWidget(openLink);
    linkActions->addWidget(save);
    layout->addLayout(linkActions);
    dialog->show();
}

bool validateTransfer(const QJsonObject &package, QString *error)
{
    if (error == nullptr) return false;
    error->clear();
    if (package.value(QStringLiteral("schema")).toString() != QStringLiteral("unify.transfer.v1")) {
        *error = QStringLiteral("Unsupported transfer schema.");
        return false;
    }
    const QDateTime created = QDateTime::fromString(
        package.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
    if (!created.isValid()) {
        *error = QStringLiteral("Transfer timestamp is invalid.");
        return false;
    }
    const QJsonValue tabsValue = package.value(QStringLiteral("tabs"));
    const QJsonValue clipsValue = package.value(QStringLiteral("clips"));
    if (!tabsValue.isArray() || tabsValue.toArray().size() > 1000
        || !clipsValue.isArray() || clipsValue.toArray().size() > 100) {
        *error = QStringLiteral("Transfer package exceeds tab or clip count limits.");
        return false;
    }
    for (const QJsonValue &value : tabsValue.toArray()) {
        if (!value.isObject()) {
            *error = QStringLiteral("A tab record is not an object.");
            return false;
        }
        const QJsonObject tab = value.toObject();
        const QString url = tab.value(QStringLiteral("url")).toString();
        if (!validHttpUrl(url)
            || tab.value(QStringLiteral("title")).toString().size() > 500) {
            *error = QStringLiteral("A tab contains an invalid URL or title.");
            return false;
        }
    }
    static const QRegularExpression dataPattern(QStringLiteral("^data:[^;]+;base64,"));
    for (const QJsonValue &value : clipsValue.toArray()) {
        if (!value.isObject()) {
            *error = QStringLiteral("A clip record is not an object.");
            return false;
        }
        const QJsonObject clip = value.toObject();
        const QString name = clip.value(QStringLiteral("name")).toString();
        const QString mime = clip.value(QStringLiteral("mime")).toString();
        const QString data = clip.value(QStringLiteral("dataUrl")).toString();
        if (name.isEmpty() || name.size() > 500 || mime.isEmpty() || mime.size() > 128
            || data.size() > kMaximumClipDataLength || !dataPattern.match(data).hasMatch()) {
            *error = QStringLiteral("A clip exceeds its metadata or payload limits.");
            return false;
        }
    }
    const QJsonValue settingsValue = package.value(QStringLiteral("settings"));
    if (!settingsValue.isUndefined() && !settingsValue.isObject()) {
        *error = QStringLiteral("Transfer settings must be an object.");
        return false;
    }
    if (settingsValue.isObject()) {
        const QJsonObject settings = settingsValue.toObject();
        for (const QString &booleanKey : {QStringLiteral("reduceMotion"), QStringLiteral("doNotDisturb"), QStringLiteral("trackerProtection")}) {
            if (settings.contains(booleanKey) && !settings.value(booleanKey).isBool()) {
                *error = QStringLiteral("Boolean settings must contain boolean values.");
                return false;
            }
        }
        const QStringList allowed{
            QStringLiteral("reduceMotion"), QStringLiteral("doNotDisturb"),
            QStringLiteral("trackerProtection"), QStringLiteral("volumePrefs")
        };
        for (auto it = settings.cbegin(); it != settings.cend(); ++it) {
            if (!allowed.contains(it.key())) {
                *error = QStringLiteral("Transfer contains an unsupported settings field.");
                return false;
            }
        }
        if (settings.contains(QStringLiteral("volumePrefs"))) {
            const QJsonValue volumeValue = settings.value(QStringLiteral("volumePrefs"));
            if (!volumeValue.isObject() || volumeValue.toObject().size() > 128) {
                *error = QStringLiteral("Invalid volume preferences.");
                return false;
            }
            const QJsonObject volumePrefs = volumeValue.toObject();
            for (auto it = volumePrefs.cbegin(); it != volumePrefs.cend(); ++it) {
                if (!it.value().isDouble() || it.value().toInt(-1) < 0 || it.value().toInt(-1) > 100) {
                    *error = QStringLiteral("Volume values must be integers from 0 to 100.");
                    return false;
                }
            }
        }
    }
    return true;
}

void openUnify(const QString &appName, QWidget *parent)
{
    QVBoxLayout *layout = nullptr;
    auto *dialog = makeDialog(appName,
        QStringLiteral("Ручной перенос вкладок и метаданных через выбранный JSON-файл. Импорт не запускает ссылки и не включает фоновую синхронизацию."),
        parent, &layout);

    const QString path = stateFile(QStringLiteral("unify"));
    QJsonObject state;
    QString error;
    const bool stateLoaded = loadState(path, QStringLiteral("dak.unify.workspace.v1"), &state, &error,
                                      kMaximumTransferBytes);
    if (!stateLoaded)
        showError(dialog, appName, error);

    auto *tabs = new QListWidget(dialog);
    tabs->setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto clipRecords = std::make_shared<QJsonArray>(state.value(QStringLiteral("clips")).toArray());
    for (const QJsonValue &value : state.value(QStringLiteral("tabs")).toArray()) {
        if (!value.isObject()) continue;
        const QJsonObject tab = value.toObject();
        if (!validHttpUrl(tab.value(QStringLiteral("url")).toString())) continue;
        addRecord(tabs, tab, tab.value(QStringLiteral("title")).toString()
            + QStringLiteral("  ·  ") + tab.value(QStringLiteral("url")).toString());
    }

    auto *add = new QPushButton(QStringLiteral("Добавить вкладку"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Удалить выбранное"), dialog);
    auto *import = new QPushButton(QStringLiteral("Импорт пакета…"), dialog);
    auto *export = new QPushButton(QStringLiteral("Экспорт пакета…"), dialog);
    auto *save = new QPushButton(QStringLiteral("Сохранить локально"), dialog);
    add->setEnabled(stateLoaded);
    remove->setEnabled(stateLoaded);
    import->setEnabled(stateLoaded);
    export->setEnabled(stateLoaded);
    save->setEnabled(stateLoaded);
    auto *status = new QLabel(QStringLiteral("Вкладки: %1  ·  Медиа-вложения: %2")
        .arg(tabs->count()).arg(state.value(QStringLiteral("clips")).toArray().size()), dialog);
    status->setObjectName(QStringLiteral("muted"));

    QObject::connect(add, &QPushButton::clicked, dialog, [tabs, status, dialog, appName] {
        QDialog form(dialog);
        form.setWindowTitle(QStringLiteral("Добавить ссылку в Unify"));
        auto *formLayout = new QFormLayout(&form);
        auto *title = new QLineEdit(&form);
        auto *url = new QLineEdit(&form);
        url->setPlaceholderText(QStringLiteral("https://example.com"));
        formLayout->addRow(QStringLiteral("Заголовок"), title);
        formLayout->addRow(QStringLiteral("URL"), url);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &form);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &form, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &form, &QDialog::reject);
        formLayout->addRow(buttons);
        if (form.exec() != QDialog::Accepted) return;
        const QString address = url->text().trimmed();
        const QString label = title->text().trimmed();
        if (!validHttpUrl(address) || label.isEmpty() || label.size() > 500 || tabs->count() >= 1000) {
            showError(dialog, appName, QStringLiteral("Требуется корректный HTTP(S)-адрес и заголовок; максимум 1000 вкладок."));
            return;
        }
        addRecord(tabs, {
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("title"), label},
            {QStringLiteral("url"), address},
            {QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}
        }, label + QStringLiteral("  ·  ") + address);
        status->setText(QStringLiteral("Вкладки: %1  ·  Медиа-вложения: 0").arg(tabs->count()));
    });

    QObject::connect(remove, &QPushButton::clicked, dialog, [tabs, status] {
        const auto selected = tabs->selectedItems();
        for (QListWidgetItem *item : selected) delete tabs->takeItem(tabs->row(item));
        status->setText(QStringLiteral("Вкладки: %1  ·  Медиа-вложения: 0").arg(tabs->count()));
    });

    QObject::connect(import, &QPushButton::clicked, dialog,
        [tabs, status, dialog, appName, path] {
            const QString filename = QFileDialog::getOpenFileName(
                dialog, QStringLiteral("Импорт пакета Unify"), QDir::homePath(),
                QStringLiteral("Unify transfer (*.json)"));
            if (filename.isEmpty()) return;
            QFile file(filename);
            if (!file.open(QIODevice::ReadOnly) || file.size() < 1 || file.size() > kMaximumTransferBytes) {
                showError(dialog, appName, QStringLiteral("Пакет недоступен или превышает 20 MiB."));
                return;
            }
            const QByteArray payload = file.read(kMaximumTransferBytes + 1);
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                showError(dialog, appName, QStringLiteral("Некорректный JSON: %1").arg(parseError.errorString()));
                return;
            }
            QString validationError;
            const QJsonObject package = document.object();
            if (!validateTransfer(package, &validationError)) {
                showError(dialog, appName, validationError);
                return;
            }
            QSet<QString> existingUrls;
            for (int i = 0; i < tabs->count(); ++i)
                existingUrls.insert(itemObject(tabs->item(i)).value(QStringLiteral("url")).toString());
            int added = 0;
            for (const QJsonValue &value : package.value(QStringLiteral("tabs")).toArray()) {
                const QJsonObject tab = value.toObject();
                const QString address = tab.value(QStringLiteral("url")).toString();
                if (existingUrls.contains(address) || tabs->count() >= 1000) continue;
                existingUrls.insert(address);
                addRecord(tabs, tab, tab.value(QStringLiteral("title")).toString()
                    + QStringLiteral("  ·  ") + address);
                ++added;
            }
            QJsonObject local = emptyState(QStringLiteral("dak.unify.workspace.v1"));
            QJsonArray rows;
            for (int i = 0; i < tabs->count(); ++i) rows.append(itemObject(tabs->item(i)));
            local.insert(QStringLiteral("tabs"), rows);
            *clipRecords = package.value(QStringLiteral("clips")).toArray();
            local.insert(QStringLiteral("clips"), *clipRecords);
            local.insert(QStringLiteral("settings"), package.value(QStringLiteral("settings")).toObject());
            QString saveError;
            if (!saveState(path, local, &saveError, kMaximumTransferBytes)) {
                showError(dialog, appName, saveError);
                return;
            }
            status->setText(QStringLiteral("Добавлено вкладок: %1  ·  Вложений: %2 · ссылки не открывались.")
                .arg(added).arg(package.value(QStringLiteral("clips")).toArray().size()));
        });

    QObject::connect(export, &QPushButton::clicked, dialog, [tabs, clipRecords, dialog, appName] {
        QJsonArray rows;
        for (int i = 0; i < tabs->count(); ++i) rows.append(itemObject(tabs->item(i)));
        QJsonObject package{
            {QStringLiteral("schema"), QStringLiteral("unify.transfer.v1")},
            {QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {QStringLiteral("tabs"), rows},
            {QStringLiteral("clips"), *clipRecords},
            {QStringLiteral("settings"), QJsonObject{}}
        };
        const QByteArray payload = QJsonDocument(package).toJson(QJsonDocument::Indented);
        if (payload.size() > kMaximumTransferBytes) {
            showError(dialog, appName, QStringLiteral("Экспорт превышает ограничение 20 MiB."));
            return;
        }
        const QString filename = QFileDialog::getSaveFileName(
            dialog, QStringLiteral("Экспорт пакета Unify"), QStringLiteral("unify-transfer.json"),
            QStringLiteral("Unify transfer (*.json)"));
        if (filename.isEmpty()) return;
        QSaveFile file(filename);
        if (!file.open(QIODevice::WriteOnly)
            || file.write(payload) != payload.size() || !file.commit()) {
            showError(dialog, appName, QStringLiteral("Не удалось создать пакет: %1").arg(file.errorString()));
            return;
        }
        QMessageBox::information(dialog, appName, QStringLiteral("Пакет создан. На другом устройстве его нужно импортировать вручную."));
    });

    QObject::connect(save, &QPushButton::clicked, dialog, [tabs, clipRecords, path, dialog, appName] {
        QJsonArray rows;
        for (int i = 0; i < tabs->count(); ++i) rows.append(itemObject(tabs->item(i)));
        QJsonObject document = emptyState(QStringLiteral("dak.unify.workspace.v1"));
        document.insert(QStringLiteral("tabs"), rows);
        document.insert(QStringLiteral("clips"), *clipRecords);
        document.insert(QStringLiteral("settings"), QJsonObject{});
        QString saveError;
        if (!saveState(path, document, &saveError)) showError(dialog, appName, saveError);
        else QMessageBox::information(dialog, appName, QStringLiteral("Локальная очередь Unify сохранена."));
    });

    layout->addWidget(status);
    layout->addWidget(tabs, 1);
    auto *actions = new QHBoxLayout;
    actions->addWidget(add);
    actions->addWidget(remove);
    actions->addStretch();
    actions->addWidget(import);
    actions->addWidget(export);
    actions->addWidget(save);
    layout->addLayout(actions);
    dialog->show();
}
} // namespace

bool NativeProductPanels::handles(const QString &appId) noexcept
{
    return appId == QStringLiteral("kavun")
        || appId == QStringLiteral("kabon")
        || appId == QStringLiteral("gloverty")
        || appId == QStringLiteral("po")
        || appId == QStringLiteral("unify");
}

void NativeProductPanels::open(const QString &appId, const QString &appName,
                               const QString &repositoryRoot, QWidget *parent)
{
    Q_UNUSED(repositoryRoot);
    if (appId == QStringLiteral("kavun")) {
        openKavun(appName, parent);
    } else if (appId == QStringLiteral("kabon")) {
        openKabon(appName, parent);
    } else if (appId == QStringLiteral("gloverty")) {
        openGloverty(appName, parent);
    } else if (appId == QStringLiteral("po")) {
        openPo(appName, repositoryRoot, parent);
    } else if (appId == QStringLiteral("unify")) {
        openUnify(appName, parent);
    }
}
