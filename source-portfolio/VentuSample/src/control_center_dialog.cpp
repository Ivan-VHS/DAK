#include "control_center_dialog.hpp"

#include "native_dsp/repository_path_policy.h"

#include <QByteArray>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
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
    if (status == QStringLiteral("host")) return QStringLiteral("NATIVE HOST");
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
        entry.value(QStringLiteral("status")).toString()
    }.join(QLatin1Char(' ')).toCaseFolded();
}

bool isSafeTextDocument(const QString &filePath)
{
    static const QSet<QString> extensions{
        QStringLiteral("c"), QStringLiteral("h"), QStringLiteral("cc"),
        QStringLiteral("cpp"), QStringLiteral("hpp"), QStringLiteral("py"),
        QStringLiteral("rpr"), QStringLiteral("md"), QStringLiteral("txt"),
        QStringLiteral("json"), QStringLiteral("yaml"), QStringLiteral("yml"),
        QStringLiteral("toml"), QStringLiteral("ini"), QStringLiteral("cmake"),
        QStringLiteral("slint"), QStringLiteral("rs"), QStringLiteral("xml"),
        QStringLiteral("css"), QStringLiteral("js"), QStringLiteral("html"),
        QStringLiteral("sql"), QStringLiteral("log")
    };
    return extensions.contains(QFileInfo(filePath).suffix().toLower());
}
}

ControlCenterDialog::ControlCenterDialog(const QString &repositoryRoot, QWidget *parent)
    : QDialog(parent),
      repositoryRoot_(QFileInfo(repositoryRoot).canonicalFilePath())
{
    if (!loadCatalog()) {
        return;
    }

    buildUi();
    rebuildTree();
}

QString ControlCenterDialog::discoverRepositoryRoot()
{
    QStringList candidates;
    const QString configuredRoot = qEnvironmentVariable("VENTUSAMPLE_ROOT").trimmed();
    if (!configuredRoot.isEmpty()) candidates.push_back(configuredRoot);
    candidates.push_back(QCoreApplication::applicationDirPath());
    candidates.push_back(QDir::currentPath());

    QSet<QString> visited;
    for (const QString &candidate : candidates) {
        QDir directory(candidate);
        if (!directory.exists()) continue;
        for (int depth = 0; depth <= 8; ++depth) {
            const QString canonical = directory.canonicalPath();
            if (canonical.isEmpty()) break;
            const QString identity = QDir::cleanPath(canonical);
            if (!visited.contains(identity)) {
                visited.insert(identity);
                if (QFileInfo(directory.filePath(QStringLiteral("control-center/catalog.json"))).isFile() &&
                    QFileInfo(directory.filePath(QStringLiteral("CMakeLists.txt"))).isFile()) {
                    return canonical;
                }
            }
            if (!directory.cdUp()) break;
        }
    }
    return {};
}

bool ControlCenterDialog::isValid() const noexcept
{
    return error_.isEmpty() && tree_ != nullptr;
}

bool ControlCenterDialog::hasLocalRepository() const noexcept
{
    return !repositoryRoot_.isEmpty();
}

QString ControlCenterDialog::errorString() const
{
    return error_;
}

int ControlCenterDialog::componentCount() const noexcept
{
    return componentCount_;
}

bool ControlCenterDialog::loadCatalog()
{
    const QString catalogPath = repositoryRoot_.isEmpty()
        ? QStringLiteral(":/control-center/catalog.json")
        : QDir(repositoryRoot_).filePath(QStringLiteral("control-center/catalog.json"));
    QFile file(catalogPath);
    if (!file.open(QIODevice::ReadOnly)) {
        error_ = QStringLiteral("Не удалось открыть каталог: %1").arg(file.errorString());
        return false;
    }
    if (file.size() < 2 || file.size() > kMaximumCatalogBytes) {
        error_ = QStringLiteral("Каталог пуст или превышает лимит 1 МиБ.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error_ = QStringLiteral("Некорректный JSON каталога: %1").arg(parseError.errorString());
        return false;
    }

    catalog_ = document.object();
    if (catalog_.value(QStringLiteral("schema")).toString() != QStringLiteral("ivhs.control-center.v1") ||
        catalog_.value(QStringLiteral("repo")).toString() != QStringLiteral("Ivan-VHS/VentuSample")) {
        error_ = QStringLiteral("Несовместимая схема или каталог другого репозитория.");
        return false;
    }

    groups_ = catalog_.value(QStringLiteral("groups")).toArray();
    if (groups_.isEmpty()) {
        error_ = QStringLiteral("Каталог не содержит слоёв компонентов.");
        return false;
    }

    repositoryUrl_ = catalog_.value(QStringLiteral("links")).toObject()
        .value(QStringLiteral("repo")).toString();
    const QUrl repoUrl(repositoryUrl_);
    if (repoUrl.scheme() != QStringLiteral("https") ||
        repoUrl.host() != QStringLiteral("github.com") ||
        repoUrl.path() != QStringLiteral("/Ivan-VHS/VentuSample")) {
        error_ = QStringLiteral("Ссылка репозитория должна быть HTTPS github.com/Ivan-VHS/VentuSample.");
        return false;
    }

    for (const QJsonValue &groupValue : groups_) {
        if (!groupValue.isObject()) {
            error_ = QStringLiteral("В каталоге обнаружен некорректный слой.");
            return false;
        }
        const QJsonObject group = groupValue.toObject();
        if (group.value(QStringLiteral("id")).toString().isEmpty() ||
            !group.value(QStringLiteral("items")).isArray()) {
            error_ = QStringLiteral("У слоя отсутствует id или список компонентов.");
            return false;
        }
        for (const QJsonValue &entryValue : group.value(QStringLiteral("items")).toArray()) {
            if (!entryValue.isObject()) {
                error_ = QStringLiteral("Обнаружена некорректная запись компонента.");
                return false;
            }
            const QJsonObject entry = entryValue.toObject();
            if (entry.value(QStringLiteral("name")).toString().isEmpty() ||
                entry.value(QStringLiteral("path")).toString().isEmpty()) {
                error_ = QStringLiteral("У компонента отсутствует имя или путь.");
                return false;
            }
            ++componentCount_;
        }
    }
    return componentCount_ > 0;
}

void ControlCenterDialog::buildUi()
{
    const QString product = catalog_.value(QStringLiteral("product")).toString(QStringLiteral("VentuSample"));
    const QString center = catalog_.value(QStringLiteral("center")).toString(QStringLiteral("CrateGraph Studio Control Center"));
    setWindowTitle(QStringLiteral("%1 · %2").arg(center, product));
    resize(1160, 760);
    setMinimumSize(860, 600);
    setStyleSheet(QStringLiteral(
        "QDialog, QWidget { background:#100B0D; color:#F5EDEE; }"
        "QLineEdit, QPlainTextEdit, QTreeWidget { background:#211719; color:#F5EDEE; border:1px solid #4D3438; border-radius:7px; padding:7px; }"
        "QPushButton { background:#2B1C20; color:#F5EDEE; border:1px solid #65454B; border-radius:7px; padding:8px 12px; }"
        "QPushButton:hover { border-color:#E95D5B; }"
        "QPushButton#primaryAction { background:#E95D5B; color:#160B0D; border:0; font-weight:700; }"
        "QTreeWidget::item:selected { background:#3A2227; color:#FFC2B8; }"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *brand = new QLabel(product.toUpper(), this);
    brand->setStyleSheet(QStringLiteral("font-size:19px;font-weight:800;color:#E95D5B;"));
    auto *title = new QLabel(center, this);
    title->setStyleSheet(QStringLiteral("font-size:12px;color:#EBC9C8;"));
    header->addWidget(brand);
    header->addSpacing(14);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(new QLabel(QStringLiteral("NATIVE WORKSPACE  ·  C++20 / C11"), this));
    layout->addLayout(header);

    auto *tagline = new QLabel(catalog_.value(QStringLiteral("tagline")).toString(), this);
    tagline->setStyleSheet(QStringLiteral("font-weight:700;color:#FFFFFF;"));
    auto *description = new QLabel(catalog_.value(QStringLiteral("description")).toString(), this);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color:#C9B9BA;"));
    layout->addWidget(tagline);
    layout->addWidget(description);

    auto *controls = new QHBoxLayout;
    search_ = new QLineEdit(this);
    search_->setPlaceholderText(QStringLiteral("Найти инструмент, DSP-модуль или путь…"));
    groupFilter_ = new QComboBox(this);
    groupFilter_->setObjectName(QStringLiteral("controlCenterGroupFilter"));
    groupFilter_->addItem(QStringLiteral("Все слои"), QStringLiteral("all"));
    for (const QJsonValue &value : groups_) {
        const QJsonObject group = value.toObject();
        groupFilter_->addItem(group.value(QStringLiteral("title")).toString(),
                              group.value(QStringLiteral("id")).toString());
    }
    controls->addWidget(search_, 1);
    controls->addWidget(groupFilter_);
    layout->addLayout(controls);

    auto *split = new QHBoxLayout;
    tree_ = new QTreeWidget(this);
    tree_->setColumnCount(2);
    tree_->setHeaderLabels({QStringLiteral("КОМПОНЕНТ"), QStringLiteral("СТАТУС")});
    tree_->setColumnWidth(0, 350);
    tree_->setMinimumWidth(420);

    auto *details = new QWidget(this);
    auto *detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(12, 0, 0, 0);
    componentName_ = new QLabel(QStringLiteral("Выбери компонент"), details);
    componentName_->setWordWrap(true);
    componentName_->setStyleSheet(QStringLiteral("font-size:16px;font-weight:800;color:#FFC2B8;"));
    componentStatus_ = new QLabel(details);
    componentStatus_->setStyleSheet(QStringLiteral("font-size:10px;color:#EBC9C8;"));
    componentDescription_ = new QPlainTextEdit(details);
    componentDescription_->setReadOnly(true);
    componentPath_ = new QLabel(details);
    componentPath_->setWordWrap(true);
    componentPath_->setStyleSheet(QStringLiteral("font-family:monospace;color:#C9B9BA;"));
    detailsLayout->addWidget(componentName_);
    detailsLayout->addWidget(componentStatus_);
    detailsLayout->addWidget(componentDescription_, 1);
    detailsLayout->addWidget(componentPath_);

    auto *actions = new QHBoxLayout;
    openLocal_ = new QPushButton(QStringLiteral("Открыть локально"), details);
    openLocal_->setObjectName(QStringLiteral("primaryAction"));
    openRemote_ = new QPushButton(QStringLiteral("GitHub ↗"), details);
    actions->addWidget(openLocal_);
    actions->addWidget(openRemote_);
    detailsLayout->addLayout(actions);
    split->addWidget(tree_, 3);
    split->addWidget(details, 2);
    layout->addLayout(split, 1);

    auto *footer = new QHBoxLayout;
    footer->addWidget(new QLabel(QStringLiteral("Локальные пути ограничены корнем репозитория · без запуска shell-команд"), this));
    footer->addStretch();
    auto *closeButton = new QPushButton(QStringLiteral("Закрыть"), this);
    footer->addWidget(closeButton);
    layout->addLayout(footer);

    connect(search_, &QLineEdit::textChanged, this, [this] { rebuildTree(); });
    connect(groupFilter_, &QComboBox::currentTextChanged, this, [this] { rebuildTree(); });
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
    int visible = 0;

    for (const QJsonValue &groupValue : groups_) {
        const QJsonObject group = groupValue.toObject();
        if (selectedGroup != QStringLiteral("all") &&
            selectedGroup != group.value(QStringLiteral("id")).toString()) {
            continue;
        }
        auto *groupItem = new QTreeWidgetItem(tree_, QStringList{group.value(QStringLiteral("title")).toString()});
        groupItem->setFlags(groupItem->flags() & ~Qt::ItemIsSelectable);
        for (const QJsonValue &entryValue : group.value(QStringLiteral("items")).toArray()) {
            const QJsonObject entry = entryValue.toObject();
            if (!query.isEmpty() && !searchableText(group, entry).contains(query)) continue;
            auto *item = new QTreeWidgetItem(groupItem);
            item->setText(0, entry.value(QStringLiteral("name")).toString());
            item->setText(1, statusLabel(entry.value(QStringLiteral("status")).toString()));
            item->setData(0, Qt::UserRole, entry.value(QStringLiteral("path")).toString());
            item->setData(0, Qt::UserRole + 1, entry.value(QStringLiteral("detail")).toString());
            item->setData(0, Qt::UserRole + 2, entry.value(QStringLiteral("status")).toString());
            item->setData(0, Qt::UserRole + 3, group.value(QStringLiteral("title")).toString());
            ++visible;
        }
        if (groupItem->childCount() == 0) delete groupItem;
        else groupItem->setExpanded(true);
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
    setWindowTitle(QStringLiteral("%1 · %2/%3 компонентов")
        .arg(catalog_.value(QStringLiteral("center")).toString()).arg(visible).arg(componentCount_));
}

void ControlCenterDialog::updateSelection()
{
    QTreeWidgetItem *item = tree_->currentItem();
    if (item == nullptr || item->parent() == nullptr) {
        componentName_->setText(QStringLiteral("Выбери компонент"));
        componentStatus_->clear();
        componentDescription_->clear();
        componentPath_->clear();
        openLocal_->setEnabled(false);
        openRemote_->setEnabled(false);
        return;
    }
    componentName_->setText(item->text(0));
    componentStatus_->setText(QStringLiteral("%1 · %2")
        .arg(item->data(0, Qt::UserRole + 3).toString(),
             statusLabel(item->data(0, Qt::UserRole + 2).toString())));
    componentDescription_->setPlainText(item->data(0, Qt::UserRole + 1).toString());
    componentPath_->setText(QStringLiteral("ПУТЬ  %1").arg(item->data(0, Qt::UserRole).toString()));
    openLocal_->setEnabled(hasLocalRepository());
    openRemote_->setEnabled(true);
}

bool ControlCenterDialog::validateRelativePath(const QString &relativePath) const
{
    if (relativePath.contains(QChar::Null)) return false;
    const QByteArray utf8 = relativePath.toUtf8();
    return ventu_repository_path_validate(utf8.constData()) == VENTU_REPOSITORY_PATH_VALID;
}

void ControlCenterDialog::openSelectedLocal()
{
    QTreeWidgetItem *item = tree_->currentItem();
    if (item == nullptr || item->parent() == nullptr) return;
    if (!hasLocalRepository()) {
        QMessageBox::information(this, QStringLiteral("VentuSample"),
            QStringLiteral("Portable-каталог доступен для просмотра и GitHub-навигации. "
                           "Для локального открытия укажи VENTUSAMPLE_ROOT."));
        return;
    }
    const QString relativePath = item->data(0, Qt::UserRole).toString();
    if (!validateRelativePath(relativePath)) {
        QMessageBox::warning(this, QStringLiteral("VentuSample"), QStringLiteral("Путь отклонён C11-политикой."));
        return;
    }

    const QString root = QFileInfo(repositoryRoot_).canonicalFilePath();
    const QFileInfo targetInfo(QDir(root).filePath(relativePath));
    const QString target = targetInfo.canonicalFilePath();
    if (target.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("VentuSample"), QStringLiteral("Компонент не найден: %1").arg(relativePath));
        return;
    }
    const QString rootRelative = QDir::fromNativeSeparators(QDir(root).relativeFilePath(target));
    if (rootRelative == QStringLiteral("..") || rootRelative.startsWith(QStringLiteral("../")) ||
        QDir::isAbsolutePath(rootRelative)) {
        QMessageBox::warning(this, QStringLiteral("VentuSample"), QStringLiteral("Путь выходит за пределы репозитория."));
        return;
    }

    const QString openTarget = targetInfo.isDir() || isSafeTextDocument(target)
        ? target
        : QFileInfo(target).absolutePath();
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(openTarget))) {
        QMessageBox::warning(this, QStringLiteral("VentuSample"), QStringLiteral("Не удалось открыть локальный компонент."));
    }
}

void ControlCenterDialog::openSelectedRemote()
{
    QTreeWidgetItem *item = tree_->currentItem();
    if (item == nullptr || item->parent() == nullptr) return;
    const QString path = item->data(0, Qt::UserRole).toString();
    if (!validateRelativePath(path)) {
        QMessageBox::warning(this, QStringLiteral("VentuSample"), QStringLiteral("Путь отклонён C11-политикой."));
        return;
    }
    const QString encoded = QString::fromLatin1(QUrl::toPercentEncoding(path, QByteArray("/")));
    const QString kind = QFileInfo(path).suffix().isEmpty()
        ? QStringLiteral("tree") : QStringLiteral("blob");
    const QUrl target(QStringLiteral("%1/%2/main/%3").arg(repositoryUrl_, kind, encoded));
    if (!QDesktopServices::openUrl(target)) {
        QMessageBox::warning(this, QStringLiteral("VentuSample"), QStringLiteral("Не удалось открыть ссылку GitHub."));
    }
}
