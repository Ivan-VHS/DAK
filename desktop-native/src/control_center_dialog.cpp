#include "control_center_dialog.hpp"

#include "repository_path_policy.h"

#include <QByteArray>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStringList>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>

namespace {
constexpr qint64 kMaximumCatalogBytes = 1024 * 1024;

QString statusLabel(const QString &status)
{
    if (status == QStringLiteral("primary")) return QStringLiteral("ОСНОВНАЯ");
    if (status == QStringLiteral("host")) return QStringLiteral("HOST-ПРИЛОЖЕНИЕ");
    if (status == QStringLiteral("partial")) return QStringLiteral("ЧАСТИЧНО");
    if (status == QStringLiteral("docs")) return QStringLiteral("ДОКУМЕНТАЦИЯ");
    if (status == QStringLiteral("tool")) return QStringLiteral("ИНСТРУМЕНТ");
    return status.toUpper();
}

QString searchableText(const QJsonObject &group, const QJsonObject &entry)
{
    return QStringList{
        group.value(QStringLiteral("title")).toString(),
        entry.value(QStringLiteral("name")).toString(),
        entry.value(QStringLiteral("detail")).toString(),
        entry.value(QStringLiteral("path")).toString(),
        entry.value(QStringLiteral("status")).toString(),
        entry.value(QStringLiteral("remote_repo")).toString(),
        entry.value(QStringLiteral("pinned_commit")).toString()
    }.join(QLatin1Char(' ')).toCaseFolded();
}

struct MaturitySummary {
    int total = 0;
    int primary = 0;
    int host = 0;
    int partial = 0;
    int federated = 0;
};

MaturitySummary summarizeMaturity(const QJsonArray &groups)
{
    MaturitySummary summary;
    for (const QJsonValue &groupValue : groups) {
        const QJsonObject group = groupValue.toObject();
        for (const QJsonValue &entryValue : group.value(QStringLiteral("items")).toArray()) {
            const QJsonObject entry = entryValue.toObject();
            const QString status = entry.value(QStringLiteral("status")).toString();
            ++summary.total;
            if (!entry.value(QStringLiteral("remote_repo")).toString().isEmpty()) ++summary.federated;
            if (status == QStringLiteral("primary")) ++summary.primary;
            else if (status == QStringLiteral("host")) ++summary.host;
            else if (status == QStringLiteral("partial")) ++summary.partial;
        }
    }
    return summary;
}
}

ControlCenterDialog::ControlCenterDialog(const QString &repositoryRoot, QWidget *parent)
    : QDialog(parent),
      repositoryRoot_(QFileInfo(repositoryRoot).canonicalFilePath())
{
    setAttribute(Qt::WA_DeleteOnClose);
    if (repositoryRoot_.isEmpty()) {
        error_ = QStringLiteral("Не удалось определить корень репозитория DAK.");
        return;
    }
    if (!loadCatalog()) {
        return;
    }

    buildUi();
    rebuildTree();
}

bool ControlCenterDialog::isValid() const noexcept
{
    return error_.isEmpty() && tree_ != nullptr;
}

QString ControlCenterDialog::errorString() const
{
    return error_;
}

bool ControlCenterDialog::loadCatalog()
{
    const QString filePath = QDir(repositoryRoot_).filePath(QStringLiteral("control-center/catalog.json"));
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        error_ = QStringLiteral("Не удалось открыть каталог Control Center: %1").arg(file.errorString());
        return false;
    }
    if (file.size() < 2 || file.size() > kMaximumCatalogBytes) {
        error_ = QStringLiteral("Каталог Control Center пуст или превышает лимит 1 МиБ.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error_ = QStringLiteral("Некорректный JSON каталога: %1").arg(parseError.errorString());
        return false;
    }

    catalog_ = document.object();
    if (catalog_.value(QStringLiteral("schema")).toString() != QStringLiteral("ivhs.control-center.v1")) {
        error_ = QStringLiteral("Неизвестная версия схемы Control Center.");
        return false;
    }
    if (catalog_.value(QStringLiteral("repo")).toString() != QStringLiteral("Ivan-VHS/DAK")) {
        error_ = QStringLiteral("Каталог относится к другому репозиторию.");
        return false;
    }

    groups_ = catalog_.value(QStringLiteral("groups")).toArray();
    if (groups_.isEmpty()) {
        error_ = QStringLiteral("Каталог не содержит групп компонентов.");
        return false;
    }

    const QJsonObject links = catalog_.value(QStringLiteral("links")).toObject();
    repositoryUrl_ = links.value(QStringLiteral("repo")).toString();
    const QUrl repositoryUrl(repositoryUrl_);
    if (repositoryUrl.scheme() != QStringLiteral("https") ||
        repositoryUrl.host() != QStringLiteral("github.com") ||
        repositoryUrl.path() != QStringLiteral("/Ivan-VHS/DAK")) {
        error_ = QStringLiteral("Ссылка на репозиторий должна указывать на HTTPS github.com/Ivan-VHS/DAK.");
        return false;
    }

    for (const QJsonValue &groupValue : groups_) {
        if (!groupValue.isObject()) {
            error_ = QStringLiteral("Каталог содержит некорректную группу.");
            return false;
        }
        const QJsonObject group = groupValue.toObject();
        if (group.value(QStringLiteral("id")).toString().isEmpty() ||
            !group.value(QStringLiteral("items")).isArray()) {
            error_ = QStringLiteral("Группа каталога не содержит id или массива items.");
            return false;
        }
        for (const QJsonValue &entryValue : group.value(QStringLiteral("items")).toArray()) {
            if (!entryValue.isObject()) {
                error_ = QStringLiteral("Группа содержит некорректный элемент.");
                return false;
            }
            const QJsonObject entry = entryValue.toObject();
            if (entry.value(QStringLiteral("name")).toString().isEmpty() ||
                entry.value(QStringLiteral("path")).toString().isEmpty()) {
                error_ = QStringLiteral("Элемент каталога не содержит name или path.");
                return false;
            }

            const QString maturity = entry.value(QStringLiteral("status")).toString();
            if (!QStringList{QStringLiteral("primary"), QStringLiteral("host"),
                             QStringLiteral("partial"), QStringLiteral("docs"),
                             QStringLiteral("tool")}.contains(maturity)) {
                error_ = QStringLiteral("Элемент каталога содержит неизвестный статус зрелости.");
                return false;
            }

            const QString remoteRepo = entry.value(QStringLiteral("remote_repo")).toString();
            if (!remoteRepo.isEmpty()) {
                static const QRegularExpression repositoryPattern(
                    QStringLiteral("^[A-Za-z0-9_.-]{1,100}$"));
                static const QRegularExpression commitPattern(
                    QStringLiteral("^(?:[0-9a-f]{40}|[0-9a-f]{64})$"));
                if (entry.value(QStringLiteral("remote_owner")).toString() != QStringLiteral("Ivan-VHS")
                    || !repositoryPattern.match(remoteRepo).hasMatch()
                    || !commitPattern.match(entry.value(QStringLiteral("pinned_commit")).toString()).hasMatch()
                    || entry.value(QStringLiteral("default_branch")).toString() != QStringLiteral("main")
                    || entry.value(QStringLiteral("object_format")).toString().isEmpty()) {
                    error_ = QStringLiteral("Upstream entry violates the pinned GitHub source policy.");
                    return false;
                }
            }
        }
    }

    return true;
}

void ControlCenterDialog::buildUi()
{
    const QString product = catalog_.value(QStringLiteral("product")).toString(QStringLiteral("DAK"));
    const QString center = catalog_.value(QStringLiteral("center")).toString(QStringLiteral("Mora System Control Center"));
    setWindowTitle(QStringLiteral("%1 · %2").arg(center, product));
    resize(1160, 760);
    setMinimumSize(860, 600);
    setStyleSheet(QStringLiteral(
        "QDialog, QWidget { background:#050505; color:#FFFFFF; }"
        "QLineEdit, QComboBox, QPlainTextEdit, QTreeWidget { background:#141414; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:7px; padding:7px; }"
        "QPushButton { background:#1F1F1F; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:7px; padding:8px 12px; }"
        "QPushButton:hover { border-color:#FFE600; }"
        "QPushButton[primaryAction="true"] { background:#FFE600; color:#0A0A0A; border:0; font-weight:700; }"
        "QTreeWidget::item:selected { background:#2E2E2E; color:#FFE600; }"
        "QFrame#maturityOverview { background:#101010; border:1px solid #363636; border-radius:10px; }"
        "QFrame#maturityMetric { background:#171717; border:1px solid #303030; border-radius:8px; }"
        "QLabel#metricTitle { color:#B8B8B8; font-size:9px; font-weight:800; }"
        "QLabel#metricValue { color:#FFE600; font-size:22px; font-weight:800; }"
        "QLabel#metricHint { color:#888888; font-size:9px; }"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *brand = new QLabel(product.toUpper(), this);
    brand->setStyleSheet(QStringLiteral("font-size:19px;font-weight:800;color:#FFE600;"));
    auto *title = new QLabel(center, this);
    title->setStyleSheet(QStringLiteral("font-size:12px;color:#F5EED6;"));
    header->addWidget(brand);
    header->addSpacing(14);
    header->addWidget(title);
    header->addStretch();
    auto *identity = new QLabel(QStringLiteral("Ivan-VHS/DAK  ·  NATIVE WORKSPACE"), this);
    identity->setStyleSheet(QStringLiteral("font-size:10px;color:#D4D4D4;"));
    header->addWidget(identity);
    layout->addLayout(header);

    auto *tagline = new QLabel(catalog_.value(QStringLiteral("tagline")).toString(), this);
    tagline->setStyleSheet(QStringLiteral("font-weight:700;color:#FFFFFF;"));
    auto *description = new QLabel(catalog_.value(QStringLiteral("description")).toString(), this);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color:#D4D4D4;"));
    layout->addWidget(tagline);
    layout->addWidget(description);

    const MaturitySummary maturity = summarizeMaturity(groups_);
    auto *overview = new QFrame(this);
    overview->setObjectName(QStringLiteral("maturityOverview"));
    auto *overviewLayout = new QHBoxLayout(overview);
    overviewLayout->setContentsMargins(10, 10, 10, 10);
    overviewLayout->setSpacing(8);
    const auto addMetric = [overview, overviewLayout](const QString &titleText,
                                                       int value,
                                                       const QString &hint) {
        auto *card = new QFrame(overview);
        card->setObjectName(QStringLiteral("maturityMetric"));
        card->setMinimumHeight(78);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(10, 7, 10, 7);
        cardLayout->setSpacing(1);
        auto *titleLabel = new QLabel(titleText, card);
        titleLabel->setObjectName(QStringLiteral("metricTitle"));
        auto *valueLabel = new QLabel(QString::number(value), card);
        valueLabel->setObjectName(QStringLiteral("metricValue"));
        auto *hintLabel = new QLabel(hint, card);
        hintLabel->setObjectName(QStringLiteral("metricHint"));
        cardLayout->addWidget(titleLabel);
        cardLayout->addWidget(valueLabel);
        cardLayout->addWidget(hintLabel);
        overviewLayout->addWidget(card, 1);
    };
    addMetric(QStringLiteral("СИСТЕМНЫЕ СЛОИ"), static_cast<int>(groups_.size()), QStringLiteral("разделов карты"));
    addMetric(QStringLiteral("ЭЛЕМЕНТЫ КАРТЫ"), maturity.total, QStringLiteral("модули и проекты"));
    addMetric(QStringLiteral("ОСНОВНЫЕ"), maturity.primary, QStringLiteral("primary"));
    addMetric(QStringLiteral("HOST-SIDE"), maturity.host, QStringLiteral("host integration"));
    addMetric(QStringLiteral("ЧАСТИЧНЫЕ"), maturity.partial, QStringLiteral("требуют завершения"));
    addMetric(QStringLiteral("UPSTREAM"), maturity.federated, QStringLiteral("закреплённые проекты"));
    layout->addWidget(overview);

    auto *controls = new QHBoxLayout;
    search_ = new QLineEdit(this);
    search_->setPlaceholderText(QStringLiteral("Найти компонент по названию, пути или описанию…"));
    groupFilter_ = new QComboBox(this);
    groupFilter_->addItem(QStringLiteral("Все слои"), QStringLiteral("all"));
    for (const QJsonValue &value : groups_) {
        const QJsonObject group = value.toObject();
        groupFilter_->addItem(group.value(QStringLiteral("title")).toString(),
                              group.value(QStringLiteral("id")).toString());
    }
    statusFilter_ = new QComboBox(this);
    statusFilter_->setObjectName(QStringLiteral("controlCenterStatusFilter"));
    statusFilter_->addItem(QStringLiteral("Все состояния"), QStringLiteral("all"));
    statusFilter_->addItem(QStringLiteral("Основные"), QStringLiteral("primary"));
    statusFilter_->addItem(QStringLiteral("Host-side"), QStringLiteral("host"));
    statusFilter_->addItem(QStringLiteral("Частичные"), QStringLiteral("partial"));
    statusFilter_->addItem(QStringLiteral("Документы"), QStringLiteral("docs"));
    statusFilter_->addItem(QStringLiteral("Инструменты"), QStringLiteral("tool"));
    controls->addWidget(search_, 1);
    controls->addWidget(groupFilter_);
    controls->addWidget(statusFilter_);
    layout->addLayout(controls);

    auto *split = new QHBoxLayout;
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("controlCenterTree"));
    tree_->setColumnCount(2);
    tree_->setHeaderLabels({QStringLiteral("КОМПОНЕНТ"), QStringLiteral("СОСТОЯНИЕ")});
    tree_->setColumnWidth(0, 330);
    tree_->setMinimumWidth(390);
    tree_->setAlternatingRowColors(false);
    auto *details = new QWidget(this);
    auto *detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(12, 0, 0, 0);

    componentName_ = new QLabel(QStringLiteral("Выбери компонент слева"), details);
    componentName_->setWordWrap(true);
    componentName_->setStyleSheet(QStringLiteral("font-size:16px;font-weight:800;color:#FFE600;"));
    componentStatus_ = new QLabel(details);
    componentStatus_->setStyleSheet(QStringLiteral("font-size:10px;color:#F5EED6;"));
    componentDescription_ = new QPlainTextEdit(details);
    componentDescription_->setReadOnly(true);
    componentDescription_->setPlaceholderText(QStringLiteral("Описание выбранного компонента…"));
    componentPath_ = new QLabel(details);
    componentPath_->setWordWrap(true);
    componentPath_->setStyleSheet(QStringLiteral("font-family:monospace;color:#D4D4D4;"));

    detailsLayout->addWidget(componentName_);
    detailsLayout->addWidget(componentStatus_);
    detailsLayout->addWidget(componentDescription_, 1);
    detailsLayout->addWidget(componentPath_);

    auto *actions = new QHBoxLayout;
    openLocal_ = new QPushButton(QStringLiteral("Открыть локально"), details);
    openLocal_->setObjectName(QStringLiteral("openLocalButton"));
    openLocal_->setProperty("primaryAction", true);
    openRemote_ = new QPushButton(QStringLiteral("GitHub ↗"), details);
    openRemote_->setObjectName(QStringLiteral("openRemoteButton"));
    actions->addWidget(openLocal_);
    actions->addWidget(openRemote_);
    detailsLayout->addLayout(actions);

    split->addWidget(tree_, 3);
    split->addWidget(details, 2);
    layout->addLayout(split, 1);

    auto *footer = new QHBoxLayout;
    auto *status = new QLabel(
        QStringLiteral("Статусы показывают зрелость каталога, а не готовность загруженного kernel session."),
        this);
    status->setWordWrap(true);
    status->setStyleSheet(QStringLiteral("font-size:10px;color:#D4D4D4;"));
    footer->addWidget(status);
    footer->addStretch();
    auto *closeButton = new QPushButton(QStringLiteral("Закрыть"), this);
    footer->addWidget(closeButton);
    layout->addLayout(footer);

    connect(search_, &QLineEdit::textChanged, this, [this] { rebuildTree(); });
    connect(groupFilter_, &QComboBox::currentTextChanged, this, [this] { rebuildTree(); });
    connect(statusFilter_, &QComboBox::currentTextChanged, this, [this] { rebuildTree(); });
    connect(tree_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem *, QTreeWidgetItem *) { updateSelection(); });
    connect(openLocal_, &QPushButton::clicked, this, [this] { openSelectedLocal(); });
    connect(openRemote_, &QPushButton::clicked, this, [this] { openSelectedRemote(); });
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);
}

void ControlCenterDialog::rebuildTree()
{
    tree_->clear();
    const QString query = search_->text().trimmed().toCaseFolded();
    const QString selectedGroup = groupFilter_->currentData().toString();
    const QString selectedStatus = statusFilter_->currentData().toString();
    int visibleCount = 0;

    for (const QJsonValue &groupValue : groups_) {
        const QJsonObject group = groupValue.toObject();
        const QString groupId = group.value(QStringLiteral("id")).toString();
        if (selectedGroup != QStringLiteral("all") && selectedGroup != groupId) {
            continue;
        }

        auto *groupItem = new QTreeWidgetItem(tree_, {group.value(QStringLiteral("title")).toString()});
        groupItem->setFlags(groupItem->flags() & ~Qt::ItemIsSelectable);
        const QJsonArray entries = group.value(QStringLiteral("items")).toArray();
        for (const QJsonValue &entryValue : entries) {
            const QJsonObject entry = entryValue.toObject();
            const QString maturity = entry.value(QStringLiteral("status")).toString();
            if ((!query.isEmpty() && !searchableText(group, entry).contains(query)) ||
                (selectedStatus != QStringLiteral("all") && selectedStatus != maturity)) {
                continue;
            }

            auto *item = new QTreeWidgetItem(groupItem);
            item->setText(0, entry.value(QStringLiteral("name")).toString());
            item->setText(1, statusLabel(entry.value(QStringLiteral("status")).toString()));
            item->setData(0, Qt::UserRole, entry.value(QStringLiteral("path")).toString());
            item->setData(0, Qt::UserRole + 1, entry.value(QStringLiteral("detail")).toString());
            item->setData(0, Qt::UserRole + 2, entry.value(QStringLiteral("status")).toString());
            item->setData(0, Qt::UserRole + 3, group.value(QStringLiteral("title")).toString());
            item->setData(0, Qt::UserRole + 4, entry.value(QStringLiteral("remote_owner")).toString());
            item->setData(0, Qt::UserRole + 5, entry.value(QStringLiteral("remote_repo")).toString());
            item->setData(0, Qt::UserRole + 6, entry.value(QStringLiteral("default_branch")).toString());
            item->setData(0, Qt::UserRole + 7, entry.value(QStringLiteral("pinned_commit")).toString());
            item->setData(0, Qt::UserRole + 8, entry.value(QStringLiteral("object_format")).toString());
            ++visibleCount;
        }

        if (groupItem->childCount() == 0) {
            delete groupItem;
        } else {
            groupItem->setExpanded(true);
        }
    }

    if (tree_->topLevelItemCount() > 0 && tree_->topLevelItem(0)->childCount() > 0) {
        tree_->setCurrentItem(tree_->topLevelItem(0)->child(0));
    } else {
        componentName_->setText(QStringLiteral("Ничего не найдено"));
        componentStatus_->clear();
        componentDescription_->clear();
        componentPath_->clear();
        openLocal_->setEnabled(false);
        openRemote_->setEnabled(false);
    }
    setWindowTitle(QStringLiteral("%1 · %2 компонента").arg(
        catalog_.value(QStringLiteral("center")).toString()).arg(visibleCount));
}

void ControlCenterDialog::updateSelection()
{
    QTreeWidgetItem *item = tree_->currentItem();
    if (item == nullptr || item->parent() == nullptr) {
        componentName_->setText(QStringLiteral("Выбери компонент слева"));
        componentStatus_->clear();
        componentDescription_->clear();
        componentPath_->clear();
        openLocal_->setEnabled(false);
        openRemote_->setEnabled(false);
        return;
    }

    componentName_->setText(item->text(0));
    componentStatus_->setText(QStringLiteral("%1  ·  %2")
        .arg(item->data(0, Qt::UserRole + 3).toString(),
             statusLabel(item->data(0, Qt::UserRole + 2).toString())));
    componentDescription_->setPlainText(item->data(0, Qt::UserRole + 1).toString());
    const QString remoteRepo = item->data(0, Qt::UserRole + 5).toString();
    if (!remoteRepo.isEmpty()) {
        const QString owner = item->data(0, Qt::UserRole + 4).toString();
        const QString branch = item->data(0, Qt::UserRole + 6).toString();
        const QString commit = item->data(0, Qt::UserRole + 7).toString();
        componentPath_->setText(QStringLiteral("UPSTREAM  %1/%2  ·  %3 @ %4")
            .arg(owner, remoteRepo, branch, commit.left(12)));
        openLocal_->setEnabled(false);
        openRemote_->setText(QStringLiteral("Открыть upstream ↗"));
        openRemote_->setEnabled(true);
        return;
    }
    componentPath_->setText(QStringLiteral("ПУТЬ  %1").arg(item->data(0, Qt::UserRole).toString()));
    openLocal_->setEnabled(true);
    openRemote_->setText(QStringLiteral("GitHub ↗"));
    openRemote_->setEnabled(true);
}

bool ControlCenterDialog::validateRelativePath(const QString &relativePath, QByteArray *utf8Path) const
{
    if (relativePath.contains(QChar::Null)) {
        return false;
    }
    const QByteArray pathBytes = relativePath.toUtf8();
    if (dak_repository_path_validate(pathBytes.constData()) != DAK_REPOSITORY_PATH_VALID) {
        return false;
    }
    if (utf8Path != nullptr) {
        *utf8Path = pathBytes;
    }
    return true;
}

void ControlCenterDialog::openSelectedLocal()
{
    QTreeWidgetItem *item = tree_->currentItem();
    if (item == nullptr || item->parent() == nullptr) {
        return;
    }

    if (!item->data(0, Qt::UserRole + 5).toString().isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Mora Nexus"),
            QStringLiteral("Этот проект открывается по закреплённому upstream-коммиту; локальная копия в DAK ещё не подтверждена."));
        return;
    }

    const QString relativePath = item->data(0, Qt::UserRole).toString();
    if (!validateRelativePath(relativePath)) {
        QMessageBox::warning(this, QStringLiteral("Mora Control Center"),
            QStringLiteral("Путь отклонён нативной политикой безопасности."));
        return;
    }

    const QString root = QFileInfo(repositoryRoot_).canonicalFilePath();
    const QFileInfo targetInfo(QDir(root).filePath(relativePath));
    const QString canonicalTarget = targetInfo.canonicalFilePath();
    if (canonicalTarget.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Mora Control Center"),
            QStringLiteral("Локальный компонент отсутствует: %1").arg(relativePath));
        return;
    }

    const QString rootRelative = QDir::fromNativeSeparators(QDir(root).relativeFilePath(canonicalTarget));
    if (rootRelative == QStringLiteral("..") ||
        rootRelative.startsWith(QStringLiteral("../")) ||
        QDir::isAbsolutePath(rootRelative)) {
        QMessageBox::warning(this, QStringLiteral("Mora Control Center"),
            QStringLiteral("Путь выходит за пределы корня DAK."));
        return;
    }

    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(canonicalTarget))) {
        QMessageBox::warning(this, QStringLiteral("Mora Control Center"),
            QStringLiteral("Системный обработчик не смог открыть компонент."));
    }
}

void ControlCenterDialog::openSelectedRemote()
{
    QTreeWidgetItem *item = tree_->currentItem();
    if (item == nullptr || item->parent() == nullptr) {
        return;
    }

    const QString remoteRepo = item->data(0, Qt::UserRole + 5).toString();
    if (!remoteRepo.isEmpty()) {
        const QString owner = item->data(0, Qt::UserRole + 4).toString();
        const QString commit = item->data(0, Qt::UserRole + 7).toString();
        static const QRegularExpression repositoryPattern(QStringLiteral("^[A-Za-z0-9_.-]{1,100}$"));
        static const QRegularExpression commitPattern(QStringLiteral("^(?:[0-9a-f]{40}|[0-9a-f]{64})$"));
        if (owner != QStringLiteral("Ivan-VHS")
            || !repositoryPattern.match(remoteRepo).hasMatch()
            || !commitPattern.match(commit).hasMatch()) {
            QMessageBox::warning(this, QStringLiteral("Mora Nexus"),
                QStringLiteral("Upstream target отклонён политикой источников."));
            return;
        }
        const QUrl target(QStringLiteral("https://github.com/Ivan-VHS/%1/commit/%2")
            .arg(remoteRepo, commit));
        if (!QDesktopServices::openUrl(target)) {
            QMessageBox::warning(this, QStringLiteral("Mora Nexus"),
                QStringLiteral("Не удалось открыть закреплённый upstream-коммит."));
        }
        return;
    }

    const QString relativePath = item->data(0, Qt::UserRole).toString();
    if (!validateRelativePath(relativePath)) {
        QMessageBox::warning(this, QStringLiteral("Mora Control Center"),
            QStringLiteral("Путь отклонён нативной политикой безопасности."));
        return;
    }

    const QString encodedPath = QString::fromLatin1(QUrl::toPercentEncoding(relativePath, QByteArray("/")));
    const QString kind = QFileInfo(relativePath).suffix().isEmpty()
        ? QStringLiteral("tree")
        : QStringLiteral("blob");
    const QUrl target(QStringLiteral("%1/%2/main/%3").arg(repositoryUrl_, kind, encodedPath));
    if (!QDesktopServices::openUrl(target)) {
        QMessageBox::warning(this, QStringLiteral("Mora Control Center"),
            QStringLiteral("Не удалось открыть ссылку GitHub."));
    }
}
