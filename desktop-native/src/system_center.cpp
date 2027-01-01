#include "system_center.hpp"
#include "deployment_center_dialog.hpp"

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "native_hardware_panels.hpp"
#include "onecore_catalog.hpp"

#include <QAbstractItemView>
#include <QApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QRegularExpression>
#include <QPushButton>
#include <QStorageInfo>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTableWidget>
#include <QTabWidget>
#include <QThread>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>

#include <functional>
#include <memory>

namespace {

QLabel *makeHeading(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setStyleSheet(QStringLiteral(
        "font-size:18px;font-weight:700;color:#F4F6F3;padding:4px 0;"));
    return label;
}

QLabel *makeBody(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setStyleSheet(QStringLiteral(
        "font-size:13px;color:#C8D0CB;line-height:1.35;padding:2px 0;"));
    return label;
}

QWidget *makeInformationPage(const QString &heading, const QString &body,
                             QWidget *parent)
{
    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);
    layout->addWidget(makeHeading(heading, page));
    layout->addWidget(makeBody(body, page));
    layout->addStretch(1);
    return page;
}

bool pathIsInside(const QString &rootPath, const QString &candidatePath)
{
    const QString root = QFileInfo(rootPath).canonicalFilePath();
    const QString candidate = QFileInfo(candidatePath).canonicalFilePath();
    if (root.isEmpty() || candidate.isEmpty()) return false;

    const QString relative = QDir(root).relativeFilePath(candidate);
    return relative != QStringLiteral("..")
        && !relative.startsWith(QStringLiteral("../"))
        && !QDir::isAbsolutePath(relative);
}

QString findPython(QStringList *prefixArguments)
{
    if (prefixArguments == nullptr) return {};
    prefixArguments->clear();
#ifdef Q_OS_WIN
    QString interpreter = QStandardPaths::findExecutable(QStringLiteral("py"));
    if (!interpreter.isEmpty()) {
        prefixArguments->push_back(QStringLiteral("-3"));
        return interpreter;
    }
    interpreter = QStandardPaths::findExecutable(QStringLiteral("python"));
#else
    QString interpreter = QStandardPaths::findExecutable(QStringLiteral("python3"));
    if (interpreter.isEmpty())
        interpreter = QStandardPaths::findExecutable(QStringLiteral("python"));
#endif
    return interpreter;
}


} // namespace

void showSystemCenter(const QString &rootPath, QWidget *parent)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Duck OneCore"));
    dialog->resize(1160, 780);
    dialog->setMinimumSize(860, 600);

    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    auto *header = new QWidget(dialog);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 4);
    auto *title = makeHeading(QStringLiteral("DUCK  /  ONECORE"), header);
    title->setStyleSheet(QStringLiteral(
        "font-size:22px;font-weight:800;letter-spacing:1px;color:#FFD84D;"));
    auto *subtitle = makeBody(
        QStringLiteral("Единое системное приложение Mora · 10 направлений и центр развёртывания · локальная работа по умолчанию"),
        header);
    auto *titleColumn = new QVBoxLayout;
    titleColumn->addWidget(title);
    titleColumn->addWidget(subtitle);
    headerLayout->addLayout(titleColumn, 1);
    layout->addWidget(header);

    auto *rootTabs = new QTabWidget(dialog);
    rootTabs->setDocumentMode(true);
    layout->addWidget(rootTabs, 1);

    auto *oneCorePage = new QWidget(rootTabs);
    auto *oneCoreLayout = new QVBoxLayout(oneCorePage);
    oneCoreLayout->setContentsMargins(12, 10, 12, 10);
    oneCoreLayout->setSpacing(8);
    oneCoreLayout->addWidget(makeHeading(
        QStringLiteral("Duck OneCore · единая точка входа"), oneCorePage));
    oneCoreLayout->addWidget(makeBody(
        QStringLiteral("Все числовые и символические каталоги собраны под одной корневой записью. "
                       "Вложенные реестры сохраняют свои исходные ID, владельцев, источники и зрелость; "
                       "их количества не суммируются и не превращаются в фиктивный показатель готовности."),
        oneCorePage));

    OneCoreCatalogSnapshot federation;
    QString federationError;
    const bool federationReady = OneCoreCatalog::load(rootPath, &federation, &federationError);
    auto *federationStatus = makeBody(
        federationReady
            ? QStringLiteral("Одна корневая запись · %1 групп · %2 реестров · локальные источники %3/%2")
                  .arg(federation.groups.size())
                  .arg(federation.catalogueCount())
                  .arg(federation.sourcePresentCount())
            : QStringLiteral("Каталог OneCore недоступен: %1").arg(federationError),
        oneCorePage);
    oneCoreLayout->addWidget(federationStatus);

    auto *catalogSearch = new QLineEdit(oneCorePage);
    catalogSearch->setPlaceholderText(QStringLiteral("Найти реестр, владельца, статус или источник…"));
    oneCoreLayout->addWidget(catalogSearch);

    auto *catalogTree = new QTreeWidget(oneCorePage);
    catalogTree->setColumnCount(5);
    catalogTree->setHeaderLabels({
        QStringLiteral("OneCore / каталог"),
        QStringLiteral("Объём"),
        QStringLiteral("Владелец"),
        QStringLiteral("Зрелость"),
        QStringLiteral("Канонический источник")
    });
    catalogTree->setRootIsDecorated(true);
    catalogTree->setAlternatingRowColors(true);
    catalogTree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    catalogTree->setSelectionMode(QAbstractItemView::SingleSelection);
    catalogTree->setMinimumHeight(170);
    catalogTree->setMaximumHeight(300);
    catalogTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    catalogTree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    catalogTree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    catalogTree->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    catalogTree->header()->setSectionResizeMode(4, QHeaderView::Stretch);

    QTreeWidgetItem *oneCoreRoot = nullptr;
    if (federationReady) {
        oneCoreRoot = new QTreeWidgetItem(catalogTree);
        oneCoreRoot->setText(0, federation.applicationName);
        oneCoreRoot->setText(1, QStringLiteral("1 корневая запись"));
        oneCoreRoot->setToolTip(0, federation.entrypoint);
        oneCoreRoot->setExpanded(true);

        for (const OneCoreCatalogGroup &group : federation.groups) {
            auto *groupItem = new QTreeWidgetItem(oneCoreRoot);
            groupItem->setText(0, group.label);
            groupItem->setText(1, QStringLiteral("%1 вложенных реестров")
                .arg(group.catalogues.size()));
            groupItem->setToolTip(0, group.description);
            for (const OneCoreCatalogSource &catalogue : group.catalogues) {
                auto *catalogueItem = new QTreeWidgetItem(groupItem);
                catalogueItem->setText(0, catalogue.label);
                catalogueItem->setText(1, QStringLiteral("%1 %2")
                    .arg(catalogue.declaredCount)
                    .arg(catalogue.unit));
                catalogueItem->setText(2, catalogue.owner);
                catalogueItem->setText(3, catalogue.maturity);
                catalogueItem->setText(4, catalogue.sourcePath);
                catalogueItem->setToolTip(0, catalogue.notes);
                catalogueItem->setToolTip(4, catalogue.sourcePresent
                    ? QStringLiteral("Локальный источник доступен")
                    : QStringLiteral("Локальный источник отсутствует"));
                catalogueItem->setData(0, Qt::UserRole, catalogue.id);
                catalogueItem->setData(0, Qt::UserRole + 1, catalogue.canonicalSourcePath);
                catalogueItem->setData(0, Qt::UserRole + 2, catalogue.referenceUrl);
                catalogueItem->setData(0, Qt::UserRole + 3, catalogue.sourcePresent);
            }
        }
        catalogTree->expandToDepth(1);
    } else {
        auto *unavailable = new QTreeWidgetItem(catalogTree);
        unavailable->setText(0, QStringLiteral("OneCore manifest unavailable"));
        unavailable->setToolTip(0, federationError);
    }
    oneCoreLayout->addWidget(catalogTree);

    auto *catalogActions = new QWidget(oneCorePage);
    auto *catalogActionsLayout = new QHBoxLayout(catalogActions);
    catalogActionsLayout->setContentsMargins(0, 0, 0, 0);
    auto *sourceStatus = makeBody(
        QStringLiteral("Выберите вложенный реестр, чтобы открыть его безопасный источник."),
        catalogActions);
    auto *openSourceButton = new QPushButton(QStringLiteral("Открыть источник"), catalogActions);
    openSourceButton->setEnabled(false);
    catalogActionsLayout->addWidget(sourceStatus, 1);
    catalogActionsLayout->addWidget(openSourceButton, 0);
    oneCoreLayout->addWidget(catalogActions);

    auto updateSourceSelection = [rootPath, sourceStatus, openSourceButton](
        QTreeWidgetItem *current, QTreeWidgetItem *) {
        if (current == nullptr) {
            sourceStatus->setText(QStringLiteral("Выберите вложенный реестр."));
            openSourceButton->setEnabled(false);
            return;
        }

        const QString localPath = current->data(0, Qt::UserRole + 1).toString();
        const QString referenceUrl = current->data(0, Qt::UserRole + 2).toString();
        const bool declaredPresent = current->data(0, Qt::UserRole + 3).toBool();
        const QUrl reference(referenceUrl);
        const QString host = reference.host().toLower();
        const bool remoteAvailable = reference.isValid()
            && reference.scheme() == QStringLiteral("https")
            && (host == QStringLiteral("github.com")
                || host.endsWith(QStringLiteral(".github.com")));
        const bool localAvailable = declaredPresent && !localPath.isEmpty()
            && QFileInfo(localPath).isFile() && pathIsInside(rootPath, localPath);
        openSourceButton->setEnabled(remoteAvailable || localAvailable);
        sourceStatus->setText(remoteAvailable
            ? QStringLiteral("Канонический источник находится во внешнем репозитории.")
            : (localAvailable
                ? QStringLiteral("Локальный источник проверен и находится внутри репозитория.")
                : QStringLiteral("Источник отсутствует; открыть его нельзя.")));
    };
    QObject::connect(catalogTree, &QTreeWidget::currentItemChanged,
                     oneCorePage, updateSourceSelection);
    QObject::connect(openSourceButton, &QPushButton::clicked, oneCorePage,
        [rootPath, catalogTree] {
            QTreeWidgetItem *current = catalogTree->currentItem();
            if (current == nullptr) return;
            const QString localPath = current->data(0, Qt::UserRole + 1).toString();
            const QString referenceUrl = current->data(0, Qt::UserRole + 2).toString();
            const bool declaredPresent = current->data(0, Qt::UserRole + 3).toBool();
            const QUrl url(referenceUrl);
            const QString host = url.host().toLower();
            if (url.isValid() && url.scheme() == QStringLiteral("https")
                && (host == QStringLiteral("github.com")
                    || host.endsWith(QStringLiteral(".github.com")))) {
                QDesktopServices::openUrl(url);
                return;
            }
            if (declaredPresent && !localPath.isEmpty()
                && QFileInfo(localPath).isFile() && pathIsInside(rootPath, localPath)) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(localPath));
            }
        });

    QObject::connect(catalogTree, &QTreeWidget::itemDoubleClicked,
                     openSourceButton, [openSourceButton](QTreeWidgetItem *, int) {
        if (openSourceButton->isEnabled()) openSourceButton->click();
    });

    QObject::connect(catalogSearch, &QLineEdit::textChanged, catalogTree,
        [catalogTree, oneCoreRoot](const QString &text) {
            if (oneCoreRoot == nullptr) return;
            const QString query = text.trimmed();
            bool anyGroupVisible = false;
            for (int groupIndex = 0; groupIndex < oneCoreRoot->childCount(); ++groupIndex) {
                QTreeWidgetItem *groupItem = oneCoreRoot->child(groupIndex);
                bool groupVisible = query.isEmpty();
                for (int catalogueIndex = 0;
                     catalogueIndex < groupItem->childCount(); ++catalogueIndex) {
                    QTreeWidgetItem *catalogueItem = groupItem->child(catalogueIndex);
                    bool catalogueMatches = query.isEmpty();
                    if (!catalogueMatches) {
                        for (int column = 0; column < catalogueItem->columnCount(); ++column) {
                            catalogueMatches = catalogueMatches
                                || catalogueItem->text(column).contains(query, Qt::CaseInsensitive);
                        }
                        catalogueMatches = catalogueMatches
                            || catalogueItem->toolTip(0).contains(query, Qt::CaseInsensitive);
                    }
                    catalogueItem->setHidden(!catalogueMatches);
                    groupVisible = groupVisible || catalogueMatches;
                }
                if (!groupVisible && !query.isEmpty()) {
                    groupVisible = groupItem->text(0).contains(query, Qt::CaseInsensitive)
                        || groupItem->toolTip(0).contains(query, Qt::CaseInsensitive);
                }
                groupItem->setHidden(!groupVisible);
                anyGroupVisible = anyGroupVisible || groupVisible;
            }
            oneCoreRoot->setHidden(!query.isEmpty() && !anyGroupVisible
                && !oneCoreRoot->text(0).contains(query, Qt::CaseInsensitive));
            oneCoreRoot->setExpanded(true);
        });

    auto *tabs = new QTabWidget(oneCorePage);
    tabs->setDocumentMode(true);
    oneCoreLayout->addWidget(tabs, 1);
    rootTabs->addTab(oneCorePage, QStringLiteral("OneCore"));

    auto catalog = std::make_shared<ApplicationCatalog>();
    QString catalogError;
    const bool catalogReady = ApplicationCatalog::load(rootPath, catalog.get(), &catalogError);
    auto *launcher = new ApplicationLauncher(rootPath, QCoreApplication::instance());
    auto launchWorkbench = [catalog, catalogReady, launcher, dialog, catalogError](const QString &id) {
        if (!catalogReady) {
            QMessageBox::warning(dialog, QStringLiteral("DAK System Center"), catalogError);
            return;
        }
        const ApplicationInfo *application = catalog->find(id);
        if (application == nullptr || !application->launchable) {
            QMessageBox::information(
                dialog, QStringLiteral("Компонент не собран"),
                QStringLiteral("%1 пока не имеет готового исполняемого пакета на этом хосте. Каталог не запускает прототипы автоматически.")
                    .arg(application == nullptr ? id : application->name));
            return;
        }
        const QString prompt = QStringLiteral(
            "Запустить %1 отдельным пользовательским процессом?\n\n"
            "Запуск выполняется без shell-интерпретатора и без повышения привилегий.")
            .arg(application->name);
        if (QMessageBox::question(dialog, QStringLiteral("Подтверждение запуска"),
                                  prompt, QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No) != QMessageBox::Yes) {
            return;
        }

        QString error;
        QProcess *process = launcher->start(*application, &error);
        if (process == nullptr) {
            QMessageBox::warning(dialog, application->name, error);
            return;
        }
        QObject::connect(process, &QProcess::finished, dialog,
            [dialog, name = application->name](int exitCode, QProcess::ExitStatus) {
                if (dialog->isVisible()) {
                    dialog->setWindowTitle(
                        QStringLiteral("DAK System Center · %1 завершён (%2)")
                            .arg(name).arg(exitCode));
                }
            });
    };

    auto addWorkbenchButton = [catalog, catalogReady, launchWorkbench](
        QVBoxLayout *pageLayout, const QString &id, const QString &label, QWidget *parentWidget) {
        auto *button = new QPushButton(label, parentWidget);
        const ApplicationInfo *application = catalogReady ? catalog->find(id) : nullptr;
        button->setEnabled(application != nullptr && application->launchable);
        button->setToolTip(application != nullptr
            ? (application->launchable ? QStringLiteral("Запуск с подтверждением пользователя")
                                       : application->description)
            : QStringLiteral("Пакет или launcher отсутствует в текущем DAK root"));
        QObject::connect(button, &QPushButton::clicked, parentWidget,
                         [launchWorkbench, id] { launchWorkbench(id); });
        pageLayout->addWidget(button);
    };

    // 1. A single catalog card exposes all ten integrated domains.
    auto *overview = new QWidget(tabs);
    auto *overviewLayout = new QVBoxLayout(overview);
    overviewLayout->setContentsMargins(16, 14, 16, 14);
    overviewLayout->addWidget(makeHeading(
        QStringLiteral("Одна системная программа. Десять связанных подсистем."), overview));
    overviewLayout->addWidget(makeBody(
        QStringLiteral("DAK System Center объединяет инструменты разработки, диагностики, устройств, "
                       "медиа, ресурсов, пакетов, изоляции, аналитики и оболочки. "
                       "Наличие раздела не означает, что отсутствующий backend уже реализован."),
        overview));

    const bool noiAvailable =
        QFileInfo(QDir(rootPath).filePath(QStringLiteral("projects/noi/ffmpeg_player.py"))).isFile();
    const bool samAvailable =
        QFileInfo(QDir(rootPath).filePath(QStringLiteral("projects/sam/sam_app.py"))).isFile();
    const bool kaskadAvailable =
        QFileInfo(QDir(rootPath).filePath(QStringLiteral("projects/kaskad/desktop/workbench_studio.py"))).isFile();
    const bool packageManagerAvailable =
        QFileInfo(QDir(rootPath).filePath(QStringLiteral("native/pkg/duckpkg.py"))).isFile();
    const bool sandboxScriptAvailable =
        QFileInfo(QDir(rootPath).filePath(QStringLiteral("native/security/dak-sandbox.py"))).isFile();
#ifdef Q_OS_LINUX
    const bool sandboxAvailable = sandboxScriptAvailable
        && !QStandardPaths::findExecutable(QStringLiteral("bwrap")).isEmpty()
        && !QStandardPaths::findExecutable(QStringLiteral("python3")).isEmpty();
#else
    const bool sandboxAvailable = false;
#endif

    addModuleRow(moduleTable, 0, QStringLiteral("Reaper Flow Studio"),
        QStringLiteral("Среда разработки и графы Reaper"),
        moduleStatus(*catalog, catalogReady, QStringLiteral("reaper-workbench")));
    addModuleRow(moduleTable, 1, QStringLiteral("Pytyliki Hardware Sentinel"),
        QStringLiteral("Мониторинг аппаратных адаптеров"),
        QStringLiteral("Нативная панель DAK; доступность датчиков зависит от хоста"));
    addModuleRow(moduleTable, 2, QStringLiteral("Noi Sovereign Viewer"),
        QStringLiteral("Локальный просмотр медиа и аудиомониторинг"),
        noiAvailable ? QStringLiteral("Источник найден; launcher требует отдельной проверки")
                     : QStringLiteral("Noi не включён в текущий DAK source bundle"));
    addModuleRow(moduleTable, 3, QStringLiteral("OPlague Device Mapper"),
        QStringLiteral("Инвентаризация устройств и подтверждаемые операции"),
        QStringLiteral("Нативная панель DAK; привилегированные действия ограничены"));
    addModuleRow(moduleTable, 4, QStringLiteral("SAM Merge Engine"),
        QStringLiteral("Слияние и контроль изменений"),
        samAvailable ? QStringLiteral("Источник найден; launcher требует отдельной проверки")
                     : QStringLiteral("Только ссылка на проект; автономный merge backend не включён"));
    addModuleRow(moduleTable, 5, QStringLiteral("Kaskad Resource Orchestrator"),
        QStringLiteral("Нагрузка и распределение ресурсов"),
        kaskadAvailable ? QStringLiteral("Workbench найден; kernel scheduler не подключён")
                        : QStringLiteral("Доступен только безопасный host resource view"));
    addModuleRow(moduleTable, 6, QStringLiteral("Builder-UPT Deployer"),
        QStringLiteral("Проверка и установка локальных пакетов"),
        packageManagerAvailable ? QStringLiteral("DAK transactional package store доступен")
                                : QStringLiteral("Пакетный backend отсутствует"));
    addModuleRow(moduleTable, 7, QStringLiteral("DIND Isolation Core"),
        QStringLiteral("Изоляция выбранной команды"),
        sandboxAvailable ? QStringLiteral("Bubblewrap sandbox доступен на этом Linux host")
                         : QStringLiteral("Нет подтверждённого Bubblewrap backend для этой платформы"));
    addModuleRow(moduleTable, 8, QStringLiteral("Potreby System Analytics"),
        QStringLiteral("Сводка аппаратных и системных показателей"),
        QStringLiteral("Read-only host summary доступен; это не kernel telemetry"));
    addModuleRow(moduleTable, 9, QStringLiteral("Kungen Shell & Launcher"),
        QStringLiteral("Единая оболочка и визуальная система"),
        QStringLiteral("Mora является основной оболочкой DAK"));

    overviewLayout->addWidget(moduleTable, 1);

    // Deployment is a system-center module, not another canonical application ID.
    auto *deploymentCard = new QFrame(overview);
    deploymentCard->setObjectName(QStringLiteral("deploymentLaunchCard"));
    deploymentCard->setStyleSheet(QStringLiteral(
        "QFrame#deploymentLaunchCard{"
        "background:qlineargradient(x1:0,y1:0,x2:1,y2:1,"
        "stop:0 rgba(255,255,255,34),stop:1 rgba(255,255,255,10));"
        "border:1px solid rgba(255,255,255,68);border-radius:14px;}"
        "QLabel{color:#F7F8F7;}"
        "QPushButton{background:#FFD84D;color:#17150A;border:1px solid #FFE98A;"
        "border-radius:9px;padding:10px 16px;font-weight:800;}"
        "QPushButton:hover{background:#FFF09A;}"
    ));
    auto *deploymentLayout = new QHBoxLayout(deploymentCard);
    deploymentLayout->setContentsMargins(16, 12, 16, 12);
    auto *deploymentText = new QVBoxLayout;
    deploymentText->addWidget(makeHeading(QStringLiteral("Duck Deployment Center"), deploymentCard));
    deploymentText->addWidget(makeBody(
        QStringLiteral("Загрузка, установка, восстановление, выбор следующей ОС и каталог пакетов. "
                       "Запись диска остаётся в существующем Live Installer."),
        deploymentCard));
    deploymentLayout->addLayout(deploymentText, 1);
    auto *deploymentButton = new QPushButton(QStringLiteral("ОТКРЫТЬ ЦЕНТР"), deploymentCard);
    deploymentButton->setMinimumHeight(44);
    QObject::connect(deploymentButton, &QPushButton::clicked, dialog,
        [rootPath, dialog] {
            DeploymentCenterDialog::open(rootPath, dialog);
        });
    deploymentLayout->addWidget(deploymentButton);
    overviewLayout->addWidget(deploymentCard);

    overviewLayout->addWidget(makeBody(
        QStringLiteral("OneCore — единственная системная точка входа. "
                       "Ниже расположены внутренние рабочие поверхности Mora: "
                       "они сохраняют прежние операции, но больше не создают отдельные верхнеуровневые пункты. "
                       "Полный числовой реестр доступен в дереве OneCore выше."),
        overview));
    overviewLayout->addWidget(makeBody(
        QStringLiteral("Источники, требования, планы и целевые объёмы показываются раздельно. "
                       "Наличие записи не выдаётся за работающий backend; привилегированные действия "
                       "по-прежнему требуют проверенного provider, capability и явного действия пользователя."),
        overview));
    overviewLayout->addStretch(1);
    tabs->addTab(overview, QStringLiteral("Обзор"));

    // 2. Reaper Flow Studio and the already federated developer workbenches.
    auto *flowPage = new QWidget(tabs);
    auto *flowLayout = new QVBoxLayout(flowPage);
    flowLayout->setContentsMargins(16, 14, 16, 14);
    flowLayout->addWidget(makeHeading(QStringLiteral("Reaper Flow Studio"), flowPage));
    flowLayout->addWidget(makeBody(
        QStringLiteral("Reaper остаётся языком и пользовательской toolchain. "
                       "DAK System Center даёт одну точку входа в зарегистрированные workbench-пакеты; "
                       "наличие проекта без собранного entrypoint не считается готовым запуском."),
        flowPage));
    addWorkbenchButton(flowLayout, QStringLiteral("reaper-workbench"),
                       QStringLiteral("Открыть Reaper Workbench"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("pytyliki-workbench"),
                       QStringLiteral("Открыть Pytyliki Workbench"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("oplague-workbench"),
                       QStringLiteral("Открыть OPlague Workbench"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("kaskad-k3-workbench"),
                       QStringLiteral("Открыть Kaskad K3 Workbench"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("kaskad-research-workbench"),
                       QStringLiteral("Kaskad Research · статус подключения"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("sam-workbench"),
                       QStringLiteral("SAM Gatehouse · статус подключения"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("potreby-workbench"),
                       QStringLiteral("Открыть Potreby Fighting Game"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("dind-workbench"),
                       QStringLiteral("DIND Studio · статус подключения"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("kungen-workbench"),
                       QStringLiteral("Kungen Handbook · статус подключения"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("noi-workbench"),
                       QStringLiteral("Открыть Noi Workbench"), flowPage);
    addWorkbenchButton(flowLayout, QStringLiteral("builder-upt-workbench"),
                       QStringLiteral("Открыть Builder-UPT"), flowPage);
    flowLayout->addStretch(1);
    tabs->addTab(flowPage, QStringLiteral("Flow / Reaper"));

    // 3. Hardware Sentinel uses the existing DAK host hardware adapter.
    QWidget *hardwarePage = createNativeHardwarePanel(QStringLiteral("hardware-monitor"), tabs);
    if (hardwarePage == nullptr) {
        hardwarePage = makeInformationPage(
            QStringLiteral("Pytyliki Hardware Sentinel"),
            QStringLiteral("Нативная hardware panel не смогла инициализироваться. "
                           "Никаких неподдерживаемых датчиков или power-control операций не подменяется эмуляцией."),
            tabs);
    }
    tabs->addTab(hardwarePage, QStringLiteral("Hardware"));

    // 4. Noi viewer role: expose the native audio endpoint panel and the real VentuSample workbench.
    auto *mediaPage = new QWidget(tabs);
    auto *mediaLayout = new QVBoxLayout(mediaPage);
    mediaLayout->setContentsMargins(12, 10, 12, 10);
    mediaLayout->addWidget(makeHeading(QStringLiteral("Noi Sovereign Viewer"), mediaPage));
    mediaLayout->addWidget(makeBody(
        QStringLiteral("В текущем DAK source bundle нет собранного Noi player target. "
                       "Поэтому здесь доступен системный мониторинг audio endpoints, "
                       "а не фиктивный видеоплеер с неподтверждённой поддержкой HDR или zero-copy."),
        mediaPage));
    QWidget *audioPanel = createNativeHardwarePanel(QStringLiteral("audio-routing"), mediaPage);
    if (audioPanel != nullptr) mediaLayout->addWidget(audioPanel, 1);
    else mediaLayout->addWidget(makeBody(
        QStringLiteral("Нативный audio endpoint backend недоступен на этой платформе."), mediaPage));
    addWorkbenchButton(mediaLayout, QStringLiteral("ventusample-workbench"),
                       QStringLiteral("Открыть VentuSample Workbench"), mediaPage);
    tabs->addTab(mediaPage, QStringLiteral("Media"));

    // 5. OPlague Device Mapper reuses the DAK driver inventory panel.
    QWidget *devicePage = createNativeHardwarePanel(QStringLiteral("driver-manager"), tabs);
    if (devicePage == nullptr) {
        devicePage = makeInformationPage(
            QStringLiteral("OPlague Device Mapper"),
            QStringLiteral("Нативная панель устройств недоступна на этой платформе. "
                           "Установка драйверов, firmware и изменение системных классов "
                           "не выполняются в автоматическом режиме."),
            tabs);
    }
    tabs->addTab(devicePage, QStringLiteral("Devices"));

    // 6. SAM remains explicit and fail-closed until its merge runtime is federated into DAK.
    auto *mergePage = makeInformationPage(
        QStringLiteral("SAM Merge Engine"),
        QStringLiteral("DAK System Center объединяет точку входа и контроль статуса, "
                       "но не запускает автономное слияние без подключённого SAM runtime. "
                       "В текущем DAK tree присутствует проектная ссылка projects/sam/README.md, "
                       "а исполняемый merge application не зарегистрирован.\n\n"
                       "До появления версии SAM с проверяемым entrypoint эта секция остаётся "
                       "read-only: она не меняет Git refs, не обходит branch protection и "
                       "не выполняет автоматический merge."),
        tabs);
    tabs->addTab(mergePage, QStringLiteral("Merge / SAM"));

    // 7. Kaskad displays host resource facts, not privileged kernel scheduling controls.
    auto *resourcePage = new QWidget(tabs);
    auto *resourceLayout = new QVBoxLayout(resourcePage);
    resourceLayout->setContentsMargins(16, 14, 16, 14);
    resourceLayout->addWidget(makeHeading(
        QStringLiteral("Kaskad Resource Orchestrator"), resourcePage));
    resourceLayout->addWidget(makeBody(
        QStringLiteral("Ниже — безопасная сводка возможностей текущего host. "
                       "Она не меняет affinity, voltage, frequency или kernel scheduler policy."),
        resourcePage));
    auto *resourceFacts = new QLabel(resourcePage);
    resourceFacts->setWordWrap(true);
    resourceFacts->setTextInteractionFlags(Qt::TextSelectableByMouse);
    resourceFacts->setStyleSheet(QStringLiteral(
        "background:#11161A;border:1px solid #414B4D;border-radius:8px;"
        "padding:14px;color:#F4F6F3;font-family:monospace;"));
    auto refreshResourceFacts = [resourceFacts] {
        QStringList lines;
        lines << QStringLiteral("CPU logical threads: %1").arg(QThread::idealThreadCount());
        lines << QStringLiteral("Architecture: %1").arg(QSysInfo::currentCpuArchitecture());
        lines << QStringLiteral("Platform: %1").arg(QSysInfo::prettyProductName());
        QStorageInfo storage = QStorageInfo::root();
        storage.refresh();
        if (storage.isValid() && storage.isReady()) {
            lines << QStringLiteral("Root volume total: %1 MiB")
                .arg(storage.bytesTotal() / (1024 * 1024));
            lines << QStringLiteral("Root volume available: %1 MiB")
                .arg(storage.bytesAvailable() / (1024 * 1024));
        } else {
            lines << QStringLiteral("Root volume: unavailable");
        }
        lines << QStringLiteral("Sampling time: %1")
            .arg(QDateTime::currentDateTime().toString(Qt::ISODate));
        resourceFacts->setText(lines.join(QLatin1Char('\n')));
    };
    auto *refreshResources = new QPushButton(QStringLiteral("Обновить сводку"), resourcePage);
    QObject::connect(refreshResources, &QPushButton::clicked, resourcePage,
                     refreshResourceFacts);
    refreshResourceFacts();
    resourceLayout->addWidget(resourceFacts, 1);
    resourceLayout->addWidget(refreshResources, 0, Qt::AlignLeft);
    resourceLayout->addWidget(makeBody(
        kaskadAvailable
            ? QStringLiteral("Kaskad workbench source найден, но активный kernel scheduler DAK "
                             "не получает от этой панели команды управления.")
            : QStringLiteral("Kaskad workbench не включён как исполняемый пакет в этот root."),
        resourcePage));
    tabs->addTab(resourcePage, QStringLiteral("Resources"));

    // 8. Builder-UPT role is backed by DAK's real, transactional, hook-free package store.
    auto *packagePage = new QWidget(tabs);
    auto *packageLayout = new QVBoxLayout(packagePage);
    packageLayout->setContentsMargins(16, 14, 16, 14);
    packageLayout->addWidget(makeHeading(
        QStringLiteral("Builder-UPT Deployer · DAK Package Store"), packagePage));
    packageLayout->addWidget(makeBody(
        QStringLiteral("Пакетный backend DAK работает в пользовательском каталоге. "
                       "Архивы проверяются по manifest и SHA-256; символьные ссылки, "
                       "специальные файлы и install hooks не принимаются. "
                       "Это не шифрованный контейнер и не kernel updater."),
        packagePage));

    auto *packageList = new QListWidget(packagePage);
    packageList->setSelectionMode(QAbstractItemView::SingleSelection);
    auto *packageOutput = new QPlainTextEdit(packagePage);
    packageOutput->setReadOnly(true);
    packageOutput->setMaximumBlockCount(300);
    packageOutput->setPlaceholderText(QStringLiteral("Здесь появится результат операции с пакетами."));
    auto *packageButtons = new QHBoxLayout;
    auto *refreshPackages = new QPushButton(QStringLiteral("Обновить список"), packagePage);
    auto *installPackage = new QPushButton(QStringLiteral("Установить архив…"), packagePage);
    auto *verifyPackage = new QPushButton(QStringLiteral("Проверить"), packagePage);
    auto *removePackage = new QPushButton(QStringLiteral("Удалить"), packagePage);
    packageButtons->addWidget(refreshPackages);
    packageButtons->addWidget(installPackage);
    packageButtons->addWidget(verifyPackage);
    packageButtons->addWidget(removePackage);
    packageLayout->addWidget(packageList, 1);
    packageLayout->addLayout(packageButtons);
    packageLayout->addWidget(packageOutput, 1);

    const QString packageScript =
        QDir(rootPath).filePath(QStringLiteral("native/pkg/duckpkg.py"));
    const QString packageDataRoot = QDir(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
        .filePath(QStringLiteral("packages"));
    QStringList pythonPrefix;
    const QString pythonProgram = findPython(&pythonPrefix);
    const bool packageBackendReady =
        QFileInfo(packageScript).isFile()
        && !pythonProgram.isEmpty()
        && QDir().mkpath(packageDataRoot);
    for (QPushButton *button : {refreshPackages, installPackage, verifyPackage, removePackage})
        button->setEnabled(packageBackendReady);

    using PackageCompletion = std::function<void(const QString &, int)>;
    auto runPackageCommand = [packagePage, packageOutput, packageScript,
        packageDataRoot, pythonProgram, pythonPrefix](const QString &action,
        const QStringList &arguments, PackageCompletion completion) {
        if (packagePage->property("dakPackageBusy").toBool()) return;
        if (pythonProgram.isEmpty()) {
            packageOutput->setPlainText(QStringLiteral("Python 3 runtime is not installed."));
            return;
        }
        packagePage->setProperty("dakPackageBusy", true);
        auto *process = new QProcess(packagePage);
        process->setProcessChannelMode(QProcess::MergedChannels);
        QStringList command = pythonPrefix;
        command << packageScript << QStringLiteral("--root") << packageDataRoot << action;
        command.append(arguments);
        process->setProgram(pythonProgram);
        process->setArguments(command);
        QObject::connect(process,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished), packagePage,
            [process, packagePage, packageOutput, completion](
                int exitCode, QProcess::ExitStatus) {
                const QString result = QString::fromLocal8Bit(process->readAll());
                packageOutput->setPlainText(result.trimmed().isEmpty()
                    ? QStringLiteral("Операция завершилась без текстового вывода.")
                    : result);
                packagePage->setProperty("dakPackageBusy", false);
                if (completion) completion(result, exitCode);
                process->deleteLater();
            });
        QObject::connect(process, &QProcess::errorOccurred, packagePage,
            [packageOutput, packagePage, process](QProcess::ProcessError) {
                packageOutput->setPlainText(
                    QStringLiteral("Не удалось запустить package manager: %1")
                        .arg(process->errorString()));
                packagePage->setProperty("dakPackageBusy", false);
                process->deleteLater();
            });
        process->start();
    };

    QObject::connect(refreshPackages, &QPushButton::clicked, packagePage,
        [runPackageCommand, packageList] {
            runPackageCommand(QStringLiteral("list"), {},
                [packageList](const QString &result, int exitCode) {
                    packageList->clear();
                    if (exitCode != 0) return;
                    const QStringList lines = result.split(
                        QLatin1Char('\n'), Qt::SkipEmptyParts);
                    const QRegularExpression record(
                        QStringLiteral("^([a-z0-9][a-z0-9._+-]{0,63})\\s+([A-Za-z0-9][A-Za-z0-9._+-]{0,63})$"));
                    for (const QString &line : lines) {
                        const auto match = record.match(line.trimmed());
                        if (!match.hasMatch()) continue;
                        auto *item = new QListWidgetItem(
                            match.captured(1) + QLatin1Char(' ') + match.captured(2),
                            packageList);
                        item->setData(Qt::UserRole, match.captured(1));
                        item->setData(Qt::UserRole + 1, match.captured(2));
                    }
                });
        });

    QObject::connect(installPackage, &QPushButton::clicked, packagePage,
        [packagePage, runPackageCommand] {
            const QString archive = QFileDialog::getOpenFileName(
                packagePage, QStringLiteral("Выбрать DAK package archive"),
                QDir::homePath(),
                QStringLiteral("DAK packages (*.tar *.tar.gz *.tgz *.tar.xz);;All files (*.*)"));
            if (archive.isEmpty()) return;
            if (QMessageBox::question(
                    packagePage, QStringLiteral("Установка пакета"),
                    QStringLiteral("Установить выбранный пакет в пользовательский каталог DAK?\n\n"
                                   "Установка не запускает hooks и не требует прав администратора."),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
                return;
            }
            runPackageCommand(QStringLiteral("install"), {archive}, {});
        });

    QObject::connect(verifyPackage, &QPushButton::clicked, packagePage,
        [packagePage, packageList, runPackageCommand] {
            const QListWidgetItem *item = packageList->currentItem();
            if (item == nullptr) {
                QMessageBox::information(packagePage, QStringLiteral("Проверка пакета"),
                                         QStringLiteral("Выберите пакет в списке."));
                return;
            }
            runPackageCommand(QStringLiteral("verify"),
                              {item->data(Qt::UserRole).toString()}, {});
        });

    QObject::connect(removePackage, &QPushButton::clicked, packagePage,
        [packagePage, packageList, runPackageCommand] {
            const QListWidgetItem *item = packageList->currentItem();
            if (item == nullptr) {
                QMessageBox::information(packagePage, QStringLiteral("Удаление пакета"),
                                         QStringLiteral("Выберите пакет в списке."));
                return;
            }
            const QString name = item->data(Qt::UserRole).toString();
            const QString version = item->data(Qt::UserRole + 1).toString();
            if (QMessageBox::question(
                    packagePage, QStringLiteral("Удаление пакета"),
                    QStringLiteral("Удалить %1 %2 из пользовательского каталога?")
                        .arg(name, version),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
                return;
            }
            runPackageCommand(QStringLiteral("remove"), {name, version}, {});
        });

    if (!packageBackendReady) {
        packageOutput->setPlainText(
            QStringLiteral("Package manager unavailable: требуется native/pkg/duckpkg.py и Python 3."));
    }
    tabs->addTab(packagePage, QStringLiteral("Packages"));

    // 9. DIND's single-command isolation uses the checked-in fail-closed Bubblewrap runner.
    auto *isolationPage = new QWidget(tabs);
    auto *isolationLayout = new QVBoxLayout(isolationPage);
    isolationLayout->setContentsMargins(16, 14, 16, 14);
    isolationLayout->addWidget(makeHeading(
        QStringLiteral("DIND Isolation Core · Bubblewrap"), isolationPage));
    isolationLayout->addWidget(makeBody(
        QStringLiteral("Изоляция доступна только на Linux, если установлен Bubblewrap. "
                       "DAK отказывается от запуска без sandbox backend и не переключается "
                       "на обычный unsandboxed процесс. Выбранная рабочая папка монтируется read-only."),
        isolationPage));
    auto *isolationStatus = makeBody(QStringLiteral("Проверка sandbox backend…"), isolationPage);
    auto *runIsolated = new QPushButton(
        QStringLiteral("Выбрать рабочую папку и запустить программу изолированно…"),
        isolationPage);
    auto *isolationOutput = new QPlainTextEdit(isolationPage);
    isolationOutput->setReadOnly(true);
    isolationLayout->addWidget(isolationStatus);
    isolationLayout->addWidget(runIsolated, 0, Qt::AlignLeft);
    isolationLayout->addWidget(isolationOutput, 1);

    const QString sandboxScript =
        QDir(rootPath).filePath(QStringLiteral("native/security/dak-sandbox.py"));
#ifdef Q_OS_LINUX
    QStringList sandboxPythonPrefix;
    const QString sandboxPython = findPython(&sandboxPythonPrefix);
    const QString bwrap = QStandardPaths::findExecutable(QStringLiteral("bwrap"));
    const bool isolationReady = sandboxScriptAvailable && !sandboxPython.isEmpty() && !bwrap.isEmpty();
    if (isolationReady) {
        isolationStatus->setText(QStringLiteral(
            "Готово: Bubblewrap найден. Запуск будет непривилегированным, с read-only workspace, "
            "без сети, с лимитами CPU/RAM/файлов/процессов и таймаутом."));
    } else {
        isolationStatus->setText(QStringLiteral(
            "Недоступно: установите Bubblewrap и Python 3. Небезопасный fallback отключён."));
    }
    runIsolated->setEnabled(isolationReady);
    QObject::connect(runIsolated, &QPushButton::clicked, isolationPage,
        [isolationPage, isolationOutput, sandboxScript, sandboxPython,
         sandboxPythonPrefix] {
            const QString workspace = QFileDialog::getExistingDirectory(
                isolationPage, QStringLiteral("Выбрать рабочую папку"),
                QDir::homePath());
            if (workspace.isEmpty()) return;
            const QString executable = QFileDialog::getOpenFileName(
                isolationPage, QStringLiteral("Выбрать executable внутри рабочей папки"),
                workspace);
            if (executable.isEmpty()) return;

            const QString canonicalWorkspace = QFileInfo(workspace).canonicalFilePath();
            const QString canonicalExecutable = QFileInfo(executable).canonicalFilePath();
            if (canonicalWorkspace.isEmpty() || canonicalExecutable.isEmpty()
                || !pathIsInside(canonicalWorkspace, canonicalExecutable)
                || !QFileInfo(canonicalExecutable).isExecutable()) {
                QMessageBox::warning(isolationPage, QStringLiteral("Sandbox"),
                    QStringLiteral("Executable должен находиться внутри выбранной рабочей папки и иметь право запуска."));
                return;
            }
            const QString relative = QDir(canonicalWorkspace).relativeFilePath(canonicalExecutable);
            const QString sandboxTarget = QStringLiteral("/workspace/")
                + QDir::fromNativeSeparators(relative);
            QStringList command = sandboxPythonPrefix;
            command << sandboxScript
                    << QStringLiteral("--workspace") << canonicalWorkspace
                    << QStringLiteral("--read-only")
                    << QStringLiteral("--")
                    << sandboxTarget;
            auto *process = new QProcess(isolationPage);
            process->setProgram(sandboxPython);
            process->setArguments(command);
            process->setProcessChannelMode(QProcess::MergedChannels);
            QObject::connect(process, &QProcess::readyRead, isolationPage,
                [process, isolationOutput] {
                    isolationOutput->appendPlainText(QString::fromLocal8Bit(process->readAll()));
                });
            QObject::connect(process, &QProcess::finished, isolationPage,
                [process, isolationOutput](int code, QProcess::ExitStatus) {
                    const QString tail = QString::fromLocal8Bit(process->readAll());
                    if (!tail.isEmpty()) isolationOutput->appendPlainText(tail);
                    isolationOutput->appendPlainText(
                        QStringLiteral("\nSandbox process exited with code %1.").arg(code));
                    process->deleteLater();
                });
            isolationOutput->appendPlainText(
                QStringLiteral("Starting isolated read-only process: %1").arg(sandboxTarget));
            process->start();
        });
#else
    runIsolated->setEnabled(false);
    isolationStatus->setText(QStringLiteral(
        "Текущий DAK sandbox backend поддерживает Bubblewrap только на Linux. "
        "Windows isolation provider ещё не подключён."));
#endif
    tabs->addTab(isolationPage, QStringLiteral("Isolation"));

    // 10. Potreby analytics and Kungen/Mora shell complete the one-app surface.
    auto *analyticsPage = new QWidget(tabs);
    auto *analyticsLayout = new QVBoxLayout(analyticsPage);
    analyticsLayout->setContentsMargins(16, 14, 16, 14);
    analyticsLayout->addWidget(makeHeading(
        QStringLiteral("Potreby System Analytics"), analyticsPage));
    analyticsLayout->addWidget(makeBody(
        QStringLiteral("Read-only сводка host-среды. Здесь намеренно нет выдуманных "
                       "значений температуры, напряжения, cache hit-rate или задержек IPC: "
                       "они появятся только через подтверждённый telemetry provider."),
        analyticsPage));
    auto *hostFacts = new QLabel(analyticsPage);
    hostFacts->setWordWrap(true);
    hostFacts->setTextInteractionFlags(Qt::TextSelectableByMouse);
    hostFacts->setStyleSheet(QStringLiteral(
        "background:#11161A;border:1px solid #414B4D;border-radius:8px;"
        "padding:14px;color:#F4F6F3;font-family:monospace;"));
    auto refreshHostFacts = [hostFacts] {
        QStringList lines;
        lines << QStringLiteral("OS: %1").arg(QSysInfo::prettyProductName());
        lines << QStringLiteral("Kernel: %1").arg(QSysInfo::kernelType())
              + QStringLiteral(" ") + QSysInfo::kernelVersion();
        lines << QStringLiteral("Architecture: %1").arg(QSysInfo::currentCpuArchitecture());
        lines << QStringLiteral("Logical CPU threads: %1").arg(QThread::idealThreadCount());
        QStorageInfo storage = QStorageInfo::root();
        storage.refresh();
        if (storage.isValid() && storage.isReady()) {
            lines << QStringLiteral("Root storage available: %1 MiB")
                .arg(storage.bytesAvailable() / (1024 * 1024));
        }
        lines << QStringLiteral("Captured: %1")
            .arg(QDateTime::currentDateTime().toString(Qt::ISODate));
        hostFacts->setText(lines.join(QLatin1Char('\n')));
    };
    auto *refreshHost = new QPushButton(QStringLiteral("Обновить host snapshot"), analyticsPage);
    QObject::connect(refreshHost, &QPushButton::clicked, analyticsPage, refreshHostFacts);
    refreshHostFacts();
    analyticsLayout->addWidget(hostFacts, 1);
    analyticsLayout->addWidget(refreshHost, 0, Qt::AlignLeft);
    tabs->addTab(analyticsPage, QStringLiteral("Analytics"));

    auto *shellPage = makeInformationPage(
        QStringLiteral("Kungen Shell & Launcher · Mora"),
        QStringLiteral("Mora остаётся единственной основной графической оболочкой DAK. "
                       "DAK System Center встроен в её нативный каталог как один системный инструмент; "
                       "отдельный конкурирующий launcher или второй desktop process не создаётся.\n\n"
                       "Визуальные токены берутся из mora/theme.json: тёмная поверхность, "
                       "светлый текст и жёлтый акцент DAK. Разделы выше — вкладки одной программы, "
                       "а не отдельные устанавливаемые приложения."),
        tabs);
    tabs->addTab(shellPage, QStringLiteral("Mora / Shell"));

    dialog->show();
}
