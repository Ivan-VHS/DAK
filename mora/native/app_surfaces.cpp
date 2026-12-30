#include "app_surfaces.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QImageReader>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextBrowser>
#include <QTransform>
#include <QVBoxLayout>
#include <QUuid>
#include <QVariant>
#include <QWidget>
#include <QPainter>
#include <QPaintEvent>
#include <QtMath>

#ifdef DAK_HAS_QT_MULTIMEDIA
#include <QAudioDevice>
#include <QMediaDevices>
#endif

#include <algorithm>
#include <cmath>

namespace DakAppSurfaces {
namespace {

constexpr auto kKabonSchema = "dak.kabon.ledger.v1";
constexpr auto kGlovertySchema = "dak.gloverty.automation.v1";
constexpr auto kIllidiaSchema = "dak.illidia.library.v1";
constexpr auto kUnifySchema = "dak.unify.device-register.v1";
constexpr auto kKavunSchema = "dak.kavun.library.v1";

QString dataDirectory()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (path.isEmpty()) {
        path = QDir::home().filePath(QStringLiteral(".local/share/dak/mora"));
    } else {
        path = QDir(path).filePath(QStringLiteral("mora"));
    }
    QDir().mkpath(path);
    return path;
}

QString dataPath(const QString& fileName)
{
    return QDir(dataDirectory()).filePath(fileName);
}

QJsonObject loadStore(const QString& fileName, const QString& schema,
                      bool* valid, QString* error)
{
    if (valid) *valid = false;
    if (error) error->clear();

    const QString path = dataPath(fileName);
    QFile file(path);
    if (!file.exists()) {
        if (valid) *valid = true;
        return {{QStringLiteral("schema"), schema},
                {QStringLiteral("version"), 1}};
    }
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Не удалось прочитать локальный файл: %1")
            .arg(file.errorString());
        return {};
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("Файл локальных данных повреждён; исходник сохранён без изменений.");
        return {};
    }
    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("schema")).toString() != schema
        || object.value(QStringLiteral("version")).toInt() != 1) {
        if (error) *error = QStringLiteral("Версия локальных данных не поддерживается; файл не перезаписан.");
        return {};
    }
    if (valid) *valid = true;
    return object;
}

bool saveStore(const QString& fileName, const QJsonObject& object, QString* error)
{
    QSaveFile file(dataPath(fileName));
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = QStringLiteral("Не удалось открыть атомарную запись: %1")
            .arg(file.errorString());
        return false;
    }
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        if (error) *error = QStringLiteral("Не удалось записать весь файл: %1")
            .arg(file.errorString());
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = QStringLiteral("Не удалось зафиксировать файл: %1")
            .arg(file.errorString());
        return false;
    }
    if (error) error->clear();
    return true;
}

QLabel* textLabel(const QString& text, const QString& role = {})
{
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    if (!role.isEmpty()) label->setProperty("dakRole", role);
    return label;
}

QFrame* surfaceCard(QVBoxLayout* layout, const QString& title = {})
{
    auto* frame = new QFrame;
    frame->setFrameShape(QFrame::StyledPanel);
    frame->setObjectName(QStringLiteral("dak-app-card"));
    auto* column = new QVBoxLayout(frame);
    column->setContentsMargins(14, 12, 14, 12);
    column->setSpacing(9);
    if (!title.isEmpty()) {
        auto* heading = textLabel(title);
        heading->setObjectName(QStringLiteral("dak-app-card-title"));
        column->addWidget(heading);
    }
    layout->addWidget(frame);
    return frame;
}

QVBoxLayout* cardLayout(QFrame* card)
{
    return qobject_cast<QVBoxLayout*>(card->layout());
}

QPushButton* actionButton(const QString& title, QWidget* parent)
{
    auto* button = new QPushButton(title, parent);
    button->setMinimumHeight(38);
    return button;
}

void setStatus(QLabel* target, const QString& text)
{
    if (target) target->setText(text);
}

QString money(qint64 minorUnits)
{
    const double value = static_cast<double>(minorUnits) / 100.0;
    return QStringLiteral("₴ %1").arg(QLocale(QLocale::Ukrainian, QLocale::Ukraine)
        .toString(value, 'f', 2));
}

qint64 toMinorUnits(double amount)
{
    return qRound64(amount * 100.0);
}

QDoubleSpinBox* amountInput(QWidget* parent)
{
    auto* input = new QDoubleSpinBox(parent);
    input->setRange(0.01, 100000000.0);
    input->setDecimals(2);
    input->setSingleStep(10.0);
    input->setPrefix(QStringLiteral("₴ "));
    input->setMinimumWidth(130);
    return input;
}

QWidget* makeRoot(const QString& id, QVBoxLayout* outer, QWidget* owner)
{
    auto* root = new QWidget(owner);
    root->setObjectName(QStringLiteral("dak-app-surface-") + id);
    auto* column = new QVBoxLayout(root);
    column->setContentsMargins(0, 2, 0, 0);
    column->setSpacing(12);
    outer->addWidget(root, 1);
    return root;
}

QVBoxLayout* rootLayout(QWidget* root)
{
    return qobject_cast<QVBoxLayout*>(root->layout());
}

void addNotice(QVBoxLayout* layout, const QString& text, const QString& objectName)
{
    auto* notice = textLabel(text);
    notice->setObjectName(objectName);
    layout->addWidget(notice);
}

QTableWidget* makeTable(QWidget* parent, const QStringList& columns)
{
    auto* table = new QTableWidget(parent);
    table->setColumnCount(columns.size());
    table->setHorizontalHeaderLabels(columns);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setMinimumHeight(170);
    return table;
}

void showStoreError(QLabel* status, const QString& error)
{
    setStatus(status, error.isEmpty()
        ? QStringLiteral("Локальное хранилище недоступно.")
        : error);
}

void buildCockos(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("cockos"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("COCKOS · СИСТЕМНЫЕ АУДИОУСТРОЙСТВА"),
              QStringLiteral("cockos-kicker"));

    auto* summary = surfaceCard(column, QStringLiteral("Системный аудиоконтур"));
    auto* summaryLayout = cardLayout(summary);
    summaryLayout->addWidget(textLabel(
        QStringLiteral("Cockos отвечает за обзор входов и выходов аудиосистемы. "
                       "Создание музыки, запись дорожек, эффекты и микширование остаются в VentuSample.")));
    auto* status = textLabel(QStringLiteral("Чтение списка аудиоустройств…"));
    status->setObjectName(QStringLiteral("cockos-status"));
    summaryLayout->addWidget(status);

    auto* devicesCard = surfaceCard(column, QStringLiteral("Устройства воспроизведения и записи"));
    auto* devicesLayout = cardLayout(devicesCard);
    auto* lists = new QGridLayout;
    auto* outputs = new QListWidget(devicesCard);
    auto* inputs = new QListWidget(devicesCard);
    outputs->setObjectName(QStringLiteral("cockos-output-devices"));
    inputs->setObjectName(QStringLiteral("cockos-input-devices"));
    auto* outputColumn = new QVBoxLayout;
    auto* inputColumn = new QVBoxLayout;
    outputColumn->addWidget(textLabel(QStringLiteral("ВЫХОДЫ")));
    outputColumn->addWidget(outputs);
    inputColumn->addWidget(textLabel(QStringLiteral("ВХОДЫ")));
    inputColumn->addWidget(inputs);
    lists->addLayout(outputColumn, 0, 0);
    lists->addLayout(inputColumn, 0, 1);
    devicesLayout->addLayout(lists);
    auto* refresh = actionButton(QStringLiteral("Обновить список"), devicesCard);
    devicesLayout->addWidget(refresh);

#ifdef DAK_HAS_QT_MULTIMEDIA
    auto* provider = new QMediaDevices(owner);
    auto refreshDevices = [outputs, inputs, status]() {
        outputs->clear();
        inputs->clear();
        const auto outputDevices = QMediaDevices::audioOutputs();
        const auto inputDevices = QMediaDevices::audioInputs();
        for (const QAudioDevice& device : outputDevices) {
            const QString suffix = device.isDefault() ? QStringLiteral(" · по умолчанию") : QString{};
            auto* item = new QListWidgetItem(device.description() + suffix, outputs);
            item->setToolTip(QString::fromUtf8(device.id()));
        }
        for (const QAudioDevice& device : inputDevices) {
            const QString suffix = device.isDefault() ? QStringLiteral(" · по умолчанию") : QString{};
            auto* item = new QListWidgetItem(device.description() + suffix, inputs);
            item->setToolTip(QString::fromUtf8(device.id()));
        }
        setStatus(status, QStringLiteral("Данные получены от Qt Multimedia · выходов: %1 · входов: %2 · режим read-only.")
            .arg(outputDevices.size()).arg(inputDevices.size()));
        if (outputDevices.isEmpty() && inputDevices.isEmpty()) {
            setStatus(status, QStringLiteral("Системный аудиопровайдер доступен, но устройств не обнаружено."));
        }
    };
    QObject::connect(refresh, &QPushButton::clicked, owner, refreshDevices);
    QObject::connect(provider, &QMediaDevices::audioOutputsChanged, owner, refreshDevices);
    QObject::connect(provider, &QMediaDevices::audioInputsChanged, owner, refreshDevices);
    refreshDevices();
#else
    status->setText(QStringLiteral(
        "Qt Multimedia не установлен: нативный список устройств недоступен в этой сборке. "
        "Здесь нет фиктивных ползунков громкости или имитации записи."));
    refresh->setEnabled(false);
#endif

    addNotice(column, QStringLiteral(
        "Cockos не меняет системную громкость и маршрутизацию без отдельного DAK audio-provider. "
        "Список устройств — только инвентаризация; потоковый движок и операции с драйверами не заявлены."),
        QStringLiteral("cockos-boundary"));
    column->addStretch(1);
}

void buildKavun(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("kavun"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("KAVUN · ЛОКАЛЬНАЯ ФОТОБИБЛИОТЕКА"),
              QStringLiteral("kavun-kicker"));

    auto* toolbar = new QHBoxLayout;
    auto* folderButton = actionButton(QStringLiteral("Выбрать папку"), root);
    folderButton->setObjectName(QStringLiteral("kavun-open-folder"));
    auto* favouriteButton = actionButton(QStringLiteral("В избранное"), root);
    favouriteButton->setObjectName(QStringLiteral("kavun-favourite"));
    auto* rotateButton = actionButton(QStringLiteral("Повернуть просмотр"), root);
    rotateButton->setObjectName(QStringLiteral("kavun-rotate"));
    toolbar->addWidget(folderButton);
    toolbar->addWidget(favouriteButton);
    toolbar->addWidget(rotateButton);
    toolbar->addStretch(1);
    column->addLayout(toolbar);

    auto* body = new QGridLayout;
    auto* gallery = new QListWidget(root);
    gallery->setObjectName(QStringLiteral("kavun-gallery"));
    gallery->setViewMode(QListView::IconMode);
    gallery->setIconSize(QSize(112, 92));
    gallery->setGridSize(QSize(144, 134));
    gallery->setResizeMode(QListView::Adjust);
    gallery->setMovement(QListView::Static);
    gallery->setSelectionMode(QAbstractItemView::SingleSelection);
    gallery->setMinimumWidth(290);
    auto* preview = textLabel(QStringLiteral("Выберите папку с фотографиями."));
    preview->setObjectName(QStringLiteral("kavun-preview"));
    preview->setAlignment(Qt::AlignCenter);
    preview->setMinimumSize(280, 250);
    preview->setProperty("dakRole", QStringLiteral("media-preview"));
    preview->setWordWrap(true);
    body->addWidget(gallery, 0, 0);
    body->addWidget(preview, 0, 1);
    body->setColumnStretch(0, 2);
    body->setColumnStretch(1, 3);
    column->addLayout(body, 1);

    auto* status = textLabel(QStringLiteral("Изображения остаются на диске; оригиналы не изменяются."));
    status->setObjectName(QStringLiteral("kavun-status"));
    column->addWidget(status);

    bool storeValid = false;
    QString storeError;
    QJsonObject store = loadStore(QStringLiteral("kavun.json"), kKavunSchema, &storeValid, &storeError);
    QSet<QString> favourites;
    for (const QJsonValue& value : store.value(QStringLiteral("favourites")).toArray()) {
        if (value.isString()) favourites.insert(value.toString());
    }
    if (!storeValid) {
        showStoreError(status, storeError);
        folderButton->setEnabled(false);
        favouriteButton->setEnabled(false);
        rotateButton->setEnabled(false);
        return;
    }

    QString currentFolder = store.value(QStringLiteral("last_folder")).toString();
    QPixmap currentPixmap;
    int rotation = 0;

    auto displaySelected = [gallery, preview, favouriteButton, &currentPixmap, &rotation](
            QListWidgetItem* item) {
        currentPixmap = {};
        rotation = 0;
        if (!item) {
            preview->setPixmap({});
            preview->setText(QStringLiteral("Выберите фотографию."));
            favouriteButton->setEnabled(false);
            return;
        }
        const QString path = item->data(Qt::UserRole).toString();
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QSize size = reader.size();
        if (size.isValid()
            && static_cast<qint64>(size.width()) * static_cast<qint64>(size.height()) > 120000000LL) {
            preview->setPixmap({});
            preview->setText(QStringLiteral("Изображение слишком велико для безопасного предпросмотра."));
            favouriteButton->setEnabled(false);
            return;
        }
        const QImage image = reader.read();
        if (image.isNull()) {
            preview->setPixmap({});
            preview->setText(QStringLiteral("Не удалось прочитать изображение: %1").arg(reader.errorString()));
            favouriteButton->setEnabled(false);
            return;
        }
        currentPixmap = QPixmap::fromImage(image);
        preview->setPixmap(currentPixmap.scaled(preview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        preview->setText({});
        favouriteButton->setEnabled(true);
        favouriteButton->setText(item->data(Qt::UserRole + 1).toBool()
            ? QStringLiteral("Убрать из избранного")
            : QStringLiteral("В избранное"));
    };
    Q_UNUSED(displaySelected);

    auto loadFolder = [gallery, status, &currentFolder, &favourites, &store, &displaySelected](const QString& folder) {
        const QFileInfo folderInfo(folder);
        if (!folderInfo.exists() || !folderInfo.isDir()) {
            setStatus(status, QStringLiteral("Папка недоступна. Выберите другую."));
            return;
        }
        gallery->clear();
        currentFolder = folderInfo.canonicalFilePath();
        QDir directory(currentFolder);
        const QStringList filters{
            QStringLiteral("*.png"), QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
            QStringLiteral("*.webp"), QStringLiteral("*.bmp"), QStringLiteral("*.gif"),
            QStringLiteral("*.tif"), QStringLiteral("*.tiff")
        };
        const QFileInfoList files = directory.entryInfoList(
            filters, QDir::Files | QDir::Readable | QDir::NoSymLinks, QDir::Name | QDir::IgnoreCase);
        int count = 0;
        for (const QFileInfo& info : files) {
            if (count >= 2000) break;
            QImageReader reader(info.absoluteFilePath());
            reader.setAutoTransform(true);
            const QSize size = reader.size();
            if (!reader.canRead() || !size.isValid()
                || static_cast<qint64>(size.width()) * static_cast<qint64>(size.height()) > 120000000LL) {
                continue;
            }
            const QSize thumbnailSize = size.scaled(QSize(240, 180), Qt::KeepAspectRatio);
            reader.setScaledSize(thumbnailSize);
            const QImage image = reader.read();
            if (image.isNull()) continue;
            const QString path = info.canonicalFilePath();
            const bool favourite = favourites.contains(path);
            const QString title = info.fileName() + (favourite ? QStringLiteral(" ★") : QString{});
            auto* item = new QListWidgetItem(QIcon(QPixmap::fromImage(image)), title, gallery);
            item->setData(Qt::UserRole, path);
            item->setData(Qt::UserRole + 1, favourite);
            item->setToolTip(QStringLiteral("%1 × %2 · %3 KB")
                .arg(size.width()).arg(size.height()).arg(info.size() / 1024));
            ++count;
        }
        store.insert(QStringLiteral("last_folder"), currentFolder);
        QString error;
        if (!saveStore(QStringLiteral("kavun.json"), store, &error)) {
            setStatus(status, error);
        } else {
            setStatus(status, QStringLiteral("Папка: %1 · найдено изображений: %2 · только чтение.")
                .arg(currentFolder).arg(count));
        }
        if (count == 0) {
            auto* empty = new QListWidgetItem(QStringLiteral("В этой папке нет поддерживаемых изображений."), gallery);
            empty->setFlags(Qt::NoItemFlags);
        }
        gallery->setCurrentRow(count > 0 ? 0 : -1);
        displaySelected(gallery->currentItem());
    };

    QObject::connect(gallery, &QListWidget::currentItemChanged, owner,
                     [displaySelected](QListWidgetItem* current, QListWidgetItem*) {
                         displaySelected(current);
                     });
    QObject::connect(folderButton, &QPushButton::clicked, owner, [owner, &loadFolder, &currentFolder]() {
        const QString selected = QFileDialog::getExistingDirectory(
            owner, QStringLiteral("Открыть фотопапку"),
            currentFolder.isEmpty() ? QDir::homePath() : currentFolder);
        if (!selected.isEmpty()) loadFolder(selected);
    });
    QObject::connect(favouriteButton, &QPushButton::clicked, owner,
                     [gallery, favouriteButton, &favourites, &store, status, &displaySelected]() {
        auto* item = gallery->currentItem();
        if (!item) return;
        const QString path = item->data(Qt::UserRole).toString();
        const bool nowFavourite = !item->data(Qt::UserRole + 1).toBool();
        item->setData(Qt::UserRole + 1, nowFavourite);
        if (nowFavourite) favourites.insert(path);
        else favourites.remove(path);
        item->setText(QFileInfo(path).fileName() + (nowFavourite ? QStringLiteral(" ★") : QString{}));
        QJsonArray values;
        for (const QString& favourite : favourites) values.append(favourite);
        store.insert(QStringLiteral("favourites"), values);
        QString error;
        if (!saveStore(QStringLiteral("kavun.json"), store, &error)) {
            setStatus(status, error);
        } else {
            setStatus(status, nowFavourite ? QStringLiteral("Добавлено в избранное локально.")
                                           : QStringLiteral("Удалено из избранного."));
        }
        displaySelected(item);
    });
    QObject::connect(rotateButton, &QPushButton::clicked, owner,
                     [preview, gallery, &currentPixmap, &rotation]() {
        if (currentPixmap.isNull()) return;
        rotation = (rotation + 90) % 360;
        const QPixmap rotated = currentPixmap.transformed(QTransform().rotate(90));
        currentPixmap = rotated;
        preview->setPixmap(rotated.scaled(preview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        Q_UNUSED(gallery);
    });

    if (!currentFolder.isEmpty()) loadFolder(currentFolder);
    else displaySelected(nullptr);
}

void buildKabon(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("kabon"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("KA-BON · ЛИЧНЫЙ ФИНАНСОВЫЙ ЖУРНАЛ"),
              QStringLiteral("kabon-kicker"));

    bool valid = false;
    QString error;
    QJsonObject store = loadStore(QStringLiteral("kabon.json"), kKabonSchema, &valid, &error);

    auto* summary = surfaceCard(column, QStringLiteral("Итоги текущего месяца"));
    auto* summaryLayout = cardLayout(summary);
    auto* totals = new QHBoxLayout;
    auto* incomeLabel = textLabel(QStringLiteral("Доходы: ₴ 0,00"));
    auto* expenseLabel = textLabel(QStringLiteral("Расходы: ₴ 0,00"));
    auto* balanceLabel = textLabel(QStringLiteral("Баланс: ₴ 0,00"));
    incomeLabel->setObjectName(QStringLiteral("kabon-income-total"));
    expenseLabel->setObjectName(QStringLiteral("kabon-expense-total"));
    balanceLabel->setObjectName(QStringLiteral("kabon-balance-total"));
    totals->addWidget(incomeLabel);
    totals->addWidget(expenseLabel);
    totals->addWidget(balanceLabel);
    summaryLayout->addLayout(totals);

    auto* budgetRow = new QHBoxLayout;
    budgetRow->addWidget(textLabel(QStringLiteral("Месячный лимит расходов")));
    auto* budget = amountInput(root);
    budget->setObjectName(QStringLiteral("kabon-monthly-budget"));
    if (valid) budget->setValue(static_cast<double>(store.value(QStringLiteral("budget_minor")).toVariant().toLongLong()) / 100.0);
    budgetRow->addWidget(budget);
    budgetRow->addStretch(1);
    summaryLayout->addLayout(budgetRow);

    auto* entryCard = surfaceCard(column, QStringLiteral("Новая операция"));
    auto* entryForm = new QGridLayout;
    auto* type = new QComboBox(root);
    type->setObjectName(QStringLiteral("kabon-entry-type"));
    type->addItem(QStringLiteral("Расход"), QStringLiteral("expense"));
    type->addItem(QStringLiteral("Доход"), QStringLiteral("income"));
    auto* amount = amountInput(root);
    amount->setObjectName(QStringLiteral("kabon-entry-amount"));
    auto* category = new QComboBox(root);
    category->setObjectName(QStringLiteral("kabon-entry-category"));
    category->addItems({QStringLiteral("Продукты"), QStringLiteral("Транспорт"),
                        QStringLiteral("Жильё"), QStringLiteral("Здоровье"),
                        QStringLiteral("Покупки"), QStringLiteral("Развлечения"),
                        QStringLiteral("Подписка"), QStringLiteral("Зарплата"),
                        QStringLiteral("Другое")});
    auto* date = new QDateEdit(QDate::currentDate(), root);
    date->setObjectName(QStringLiteral("kabon-entry-date"));
    date->setCalendarPopup(true);
    auto* note = new QLineEdit(root);
    note->setObjectName(QStringLiteral("kabon-entry-note"));
    note->setMaxLength(120);
    note->setPlaceholderText(QStringLiteral("Описание (необязательно)"));
    entryForm->addWidget(textLabel(QStringLiteral("Тип")), 0, 0);
    entryForm->addWidget(type, 0, 1);
    entryForm->addWidget(textLabel(QStringLiteral("Сумма")), 0, 2);
    entryForm->addWidget(amount, 0, 3);
    entryForm->addWidget(textLabel(QStringLiteral("Категория")), 1, 0);
    entryForm->addWidget(category, 1, 1);
    entryForm->addWidget(textLabel(QStringLiteral("Дата")), 1, 2);
    entryForm->addWidget(date, 1, 3);
    entryForm->addWidget(note, 2, 0, 1, 3);
    auto* addEntry = actionButton(QStringLiteral("Добавить операцию"), root);
    addEntry->setObjectName(QStringLiteral("kabon-add-entry"));
    entryForm->addWidget(addEntry, 2, 3);
    cardLayout(entryCard)->addLayout(entryForm);

    auto* historyCard = surfaceCard(column, QStringLiteral("История операций"));
    auto* table = makeTable(root, {QStringLiteral("Дата"), QStringLiteral("Тип"),
        QStringLiteral("Категория"), QStringLiteral("Сумма"), QStringLiteral("Описание")});
    table->setObjectName(QStringLiteral("kabon-history"));
    cardLayout(historyCard)->addWidget(table);

    auto* subscriptionCard = surfaceCard(column, QStringLiteral("Регулярные подписки"));
    auto* subscriptionForm = new QHBoxLayout;
    auto* subscriptionName = new QLineEdit(root);
    subscriptionName->setObjectName(QStringLiteral("kabon-subscription-name"));
    subscriptionName->setMaxLength(64);
    subscriptionName->setPlaceholderText(QStringLiteral("Название сервиса"));
    auto* subscriptionAmount = amountInput(root);
    subscriptionAmount->setObjectName(QStringLiteral("kabon-subscription-amount"));
    auto* subscriptionDate = new QDateEdit(QDate::currentDate(), root);
    subscriptionDate->setObjectName(QStringLiteral("kabon-subscription-date"));
    subscriptionDate->setCalendarPopup(true);
    auto* addSubscription = actionButton(QStringLiteral("Добавить подписку"), root);
    addSubscription->setObjectName(QStringLiteral("kabon-add-subscription"));
    subscriptionForm->addWidget(subscriptionName, 2);
    subscriptionForm->addWidget(subscriptionAmount);
    subscriptionForm->addWidget(subscriptionDate);
    subscriptionForm->addWidget(addSubscription);
    cardLayout(subscriptionCard)->addLayout(subscriptionForm);
    auto* subscriptions = new QListWidget(root);
    subscriptions->setObjectName(QStringLiteral("kabon-subscriptions"));
    cardLayout(subscriptionCard)->addWidget(subscriptions);

    auto* status = textLabel(valid ? QStringLiteral("Данные хранятся локально в профиле пользователя.")
                                  : error);
    status->setObjectName(QStringLiteral("kabon-status"));
    column->addWidget(status);

    if (!valid) {
        for (QWidget* widget : {static_cast<QWidget*>(budget), type, amount, category, date, note,
                                addEntry, table, subscriptionName, subscriptionAmount,
                                subscriptionDate, addSubscription, subscriptions}) {
            widget->setEnabled(false);
        }
        column->addStretch(1);
        return;
    }

    auto persist = [owner, &store, status]() -> bool {
        QString saveError;
        if (!saveStore(QStringLiteral("kabon.json"), store, &saveError)) {
            showStoreError(status, saveError);
            QMessageBox::warning(owner, QStringLiteral("Ka-bon"), saveError);
            return false;
        }
        return true;
    };

    auto refresh = [store, table, subscriptions, incomeLabel, expenseLabel, balanceLabel, budget]() mutable {
        table->setRowCount(0);
        subscriptions->clear();
        qint64 income = 0;
        qint64 expense = 0;
        const QString month = QDate::currentDate().toString(QStringLiteral("yyyy-MM"));
        const QJsonArray entries = store.value(QStringLiteral("entries")).toArray();
        for (const QJsonValue& value : entries) {
            if (!value.isObject()) continue;
            const QJsonObject entry = value.toObject();
            const qint64 minor = static_cast<qint64>(entry.value(QStringLiteral("amount_minor")).toDouble());
            const QString kind = entry.value(QStringLiteral("type")).toString();
            const QString dateText = entry.value(QStringLiteral("date")).toString();
            if (dateText.startsWith(month)) {
                if (kind == QStringLiteral("income")) income += minor;
                else expense += minor;
            }
            const int row = table->rowCount();
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(dateText));
            table->setItem(row, 1, new QTableWidgetItem(kind == QStringLiteral("income")
                ? QStringLiteral("Доход") : QStringLiteral("Расход")));
            table->setItem(row, 2, new QTableWidgetItem(entry.value(QStringLiteral("category")).toString()));
            table->setItem(row, 3, new QTableWidgetItem(money(minor)));
            table->setItem(row, 4, new QTableWidgetItem(entry.value(QStringLiteral("note")).toString()));
        }
        table->sortItems(0, Qt::DescendingOrder);
        incomeLabel->setText(QStringLiteral("Доходы: %1").arg(money(income)));
        expenseLabel->setText(QStringLiteral("Расходы: %1").arg(money(expense)));
        balanceLabel->setText(QStringLiteral("Баланс: %1").arg(money(income - expense)));
        budget->setValue(static_cast<double>(store.value(QStringLiteral("budget_minor")).toDouble()) / 100.0);

        const QJsonArray recurring = store.value(QStringLiteral("subscriptions")).toArray();
        for (const QJsonValue& value : recurring) {
            if (!value.isObject()) continue;
            const QJsonObject subscription = value.toObject();
            const QString text = QStringLiteral("%1 · %2 · следующее списание: %3")
                .arg(subscription.value(QStringLiteral("name")).toString(),
                     money(static_cast<qint64>(subscription.value(QStringLiteral("amount_minor")).toDouble())),
                     subscription.value(QStringLiteral("next_date")).toString());
            auto* item = new QListWidgetItem(text, subscriptions);
            item->setData(Qt::UserRole, subscription.value(QStringLiteral("id")).toString());
        }
    };

    QObject::connect(addEntry, &QPushButton::clicked, owner,
                     [&, type, amount, category, date, note, store, persist, refresh]() mutable {
        if (amount->value() <= 0.0) return;
        QJsonArray entries = store.value(QStringLiteral("entries")).toArray();
        QJsonObject entry{
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("date"), date->date().toString(Qt::ISODate)},
            {QStringLiteral("type"), type->currentData().toString()},
            {QStringLiteral("category"), category->currentText()},
            {QStringLiteral("amount_minor"), static_cast<double>(toMinorUnits(amount->value()))},
            {QStringLiteral("note"), note->text().trimmed()}
        };
        entries.append(entry);
        store.insert(QStringLiteral("entries"), entries);
        QString saveError;
        if (!saveStore(QStringLiteral("kabon.json"), store, &saveError)) {
            showStoreError(nullptr, saveError);
            QMessageBox::warning(owner, QStringLiteral("Ka-bon"), saveError);
            return;
        }
        amount->setValue(0.01);
        note->clear();
        refresh();
    });

    QObject::connect(budget, &QDoubleSpinBox::editingFinished, owner,
                     [budget, &store, refresh]() mutable {
        store.insert(QStringLiteral("budget_minor"), static_cast<double>(toMinorUnits(budget->value())));
        QString ignored;
        if (saveStore(QStringLiteral("kabon.json"), store, &ignored)) refresh();
    });

    QObject::connect(addSubscription, &QPushButton::clicked, owner,
                     [&, subscriptionName, subscriptionAmount, subscriptionDate, refresh]() mutable {
        const QString name = subscriptionName->text().trimmed();
        if (name.isEmpty() || subscriptionAmount->value() <= 0.0) {
            setStatus(status, QStringLiteral("Укажите название подписки и сумму."));
            return;
        }
        QJsonArray recurring = store.value(QStringLiteral("subscriptions")).toArray();
        recurring.append(QJsonObject{
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("name"), name},
            {QStringLiteral("amount_minor"), static_cast<double>(toMinorUnits(subscriptionAmount->value()))},
            {QStringLiteral("next_date"), subscriptionDate->date().toString(Qt::ISODate)}
        });
        store.insert(QStringLiteral("subscriptions"), recurring);
        if (!persist()) return;
        subscriptionName->clear();
        refresh();
        setStatus(status, QStringLiteral("Подписка сохранена локально. Автоматического списания нет."));
    });

    QObject::connect(subscriptions, &QListWidget::itemDoubleClicked, owner,
                     [subscriptions, &store, persist, refresh, status](QListWidgetItem* item) mutable {
        if (!item) return;
        const auto answer = QMessageBox::question(nullptr, QStringLiteral("Удалить подписку?"),
            QStringLiteral("Удалить запись о подписке? Это не отменяет подписку у продавца."),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
        const QString id = item->data(Qt::UserRole).toString();
        QJsonArray retained;
        for (const QJsonValue& value : store.value(QStringLiteral("subscriptions")).toArray()) {
            if (value.toObject().value(QStringLiteral("id")).toString() != id) retained.append(value);
        }
        store.insert(QStringLiteral("subscriptions"), retained);
        if (persist()) {
            refresh();
            setStatus(status, QStringLiteral("Локальная запись удалена. Внешняя подписка не затронута."));
        }
    });

    refresh();
    column->addStretch(1);
}

void buildGloverty(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("gloverty"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("GLOVERTY · КОНСТРУКТОР СЦЕНАРИЕВ"),
              QStringLiteral("gloverty-kicker"));

    bool valid = false;
    QString error;
    QJsonObject store = loadStore(QStringLiteral("gloverty.json"), kGlovertySchema, &valid, &error);

    auto* explanation = surfaceCard(column, QStringLiteral("Поток автоматизации"));
    cardLayout(explanation)->addWidget(textLabel(
        QStringLiteral("Создавайте и проверяйте локальные описания сценариев. "
                       "Планировщик, системные жесты и исполнение действий включаются только "
                       "после подключения DAK automation-provider.")));
    auto* status = textLabel(valid ? QStringLiteral("Сценарии хранятся локально. Исполнение сейчас отключено.")
                                  : error);
    status->setObjectName(QStringLiteral("gloverty-status"));
    cardLayout(explanation)->addWidget(status);

    auto* formCard = surfaceCard(column, QStringLiteral("Новый сценарий"));
    auto* form = new QGridLayout;
    auto* name = new QLineEdit(root);
    name->setObjectName(QStringLiteral("gloverty-name"));
    name->setMaxLength(80);
    name->setPlaceholderText(QStringLiteral("Например, Рабочее утро"));
    auto* trigger = new QComboBox(root);
    trigger->setObjectName(QStringLiteral("gloverty-trigger"));
    trigger->addItem(QStringLiteral("Ручной запуск"), QStringLiteral("manual"));
    trigger->addItem(QStringLiteral("Вход в пользовательский сеанс"), QStringLiteral("session-start"));
    trigger->addItem(QStringLiteral("Подключение питания"), QStringLiteral("power-connected"));
    trigger->addItem(QStringLiteral("Время по расписанию"), QStringLiteral("scheduled"));
    auto* action = new QComboBox(root);
    action->setObjectName(QStringLiteral("gloverty-action"));
    action->addItem(QStringLiteral("Показать уведомление"), QStringLiteral("notify"));
    action->addItem(QStringLiteral("Открыть приложение DAK"), QStringLiteral("launch-app"));
    action->addItem(QStringLiteral("Включить режим фокуса"), QStringLiteral("focus"));
    auto* add = actionButton(QStringLiteral("Сохранить сценарий"), root);
    add->setObjectName(QStringLiteral("gloverty-save"));
    form->addWidget(textLabel(QStringLiteral("Название")), 0, 0);
    form->addWidget(name, 0, 1, 1, 3);
    form->addWidget(textLabel(QStringLiteral("Триггер")), 1, 0);
    form->addWidget(trigger, 1, 1);
    form->addWidget(textLabel(QStringLiteral("Действие")), 1, 2);
    form->addWidget(action, 1, 3);
    form->addWidget(add, 2, 3);
    cardLayout(formCard)->addLayout(form);

    auto* listCard = surfaceCard(column, QStringLiteral("Сохранённые сценарии"));
    auto* list = new QTableWidget(root);
    list->setObjectName(QStringLiteral("gloverty-scenarios"));
    list->setColumnCount(4);
    list->setHorizontalHeaderLabels({QStringLiteral("Название"), QStringLiteral("Триггер"),
                                     QStringLiteral("Действие"), QStringLiteral("Состояние")});
    list->setSelectionBehavior(QAbstractItemView::SelectRows);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    list->verticalHeader()->setVisible(false);
    list->horizontalHeader()->setStretchLastSection(true);
    list->setMinimumHeight(170);
    cardLayout(listCard)->addWidget(list);

    auto* commands = new QHBoxLayout;
    auto* validate = actionButton(QStringLiteral("Проверить выбранный сценарий"), root);
    validate->setObjectName(QStringLiteral("gloverty-validate"));
    auto* remove = actionButton(QStringLiteral("Удалить запись"), root);
    remove->setObjectName(QStringLiteral("gloverty-remove"));
    commands->addWidget(validate);
    commands->addWidget(remove);
    commands->addStretch(1);
    column->addLayout(commands);

    if (!valid) {
        for (QWidget* widget : {static_cast<QWidget*>(name), trigger, action, add, list, validate, remove}) {
            widget->setEnabled(false);
        }
        column->addStretch(1);
        return;
    }

    auto render = [&store, list]() {
        list->setRowCount(0);
        const QJsonArray flows = store.value(QStringLiteral("flows")).toArray();
        for (const QJsonValue& value : flows) {
            if (!value.isObject()) continue;
            const QJsonObject flow = value.toObject();
            const int row = list->rowCount();
            list->insertRow(row);
            list->setItem(row, 0, new QTableWidgetItem(flow.value(QStringLiteral("name")).toString()));
            list->setItem(row, 1, new QTableWidgetItem(flow.value(QStringLiteral("trigger_label")).toString()));
            list->setItem(row, 2, new QTableWidgetItem(flow.value(QStringLiteral("action_label")).toString()));
            list->setItem(row, 3, new QTableWidgetItem(QStringLiteral("Сохранён · не вооружён")));
            list->item(row, 0)->setData(Qt::UserRole, flow.value(QStringLiteral("id")).toString());
        }
    };

    auto persist = [&store, status]() {
        QString saveError;
        if (!saveStore(QStringLiteral("gloverty.json"), store, &saveError)) {
            setStatus(status, saveError);
            return false;
        }
        return true;
    };

    QObject::connect(add, &QPushButton::clicked, owner,
                     [&store, name, trigger, action, status, render, persist]() mutable {
        const QString title = name->text().trimmed();
        if (title.isEmpty()) {
            setStatus(status, QStringLiteral("Введите название сценария."));
            return;
        }
        QJsonArray flows = store.value(QStringLiteral("flows")).toArray();
        if (flows.size() >= 100) {
            setStatus(status, QStringLiteral("Достигнут предел в 100 сценариев."));
            return;
        }
        flows.append(QJsonObject{
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("name"), title},
            {QStringLiteral("trigger"), trigger->currentData().toString()},
            {QStringLiteral("trigger_label"), trigger->currentText()},
            {QStringLiteral("action"), action->currentData().toString()},
            {QStringLiteral("action_label"), action->currentText()},
            {QStringLiteral("armed"), false}
        });
        store.insert(QStringLiteral("flows"), flows);
        if (persist()) {
            name->clear();
            render();
            setStatus(status, QStringLiteral("Сценарий сохранён. Автоматический запуск пока недоступен."));
        }
    });

    QObject::connect(validate, &QPushButton::clicked, owner,
                     [list, status]() {
        const int row = list->currentRow();
        if (row < 0) {
            setStatus(status, QStringLiteral("Выберите сценарий для проверки."));
            return;
        }
        const QTableWidgetItem* nameCell = list->item(row, 0);
        const QTableWidgetItem* triggerCell = list->item(row, 1);
        const QTableWidgetItem* actionCell = list->item(row, 2);
        if (!nameCell || !triggerCell || !actionCell
            || nameCell->text().trimmed().isEmpty()
            || triggerCell->text().isEmpty() || actionCell->text().isEmpty()) {
            setStatus(status, QStringLiteral("Проверка не пройдена: заполните имя, триггер и действие."));
            return;
        }
        setStatus(status, QStringLiteral("Сценарий корректен. Выполнена только проверка описания — "
                                         "ни одно внешнее действие не запускалось."));
    });

    QObject::connect(remove, &QPushButton::clicked, owner,
                     [&store, list, status, render, persist]() mutable {
        const int row = list->currentRow();
        if (row < 0 || !list->item(row, 0)) {
            setStatus(status, QStringLiteral("Выберите сценарий для удаления."));
            return;
        }
        const QString id = list->item(row, 0)->data(Qt::UserRole).toString();
        QJsonArray retained;
        for (const QJsonValue& value : store.value(QStringLiteral("flows")).toArray()) {
            if (value.toObject().value(QStringLiteral("id")).toString() != id) retained.append(value);
        }
        store.insert(QStringLiteral("flows"), retained);
        if (persist()) {
            render();
            setStatus(status, QStringLiteral("Сценарий удалён из локального списка."));
        }
    });

    render();
    column->addStretch(1);
}

class CompassRose final : public QWidget {
public:
    explicit CompassRose(QWidget* parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(190, 190);
        setObjectName(QStringLiteral("po-compass-rose"));
    }

    QSize sizeHint() const override { return QSize(240, 240); }

    void setBearing(double bearing)
    {
        bearing_ = std::fmod(std::fmod(bearing, 360.0) + 360.0, 360.0);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const qreal side = static_cast<qreal>(qMin(width(), height()));
        const QPointF center(width() / 2.0, height() / 2.0);
        const qreal radius = side * 0.39;
        painter.setPen(QPen(QColor(190, 190, 190), 1.5));
        painter.setBrush(QColor(20, 20, 20));
        painter.drawEllipse(center, radius, radius);
        painter.setPen(QPen(QColor(255, 220, 0, 180), 1.0));
        for (int tick = 0; tick < 360; tick += 15) {
            painter.save();
            painter.translate(center);
            painter.rotate(tick);
            const qreal inner = (tick % 45 == 0) ? radius * 0.77 : radius * 0.86;
            painter.drawLine(QPointF(0, -inner), QPointF(0, -radius * 0.94));
            painter.restore();
        }
        painter.setPen(Qt::white);
        painter.drawText(QRectF(center.x() - 14, center.y() - radius - 23, 28, 20),
                         Qt::AlignCenter, QStringLiteral("N"));
        painter.drawText(QRectF(center.x() + radius + 5, center.y() - 9, 24, 18),
                         Qt::AlignCenter, QStringLiteral("E"));
        painter.drawText(QRectF(center.x() - 12, center.y() + radius + 4, 24, 18),
                         Qt::AlignCenter, QStringLiteral("S"));
        painter.drawText(QRectF(center.x() - radius - 28, center.y() - 9, 24, 18),
                         Qt::AlignCenter, QStringLiteral("W"));

        painter.save();
        painter.translate(center);
        painter.rotate(bearing_);
        QPolygonF arrow;
        arrow << QPointF(0, -radius * 0.67)
              << QPointF(-radius * 0.11, radius * 0.12)
              << QPointF(0, radius * 0.03)
              << QPointF(radius * 0.11, radius * 0.12);
        painter.setPen(QPen(QColor(255, 220, 0), 1));
        painter.setBrush(QColor(255, 220, 0));
        painter.drawPolygon(arrow);
        painter.setBrush(QColor(255, 255, 255));
        painter.drawEllipse(QPointF(0, 0), 4, 4);
        painter.restore();

        painter.setPen(QColor(230, 230, 230));
        painter.drawText(QRectF(center.x() - 48, center.y() + radius * 0.42, 96, 20),
                         Qt::AlignCenter, QStringLiteral("%1°").arg(bearing_, 0, 'f', 1));
    }

private:
    double bearing_ = 0.0;
};

QString compassDirection(double degrees)
{
    static const QStringList directions{
        QStringLiteral("Север"), QStringLiteral("Северо-восток"),
        QStringLiteral("Восток"), QStringLiteral("Юго-восток"),
        QStringLiteral("Юг"), QStringLiteral("Юго-запад"),
        QStringLiteral("Запад"), QStringLiteral("Северо-запад")
    };
    const int index = static_cast<int>(std::floor((degrees + 22.5) / 45.0)) % 8;
    return directions.at(index);
}

double initialBearing(double lat1, double lon1, double lat2, double lon2)
{
    const double radians = M_PI / 180.0;
    const double phi1 = lat1 * radians;
    const double phi2 = lat2 * radians;
    const double deltaLambda = (lon2 - lon1) * radians;
    const double y = std::sin(deltaLambda) * std::cos(phi2);
    const double x = std::cos(phi1) * std::sin(phi2)
        - std::sin(phi1) * std::cos(phi2) * std::cos(deltaLambda);
    double result = std::atan2(y, x) / radians;
    result = std::fmod(result + 360.0, 360.0);
    return result;
}

double greatCircleKm(double lat1, double lon1, double lat2, double lon2)
{
    constexpr double earthRadiusKm = 6371.0088;
    const double radians = M_PI / 180.0;
    const double phi1 = lat1 * radians;
    const double phi2 = lat2 * radians;
    const double deltaPhi = (lat2 - lat1) * radians;
    const double deltaLambda = (lon2 - lon1) * radians;
    const double a = std::sin(deltaPhi / 2.0) * std::sin(deltaPhi / 2.0)
        + std::cos(phi1) * std::cos(phi2)
        * std::sin(deltaLambda / 2.0) * std::sin(deltaLambda / 2.0);
    const double bounded = qBound(0.0, a, 1.0);
    return earthRadiusKm * 2.0 * std::atan2(std::sqrt(bounded), std::sqrt(1.0 - bounded));
}

void buildPo(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("po"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("PO · КОМПАС И РАСЧЁТ КУРСА"),
              QStringLiteral("po-kicker"));

    auto* compassCard = surfaceCard(column, QStringLiteral("Ручной азимут"));
    auto* compassLayout = new QHBoxLayout;
    auto* rose = new CompassRose(compassCard);
    auto* controls = new QVBoxLayout;
    auto* bearing = new QDoubleSpinBox(compassCard);
    bearing->setObjectName(QStringLiteral("po-bearing"));
    bearing->setRange(0.0, 359.9);
    bearing->setDecimals(1);
    bearing->setSuffix(QStringLiteral("°"));
    auto* direction = textLabel(QStringLiteral("Север"));
    direction->setObjectName(QStringLiteral("po-direction"));
    controls->addWidget(textLabel(QStringLiteral("Направление")));
    controls->addWidget(bearing);
    controls->addWidget(direction);
    controls->addStretch(1);
    compassLayout->addWidget(rose, 1);
    compassLayout->addLayout(controls, 1);
    cardLayout(compassCard)->addLayout(compassLayout);

    auto* routeCard = surfaceCard(column, QStringLiteral("Курс между координатами"));
    auto* form = new QGridLayout;
    auto makeCoordinate = [root](double minimum, double maximum, const QString& name) {
        auto* input = new QDoubleSpinBox(root);
        input->setRange(minimum, maximum);
        input->setDecimals(6);
        input->setSingleStep(0.001);
        input->setObjectName(name);
        return input;
    };
    auto* fromLat = makeCoordinate(-90.0, 90.0, QStringLiteral("po-from-lat"));
    auto* fromLon = makeCoordinate(-180.0, 180.0, QStringLiteral("po-from-lon"));
    auto* toLat = makeCoordinate(-90.0, 90.0, QStringLiteral("po-to-lat"));
    auto* toLon = makeCoordinate(-180.0, 180.0, QStringLiteral("po-to-lon"));
    auto* calculate = actionButton(QStringLiteral("Рассчитать направление"), root);
    calculate->setObjectName(QStringLiteral("po-calculate-bearing"));
    auto* result = textLabel(QStringLiteral("Введите координаты начала и назначения."));
    result->setObjectName(QStringLiteral("po-route-result"));
    form->addWidget(textLabel(QStringLiteral("От · широта")), 0, 0);
    form->addWidget(fromLat, 0, 1);
    form->addWidget(textLabel(QStringLiteral("От · долгота")), 0, 2);
    form->addWidget(fromLon, 0, 3);
    form->addWidget(textLabel(QStringLiteral("До · широта")), 1, 0);
    form->addWidget(toLat, 1, 1);
    form->addWidget(textLabel(QStringLiteral("До · долгота")), 1, 2);
    form->addWidget(toLon, 1, 3);
    form->addWidget(calculate, 2, 3);
    form->addWidget(result, 3, 0, 1, 4);
    cardLayout(routeCard)->addLayout(form);

    auto updateCompass = [rose, direction](double value) {
        rose->setBearing(value);
        direction->setText(compassDirection(value));
    };
    QObject::connect(bearing, qOverload<double>(&QDoubleSpinBox::valueChanged), owner, updateCompass);
    QObject::connect(calculate, &QPushButton::clicked, owner,
                     [fromLat, fromLon, toLat, toLon, bearing, result, updateCompass]() {
        const double distance = greatCircleKm(fromLat->value(), fromLon->value(),
                                               toLat->value(), toLon->value());
        if (distance < 0.001) {
            result->setText(QStringLiteral("Начальная и конечная точки совпадают."));
            return;
        }
        const double course = initialBearing(fromLat->value(), fromLon->value(),
                                             toLat->value(), toLon->value());
        bearing->setValue(course);
        updateCompass(course);
        result->setText(QStringLiteral("Начальный азимут: %1° · расстояние по дуге: %2 км.")
            .arg(course, 0, 'f', 1).arg(distance, 0, 'f', 2));
    });
    updateCompass(0.0);
    addNotice(column, QStringLiteral(
        "Po рассчитывает азимут и расстояние по введённым координатам. "
        "Автоматическая геолокация и магнитометр не подключены; курс на экране — ручной или вычисленный, не показание датчика."),
        QStringLiteral("po-boundary"));
    column->addStretch(1);
}

void buildIllidia(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("illidia"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("ILLIDIA · ЛОКАЛЬНАЯ БИБЛИОТЕКА ИГР"),
              QStringLiteral("illidia-kicker"));

    bool valid = false;
    QString error;
    QJsonObject store = loadStore(QStringLiteral("illidia.json"), kIllidiaSchema, &valid, &error);

    auto* actions = new QHBoxLayout;
    auto* add = actionButton(QStringLiteral("Добавить исполняемый файл"), root);
    add->setObjectName(QStringLiteral("illidia-add-game"));
    auto* remove = actionButton(QStringLiteral("Убрать из библиотеки"), root);
    remove->setObjectName(QStringLiteral("illidia-remove-game"));
    auto* launch = actionButton(QStringLiteral("Запустить выбранную игру"), root);
    launch->setObjectName(QStringLiteral("illidia-launch-game"));
    actions->addWidget(add);
    actions->addWidget(remove);
    actions->addWidget(launch);
    actions->addStretch(1);
    column->addLayout(actions);

    auto* table = makeTable(root, {QStringLiteral("Игра"), QStringLiteral("Путь"),
        QStringLiteral("Формат"), QStringLiteral("Состояние")});
    table->setObjectName(QStringLiteral("illidia-library"));
    column->addWidget(table, 1);
    auto* status = textLabel(valid ? QStringLiteral("Запуск выполняется отдельным процессом пользователя, без shell и без elevation.")
                                  : error);
    status->setObjectName(QStringLiteral("illidia-status"));
    column->addWidget(status);

    if (!valid) {
        add->setEnabled(false);
        remove->setEnabled(false);
        launch->setEnabled(false);
        column->addStretch(1);
        return;
    }

    auto render = [&store, table]() {
        table->setRowCount(0);
        for (const QJsonValue& value : store.value(QStringLiteral("games")).toArray()) {
            if (!value.isObject()) continue;
            const QJsonObject game = value.toObject();
            const QString path = game.value(QStringLiteral("path")).toString();
            const QFileInfo info(path);
            const int row = table->rowCount();
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(game.value(QStringLiteral("name")).toString()));
            table->setItem(row, 1, new QTableWidgetItem(path));
            table->setItem(row, 2, new QTableWidgetItem(info.suffix().toUpper()));
            table->setItem(row, 3, new QTableWidgetItem(info.exists() && info.isFile()
                ? QStringLiteral("Найден") : QStringLiteral("Файл отсутствует")));
            table->item(row, 0)->setData(Qt::UserRole, game.value(QStringLiteral("id")).toString());
        }
        table->resizeColumnsToContents();
    };

    QObject::connect(add, &QPushButton::clicked, owner,
                     [owner, &store, status, render]() mutable {
        const QString path = QFileDialog::getOpenFileName(owner,
            QStringLiteral("Добавить игру"), QDir::homePath(),
            QStringLiteral("Программы и игры (*);;Все файлы (*)"));
        if (path.isEmpty()) return;
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile() || !info.isExecutable()) {
            setStatus(status, QStringLiteral("Выбранный файл не распознан как исполняемый на этой платформе."));
            return;
        }
        const QString canonical = info.canonicalFilePath();
        QJsonArray games = store.value(QStringLiteral("games")).toArray();
        for (const QJsonValue& value : games) {
            if (value.toObject().value(QStringLiteral("path")).toString() == canonical) {
                setStatus(status, QStringLiteral("Эта игра уже находится в библиотеке."));
                return;
            }
        }
        if (games.size() >= 500) {
            setStatus(status, QStringLiteral("Достигнут предел в 500 записей."));
            return;
        }
        games.append(QJsonObject{
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("name"), info.completeBaseName()},
            {QStringLiteral("path"), canonical},
            {QStringLiteral("added_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}
        });
        store.insert(QStringLiteral("games"), games);
        QString saveError;
        if (!saveStore(QStringLiteral("illidia.json"), store, &saveError)) {
            setStatus(status, saveError);
            return;
        }
        render();
        setStatus(status, QStringLiteral("Игра добавлена. Библиотека хранит путь и метаданные, не копирует файлы."));
    });

    QObject::connect(remove, &QPushButton::clicked, owner,
                     [&store, table, status, render]() mutable {
        const int row = table->currentRow();
        if (row < 0 || !table->item(row, 0)) return;
        const QString id = table->item(row, 0)->data(Qt::UserRole).toString();
        QJsonArray retained;
        for (const QJsonValue& value : store.value(QStringLiteral("games")).toArray()) {
            if (value.toObject().value(QStringLiteral("id")).toString() != id) retained.append(value);
        }
        store.insert(QStringLiteral("games"), retained);
        QString saveError;
        if (!saveStore(QStringLiteral("illidia.json"), store, &saveError)) {
            setStatus(status, saveError);
            return;
        }
        render();
        setStatus(status, QStringLiteral("Запись удалена из библиотеки. Файлы игры не затронуты."));
    });

    QObject::connect(launch, &QPushButton::clicked, owner,
                     [owner, &store, table, status]() {
        const int row = table->currentRow();
        if (row < 0 || !table->item(row, 0)) {
            setStatus(status, QStringLiteral("Выберите игру в библиотеке."));
            return;
        }
        const QString id = table->item(row, 0)->data(Qt::UserRole).toString();
        QString path;
        for (const QJsonValue& value : store.value(QStringLiteral("games")).toArray()) {
            const QJsonObject game = value.toObject();
            if (game.value(QStringLiteral("id")).toString() == id) {
                path = game.value(QStringLiteral("path")).toString();
                break;
            }
        }
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile() || !info.isExecutable()
            || info.canonicalFilePath() != path) {
            setStatus(status, QStringLiteral("Исполняемый файл отсутствует, изменён или больше не доступен."));
            return;
        }
        const auto answer = QMessageBox::question(owner, QStringLiteral("Запуск игры"),
            QStringLiteral("Запустить отдельный процесс от текущего пользователя?\n%1\n\n"
                           "Аргументы командной строки не передаются; shell и повышение прав не используются.")
                .arg(path),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;

        auto* process = new QProcess(owner);
        process->setProgram(path);
        process->setArguments({});
        process->setWorkingDirectory(info.absolutePath());
        QObject::connect(process, &QProcess::started, owner,
                         [status, path]() {
            setStatus(status, QStringLiteral("Процесс запущен: %1").arg(path));
        });
        QObject::connect(process, &QProcess::errorOccurred, owner,
                         [status, process](QProcess::ProcessError) {
            setStatus(status, QStringLiteral("Не удалось запустить игру: %1").arg(process->errorString()));
            process->deleteLater();
        });
        QObject::connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), owner,
                         [status, process](int code, QProcess::ExitStatus) {
            setStatus(status, QStringLiteral("Процесс завершился с кодом %1.").arg(code));
            process->deleteLater();
        });
        process->start();
        if (!process->waitForStarted(2000)) {
            setStatus(status, QStringLiteral("Запуск не подтверждён: %1").arg(process->errorString()));
            process->deleteLater();
        }
    });

    render();
    column->addStretch(1);
}

void buildUnify(QVBoxLayout* layout, QWidget* owner)
{
    auto* root = makeRoot(QStringLiteral("unify"), layout, owner);
    auto* column = rootLayout(root);
    addNotice(column, QStringLiteral("UNIFY · УСТРОЙСТВА И РЕЕСТР ПОДКЛЮЧЕНИЙ"),
              QStringLiteral("unify-kicker"));

    auto* storageCard = surfaceCard(column, QStringLiteral("Смонтированные тома хост-системы"));
    auto* storageTable = makeTable(root, {QStringLiteral("Точка монтирования"), QStringLiteral("Файловая система"),
        QStringLiteral("Всего"), QStringLiteral("Свободно"), QStringLiteral("Состояние")});
    storageTable->setObjectName(QStringLiteral("unify-storage"));
    cardLayout(storageCard)->addWidget(storageTable);
    auto* refresh = actionButton(QStringLiteral("Обновить список томов"), root);
    refresh->setObjectName(QStringLiteral("unify-refresh"));
    cardLayout(storageCard)->addWidget(refresh);

    bool valid = false;
    QString error;
    QJsonObject store = loadStore(QStringLiteral("unify.json"), kUnifySchema, &valid, &error);
    auto* registerCard = surfaceCard(column, QStringLiteral("Локальный реестр устройств пользователя"));
    auto* form = new QHBoxLayout;
    auto* name = new QLineEdit(root);
    name->setObjectName(QStringLiteral("unify-device-name"));
    name->setMaxLength(80);
    name->setPlaceholderText(QStringLiteral("Название устройства"));
    auto* kind = new QComboBox(root);
    kind->setObjectName(QStringLiteral("unify-device-kind"));
    kind->addItems({QStringLiteral("Периферия"), QStringLiteral("Аудио"),
                    QStringLiteral("Дисплей"), QStringLiteral("Контроллер"),
                    QStringLiteral("Другое")});
    auto* note = new QLineEdit(root);
    note->setObjectName(QStringLiteral("unify-device-note"));
    note->setMaxLength(120);
    note->setPlaceholderText(QStringLiteral("Примечание"));
    auto* add = actionButton(QStringLiteral("Добавить запись"), root);
    add->setObjectName(QStringLiteral("unify-add-device"));
    form->addWidget(name, 2);
    form->addWidget(kind);
    form->addWidget(note, 2);
    form->addWidget(add);
    cardLayout(registerCard)->addLayout(form);

    auto* registered = new QTableWidget(root);
    registered->setObjectName(QStringLiteral("unify-device-register"));
    registered->setColumnCount(3);
    registered->setHorizontalHeaderLabels({QStringLiteral("Устройство"), QStringLiteral("Тип"),
                                           QStringLiteral("Примечание")});
    registered->setSelectionBehavior(QAbstractItemView::SelectRows);
    registered->setSelectionMode(QAbstractItemView::SingleSelection);
    registered->setEditTriggers(QAbstractItemView::NoEditTriggers);
    registered->verticalHeader()->setVisible(false);
    registered->horizontalHeader()->setStretchLastSection(true);
    registered->setMinimumHeight(140);
    cardLayout(registerCard)->addWidget(registered);
    auto* remove = actionButton(QStringLiteral("Удалить запись"), root);
    remove->setObjectName(QStringLiteral("unify-remove-device"));
    cardLayout(registerCard)->addWidget(remove);

    auto* status = textLabel(valid ? QStringLiteral("Томá читаются из ОС; пользовательские записи сохраняются локально.")
                                  : error);
    status->setObjectName(QStringLiteral("unify-status"));
    column->addWidget(status);

    auto refreshStorage = [storageTable]() {
        storageTable->setRowCount(0);
        const auto volumes = QStorageInfo::mountedVolumes();
        for (const QStorageInfo& volume : volumes) {
            if (!volume.isValid() || !volume.isReady()) continue;
            const int row = storageTable->rowCount();
            storageTable->insertRow(row);
            storageTable->setItem(row, 0, new QTableWidgetItem(volume.rootPath()));
            storageTable->setItem(row, 1, new QTableWidgetItem(QString::fromUtf8(volume.fileSystemType())));
            storageTable->setItem(row, 2, new QTableWidgetItem(
                QString::number(volume.bytesTotal() / (1024 * 1024)) + QStringLiteral(" MiB")));
            storageTable->setItem(row, 3, new QTableWidgetItem(
                QString::number(volume.bytesAvailable() / (1024 * 1024)) + QStringLiteral(" MiB")));
            storageTable->setItem(row, 4, new QTableWidgetItem(QStringLiteral("Смонтирован")));
        }
        if (storageTable->rowCount() == 0) {
            storageTable->insertRow(0);
            storageTable->setItem(0, 0, new QTableWidgetItem(QStringLiteral("Тома не найдены")));
        }
        storageTable->resizeColumnsToContents();
    };
    QObject::connect(refresh, &QPushButton::clicked, owner, refreshStorage);
    refreshStorage();

    if (!valid) {
        for (QWidget* widget : {static_cast<QWidget*>(name), kind, note, add, registered, remove}) {
            widget->setEnabled(false);
        }
        column->addStretch(1);
        return;
    }

    auto render = [&store, registered]() {
        registered->setRowCount(0);
        for (const QJsonValue& value : store.value(QStringLiteral("devices")).toArray()) {
            if (!value.isObject()) continue;
            const QJsonObject device = value.toObject();
            const int row = registered->rowCount();
            registered->insertRow(row);
            registered->setItem(row, 0, new QTableWidgetItem(device.value(QStringLiteral("name")).toString()));
            registered->setItem(row, 1, new QTableWidgetItem(device.value(QStringLiteral("kind")).toString()));
            registered->setItem(row, 2, new QTableWidgetItem(device.value(QStringLiteral("note")).toString()));
            registered->item(row, 0)->setData(Qt::UserRole, device.value(QStringLiteral("id")).toString());
        }
    };

    QObject::connect(add, &QPushButton::clicked, owner,
                     [&store, name, kind, note, status, render]() mutable {
        const QString deviceName = name->text().trimmed();
        if (deviceName.isEmpty()) {
            setStatus(status, QStringLiteral("Введите название устройства."));
            return;
        }
        QJsonArray devices = store.value(QStringLiteral("devices")).toArray();
        if (devices.size() >= 300) {
            setStatus(status, QStringLiteral("Достигнут предел в 300 записей."));
            return;
        }
        devices.append(QJsonObject{
            {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("name"), deviceName},
            {QStringLiteral("kind"), kind->currentText()},
            {QStringLiteral("note"), note->text().trimmed()},
            {QStringLiteral("registered_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}
        });
        store.insert(QStringLiteral("devices"), devices);
        QString saveError;
        if (!saveStore(QStringLiteral("unify.json"), store, &saveError)) {
            setStatus(status, saveError);
            return;
        }
        name->clear();
        note->clear();
        render();
        setStatus(status, QStringLiteral("Запись добавлена. Это личный реестр, не подтверждение физического подключения."));
    });

    QObject::connect(remove, &QPushButton::clicked, owner,
                     [&store, registered, status, render]() mutable {
        const int row = registered->currentRow();
        if (row < 0 || !registered->item(row, 0)) return;
        const QString id = registered->item(row, 0)->data(Qt::UserRole).toString();
        QJsonArray retained;
        for (const QJsonValue& value : store.value(QStringLiteral("devices")).toArray()) {
            if (value.toObject().value(QStringLiteral("id")).toString() != id) retained.append(value);
        }
        store.insert(QStringLiteral("devices"), retained);
        QString saveError;
        if (!saveStore(QStringLiteral("unify.json"), store, &saveError)) {
            setStatus(status, saveError);
            return;
        }
        render();
        setStatus(status, QStringLiteral("Локальная запись удалена."));
    });

    render();
    addNotice(column, QStringLiteral(
        "Unify показывает смонтированные тома и личный реестр. PCI/USB-сканер, Bluetooth pairing, "
        "установка драйверов и управление питанием не подключены и не имитируются."),
        QStringLiteral("unify-boundary"));
    column->addStretch(1);
}

} // namespace

bool supports(const QString& applicationId)
{
    static const QStringList ids{
        QStringLiteral("cockos"), QStringLiteral("kavun"), QStringLiteral("kabon"),
        QStringLiteral("gloverty"), QStringLiteral("po"), QStringLiteral("illidia"),
        QStringLiteral("unify")
    };
    return ids.contains(applicationId);
}

void build(const QString& applicationId, QVBoxLayout* layout, QWidget* owner)
{
    if (!layout || !owner || !supports(applicationId)) return;
    if (applicationId == QStringLiteral("cockos")) buildCockos(layout, owner);
    else if (applicationId == QStringLiteral("kavun")) buildKavun(layout, owner);
    else if (applicationId == QStringLiteral("kabon")) buildKabon(layout, owner);
    else if (applicationId == QStringLiteral("gloverty")) buildGloverty(layout, owner);
    else if (applicationId == QStringLiteral("po")) buildPo(layout, owner);
    else if (applicationId == QStringLiteral("illidia")) buildIllidia(layout, owner);
    else if (applicationId == QStringLiteral("unify")) buildUnify(layout, owner);
}

} // namespace DakAppSurfaces
