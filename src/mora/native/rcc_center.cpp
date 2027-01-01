#include "rcc_center.h"

#include "rcc_headphones.h"
#include "rcc_usage_journal.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPair>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSettings>
#include <QSharedPointer>
#include <QSplitter>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QTreeWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

#ifndef DAK_RCC_LANGUAGE_MATRIX_PATH
#define DAK_RCC_LANGUAGE_MATRIX_PATH ""
#endif
#ifndef DAK_MORA_CATALOG_PATH
#define DAK_MORA_CATALOG_PATH "mora/apps.json"
#endif
#ifndef DAK_RCC_C_COMPILER_PATH
#define DAK_RCC_C_COMPILER_PATH ""
#endif
#ifndef DAK_RCC_CXX_COMPILER_PATH
#define DAK_RCC_CXX_COMPILER_PATH ""
#endif

namespace {

struct RccCandidate {
    QString id;
    QString surfaceId;
    QString title;
    QString layerId;
    QString reason;
    int score = 0;
    RccUsageAggregate evidence;
};

struct LanguageProfile {
    QString id;
    QString name;
    QStringList primary;
    QStringList additional;
    QString activation;
};

QStringList candidateLanguages(const LanguageProfile &profile);

QStringList jsonStrings(const QJsonValue &value)
{
    QStringList result;
    for (const QJsonValue &entry : value.toArray()) {
        const QString item = entry.toString().trimmed();
        if (!item.isEmpty()) result.push_back(item);
    }
    return result;
}

QJsonObject loadJsonObject(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    return error.error == QJsonParseError::NoError && document.isObject()
        ? document.object() : QJsonObject{};
}

QJsonObject loadCatalogue()
{
    QJsonObject catalog = loadJsonObject(QString::fromUtf8(DAK_MORA_CATALOG_PATH));
    if (!catalog.isEmpty()) return catalog;

    const QString installed = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("../share/duck/mora/apps.json"));
    return loadJsonObject(installed);
}

QJsonObject loadLanguageMatrix()
{
    const QString configured = QString::fromUtf8(DAK_RCC_LANGUAGE_MATRIX_PATH);
    QJsonObject matrix = loadJsonObject(configured);
    if (!matrix.isEmpty()) return matrix;

    const QString installed = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("../share/duck/rcc/language_matrix.v1.json"));
    return loadJsonObject(installed);
}

QHash<QString, QJsonObject> indexApplications(const QJsonObject &catalog)
{
    QHash<QString, QJsonObject> result;
    const QStringList sections{
        QStringLiteral("built_in_apps"),
        QStringLiteral("ecosystem_workbenches"),
        QStringLiteral("native_host_apps")
    };
    for (const QString &section : sections) {
        for (const QJsonValue &value : catalog.value(section).toArray()) {
            if (!value.isObject()) continue;
            const QJsonObject app = value.toObject();
            const QString id = app.value(QStringLiteral("id")).toString();
            if (!id.isEmpty()) result.insert(id, app);
        }
    }
    return result;
}

QString appName(const QString &surfaceId, const QHash<QString, QJsonObject> &apps)
{
    const QJsonObject app = apps.value(surfaceId);
    const QString name = app.value(QStringLiteral("name")).toString();
    return name.isEmpty() ? surfaceId : name;
}

QString appCategory(const QString &surfaceId, const QHash<QString, QJsonObject> &apps)
{
    return apps.value(surfaceId).value(QStringLiteral("category")).toString().toLower();
}

QString chooseLayer(const QString &surfaceId, const QString &category)
{
    if (surfaceId == QStringLiteral("cockos") ||
        surfaceId == QStringLiteral("audio-routing") ||
        category.contains(QStringLiteral("audio"))) {
        return QStringLiteral("process-services");
    }
    if (category.contains(QStringLiteral("game")) ||
        category.contains(QStringLiteral("gaming"))) {
        return QStringLiteral("game-runtime");
    }
    if (category.contains(QStringLiteral("system")) ||
        category.contains(QStringLiteral("security")) ||
        category.contains(QStringLiteral("recovery"))) {
        return QStringLiteral("system-utilities");
    }
    if (category.contains(QStringLiteral("ecosystem"))) {
        return QStringLiteral("process-services");
    }
    return QStringLiteral("mora-desktop");
}

LanguageProfile findLayerProfile(const QJsonObject &matrix, const QString &layerId)
{
    const QList<QPair<QString, QString>> sections{
        {QStringLiteral("Системные слои"), QStringLiteral("system_layers")},
        {QStringLiteral("Графика и GUI"), QStringLiteral("graphics_gui")}
    };
    for (const auto &section : sections) {
        for (const QJsonValue &value : matrix.value(section.second).toArray()) {
            const QJsonObject item = value.toObject();
            if (item.value(QStringLiteral("id")).toString() != layerId) continue;
            return {
                layerId,
                item.value(QStringLiteral("name")).toString(),
                jsonStrings(item.value(QStringLiteral("primary"))),
                jsonStrings(item.value(QStringLiteral("additional"))),
                item.value(QStringLiteral("activation")).toString()
            };
        }
    }
    return {};
}

QString findAvailableExecutable(const QStringList &names)
{
    for (const QString &name : names) {
        const QString path = QStandardPaths::findExecutable(name);
        if (!path.isEmpty()) return path;
    }
    return {};
}

QString toolchainStatus(const QString &language, const QJsonObject &matrix)
{
    if (language == QStringLiteral("C") || language == QStringLiteral("C11")) {
        const QString configured = QString::fromUtf8(DAK_RCC_C_COMPILER_PATH);
        if (!configured.isEmpty() && QFileInfo::exists(configured)) {
            return QStringLiteral("Найден: ") + configured;
        }
    } else if (language == QStringLiteral("C++")) {
        const QString configured = QString::fromUtf8(DAK_RCC_CXX_COMPILER_PATH);
        if (!configured.isEmpty() && QFileInfo::exists(configured)) {
            return QStringLiteral("Найден: ") + configured;
        }
    }

    const QJsonObject tools = matrix.value(QStringLiteral("toolchains")).toObject();
    const QString executable = findAvailableExecutable(jsonStrings(tools.value(language)));
    if (!executable.isEmpty()) return QStringLiteral("Найден: ") + executable;

    if (language == QStringLiteral("Reaper")) {
        return QStringLiteral("Компилятор Reaper не найден в PATH; требуется собрать или указать toolchain.");
    }
    if (language == QStringLiteral("Pytyliki")) {
        return QStringLiteral("Исполняемый Pytyliki не найден в PATH; исходники/пакет сами по себе не являются компилятором.");
    }
    return QStringLiteral("Не найден в PATH");
}

int candidateScore(const RccUsageAggregate &usage)
{
    const int raw = 22 + usage.opens * 7 + usage.missingSurfaces * 17 +
                    usage.partialSurfaces * 10 + usage.failedActions * 16;
    return qBound(1, raw, 99);
}

QVector<RccCandidate> analyzeBehavior(const QVector<RccUsageAggregate> &usage,
                                      const QHash<QString, QJsonObject> &apps)
{
    QVector<RccCandidate> result;
    for (const RccUsageAggregate &row : usage) {
        if (row.opens == 0) continue;
        const QString category = appCategory(row.surfaceId, apps);
        const bool isAudio = row.surfaceId == QStringLiteral("cockos") ||
                             row.surfaceId == QStringLiteral("audio-routing") ||
                             category.contains(QStringLiteral("audio"));
        const bool repeated = row.opens >= 2;
        const bool hasGap = row.missingSurfaces > 0 || row.partialSurfaces > 0 ||
                            row.failedActions > 0;
        if (!repeated && !hasGap) continue;

        RccCandidate candidate;
        candidate.surfaceId = row.surfaceId;
        candidate.evidence = row;
        candidate.score = candidateScore(row);
        candidate.layerId = chooseLayer(row.surfaceId, category);

        if (isAudio) {
            candidate.id = QStringLiteral("audio.userland-completion");
            candidate.title = QStringLiteral("Достроить управление аудио");
            candidate.reason =
                QStringLiteral("%1: открытий %2, отсутствующих поверхностей %3, частичных поверхностей %4, ошибок запуска %5. ")
                    .arg(appName(row.surfaceId, apps))
                    .arg(row.opens)
                    .arg(row.missingSurfaces)
                    .arg(row.partialSurfaces)
                    .arg(row.failedActions) +
                QStringLiteral("В каталоге уже описан audio-endpoint-routing; нужно проверить связку Mora → audio service → WASAPI/PipeWire. ");
            if (row.surfaceId == QStringLiteral("cockos")) {
                candidate.reason += QStringLiteral("Cockos используется как обычное приложение; RCC не заменяет его панель.");
            }
        } else {
            candidate.id = QStringLiteral("surface.") + row.surfaceId;
            candidate.title = QStringLiteral("Достроить поверхность: ") + appName(row.surfaceId, apps);
            candidate.reason =
                QStringLiteral("%1: открытий %2, отсутствующих поверхностей %3, частичных поверхностей %4, ошибок запуска %5. ")
                    .arg(appName(row.surfaceId, apps))
                    .arg(row.opens)
                    .arg(row.missingSurfaces)
                    .arg(row.partialSurfaces)
                    .arg(row.failedActions) +
                QStringLiteral("Предлагается сначала уточнить контракт и зависимости, затем подготовить user-space или release-план выбранного слоя.");
        }
        const auto duplicate = std::find_if(result.begin(), result.end(),
            [&candidate](const RccCandidate &existing) { return existing.id == candidate.id; });
        if (duplicate == result.end()) {
            result.push_back(candidate);
        } else {
            duplicate->score = qMax(duplicate->score, candidate.score);
            duplicate->evidence.opens += candidate.evidence.opens;
            duplicate->evidence.missingSurfaces += candidate.evidence.missingSurfaces;
            duplicate->evidence.partialSurfaces += candidate.evidence.partialSurfaces;
            duplicate->evidence.failedActions += candidate.evidence.failedActions;
            duplicate->evidence.completedActions += candidate.evidence.completedActions;
            duplicate->reason += QStringLiteral("\nДополнительный сигнал: ") + candidate.surfaceId;
        }
    }

    std::sort(result.begin(), result.end(),
        [](const RccCandidate &left, const RccCandidate &right) {
            if (left.score != right.score) return left.score > right.score;
            return left.title < right.title;
        });
    return result;
}

QString isoDate(qint64 timestampMs)
{
    return timestampMs > 0
        ? QDateTime::fromMSecsSinceEpoch(timestampMs).toString(Qt::ISODate)
        : QStringLiteral("—");
}

bool writeCandidatePlan(const RccCandidate &candidate,
                        const LanguageProfile &profile,
                        const QJsonObject &matrix,
                        const QJsonObject &catalog,
                        QString *writtenPath,
                        QString *error)
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (base.isEmpty()) {
        if (error) *error = QStringLiteral("Не найден пользовательский каталог данных Mora.");
        return false;
    }

    const QString planDirectory = QDir(base).filePath(QStringLiteral("rcc/plans"));
    if (!QDir().mkpath(planDirectory)) {
        if (error) *error = QStringLiteral("Не удалось создать локальный каталог RCC plans.");
        return false;
    }

    QJsonObject evidence;
    evidence.insert(QStringLiteral("surface_id"), candidate.surfaceId);
    evidence.insert(QStringLiteral("opens"), candidate.evidence.opens);
    evidence.insert(QStringLiteral("missing_surfaces"), candidate.evidence.missingSurfaces);
    evidence.insert(QStringLiteral("partial_surfaces"), candidate.evidence.partialSurfaces);
    evidence.insert(QStringLiteral("failed_actions"), candidate.evidence.failedActions);
    evidence.insert(QStringLiteral("completed_actions"), candidate.evidence.completedActions);
    evidence.insert(QStringLiteral("last_seen"), isoDate(candidate.evidence.lastSeenMs));

    QJsonObject toolchains;
    for (const QString &language : candidateLanguages(profile)) {
        toolchains.insert(language, toolchainStatus(language, matrix));
    }

    QJsonObject plan;
    plan.insert(QStringLiteral("schema"), QStringLiteral("duck.rcc.plan.v1"));
    plan.insert(QStringLiteral("candidate_id"), candidate.id);
    plan.insert(QStringLiteral("title"), candidate.title);
    plan.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    plan.insert(QStringLiteral("state"), QStringLiteral("proposal-only"));
    plan.insert(QStringLiteral("origin"), QStringLiteral("local-mora-usage-journal"));
    plan.insert(QStringLiteral("target_layer"), candidate.layerId);
    plan.insert(QStringLiteral("target_surface"), candidate.surfaceId);
    plan.insert(QStringLiteral("layer_name"), profile.name);
    plan.insert(QStringLiteral("primary_languages"), QJsonArray::fromStringList(profile.primary));
    plan.insert(QStringLiteral("additional_languages"), QJsonArray::fromStringList(profile.additional));
    plan.insert(QStringLiteral("activation_policy"), profile.activation);
    plan.insert(QStringLiteral("behavior_evidence"), evidence);
    plan.insert(QStringLiteral("toolchains"), toolchains);
    plan.insert(QStringLiteral("catalogue_schema"), catalog.value(QStringLiteral("schema_version")));
    plan.insert(QStringLiteral("matrix_schema"), matrix.value(QStringLiteral("schema_version")));
    plan.insert(QStringLiteral("trust_boundary"), QJsonObject{
        {QStringLiteral("user_input_content_recorded"), false},
        {QStringLiteral("keystrokes_recorded"), false},
        {QStringLiteral("audio_recorded"), false},
        {QStringLiteral("network_upload"), false},
        {QStringLiteral("generated_code_authorized"), false},
        {QStringLiteral("kernel_or_driver_hot_patch"), false}
    });
    plan.insert(QStringLiteral("next_steps"), QJsonArray{
        QStringLiteral("inspect existing providers and ABI"),
        QStringLiteral("complete typed contract from repository evidence"),
        QStringLiteral("verify every primary toolchain"),
        QStringLiteral("prepare a bounded implementation and tests"),
        QStringLiteral("request any required permissions explicitly"),
        QStringLiteral("choose layer-specific release or user-space activation")
    });

    const QString safeName = candidate.id;
    const QString path = QDir(planDirectory).filePath(safeName + QStringLiteral(".json"));
    QSaveFile file(path);
    const QByteArray bytes = QJsonDocument(plan).toJson(QJsonDocument::Indented);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(bytes) != bytes.size() || !file.commit()) {
        if (error) *error = QStringLiteral("Не удалось атомарно записать RCC plan.");
        return false;
    }
    if (writtenPath) *writtenPath = path;
    return true;
}

QStringList candidateLanguages(const LanguageProfile &profile)
{
    QStringList result = profile.primary;
    for (const QString &language : profile.additional) {
        if (!result.contains(language)) result.push_back(language);
    }
    return result;
}

QWidget *buildLanguageMatrixPage(const QJsonObject &matrix)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto *intro = new QLabel(
        QStringLiteral("Матрица сохраняет распределение языков по слоям Duck. Наличие записи в матрице не означает, что компилятор установлен или что данный слой уже реализован. RCC проверяет фактические инструменты отдельно."),
        page);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *tabs = new QTabWidget(page);
    const QList<QPair<QString, QString>> sections{
        {QStringLiteral("Системные слои"), QStringLiteral("system_layers")},
        {QStringLiteral("Графика и GUI"), QStringLiteral("graphics_gui")}
    };
    for (const auto &section : sections) {
        auto *tree = new QTreeWidget(tabs);
        tree->setColumnCount(4);
        tree->setHeaderLabels({
            QStringLiteral("Подсистема"),
            QStringLiteral("Основной язык"),
            QStringLiteral("Дополнительный"),
            QStringLiteral("Подключение")
        });
        tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(2, QHeaderView::Stretch);
        tree->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        for (const QJsonValue &value : matrix.value(section.second).toArray()) {
            const QJsonObject item = value.toObject();
            auto *row = new QTreeWidgetItem(tree);
            row->setText(0, item.value(QStringLiteral("name")).toString());
            row->setText(1, jsonStrings(item.value(QStringLiteral("primary"))).join(QStringLiteral(", ")));
            row->setText(2, jsonStrings(item.value(QStringLiteral("additional"))).join(QStringLiteral(", ")));
            row->setText(3, item.value(QStringLiteral("activation")).toString());
            row->setData(0, Qt::UserRole, item.value(QStringLiteral("id")).toString());
        }
        tree->setAlternatingRowColors(true);
        tree->setRootIsDecorated(false);
        tabs->addTab(tree, section.first);
    }
    layout->addWidget(tabs, 1);

    auto *toolchainGroup = new QGroupBox(QStringLiteral("Обнаруженные компиляторы и инструменты"), page);
    auto *toolchainLayout = new QVBoxLayout(toolchainGroup);
    auto *toolchainText = new QTextBrowser(toolchainGroup);
    toolchainText->setOpenExternalLinks(false);
    const QJsonObject tools = matrix.value(QStringLiteral("toolchains")).toObject();
    QStringList languages = tools.keys();
    languages.sort(Qt::CaseInsensitive);
    QString output;
    for (const QString &language : languages) {
        output += language + QStringLiteral(" — ") + toolchainStatus(language, matrix) + QLatin1Char('\n');
    }
    toolchainText->setPlainText(output);
    toolchainText->setMaximumHeight(220);
    toolchainLayout->addWidget(toolchainText);
    layout->addWidget(toolchainGroup);
    return page;
}

} // namespace

void dak_mora_build_rcc_center_panel(QVBoxLayout *layout)
{
    if (layout == nullptr) return;

    const QJsonObject matrix = loadLanguageMatrix();
    const QJsonObject catalog = loadCatalogue();
    const QHash<QString, QJsonObject> apps = indexApplications(catalog);
    RccUsageJournal &journal = RccUsageJournal::instance();

    auto *root = new QWidget(layout->parentWidget());
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(10);

    auto *intro = new QLabel(
        QStringLiteral("Центр RCC наблюдает за использованием приложений Mora, находит повторяющиеся незавершённые поверхности и предлагает, что можно достроить. Сканирование локальное: содержимое ввода, документы, нажатия клавиш, микрофон и аудиопотоки не читаются."),
        root);
    intro->setWordWrap(true);
    rootLayout->addWidget(intro);

    auto *privacyRow = new QHBoxLayout;
    auto *privacy = new QCheckBox(QStringLiteral("Локально собирать технические сигналы использования"), root);
    privacy->setChecked(journal.enabled());
    auto *privacyState = new QLabel(QStringLiteral("Только локальный профиль · без отправки по сети"), root);
    privacyState->setWordWrap(true);
    privacyRow->addWidget(privacy);
    privacyRow->addStretch(1);
    privacyRow->addWidget(privacyState);
    rootLayout->addLayout(privacyRow);
    QObject::connect(privacy, &QCheckBox::toggled, root, [&journal, privacyState](bool enabled) {
        journal.setEnabled(enabled);
        privacyState->setText(enabled
            ? QStringLiteral("Сбор включён · только локально")
            : QStringLiteral("Сбор выключен · старые события сохранены локально"));
    });

    auto *tabs = new QTabWidget(root);
    auto *analysisPage = new QWidget(tabs);
    auto *analysisLayout = new QVBoxLayout(analysisPage);
    analysisLayout->setContentsMargins(8, 8, 8, 8);

    auto *summary = new QLabel(analysisPage);
    summary->setWordWrap(true);
    auto *refresh = new QPushButton(QStringLiteral("Проанализировать поведение сейчас"), analysisPage);
    auto *candidateTable = new QTableWidget(analysisPage);
    candidateTable->setColumnCount(4);
    candidateTable->setHorizontalHeaderLabels({
        QStringLiteral("Возможность"),
        QStringLiteral("Слой"),
        QStringLiteral("Приоритет"),
        QStringLiteral("Сигналы")
    });
    candidateTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    candidateTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    candidateTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    candidateTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    candidateTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    candidateTable->setSelectionMode(QAbstractItemView::SingleSelection);
    candidateTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    candidateTable->setAlternatingRowColors(true);

    auto *details = new QTextBrowser(analysisPage);
    details->setMinimumHeight(120);
    details->setOpenExternalLinks(false);
    auto *planButton = new QPushButton(QStringLiteral("Сформировать план достройки"), analysisPage);
    auto *clearButton = new QPushButton(QStringLiteral("Очистить локальную историю"), analysisPage);
    planButton->setEnabled(false);

    auto *actionRow = new QHBoxLayout;
    actionRow->addWidget(planButton);
    actionRow->addStretch(1);
    actionRow->addWidget(clearButton);

    analysisLayout->addWidget(summary);
    analysisLayout->addWidget(refresh);
    analysisLayout->addWidget(candidateTable, 2);
    analysisLayout->addWidget(details, 1);
    analysisLayout->addLayout(actionRow);

    auto *matrixPage = buildLanguageMatrixPage(matrix);

    auto *headphonesPage = new QWidget(tabs);
    auto *headphonesLayout = new QVBoxLayout(headphonesPage);
    auto *headphonesIntro = new QLabel(
        QStringLiteral("Первый проверенный шаблон: расширенный профиль наушников. Он достраивает отдельное окно настроек и сохраняет пользовательские предпочтения. Он не включает ANC, эквалайзер или DSP на реальном устройстве без соответствующего аудиосервиса и драйвера."),
        headphonesPage);
    headphonesIntro->setWordWrap(true);
    headphonesLayout->addWidget(headphonesIntro);
    dak_mora_build_rcc_headphones_panel(headphonesLayout);

    tabs->addTab(analysisPage, QStringLiteral("Поведение и рекомендации"));
    tabs->addTab(matrixPage, QStringLiteral("Языки и слои"));
    tabs->addTab(headphonesPage, QStringLiteral("Шаблон наушников"));
    rootLayout->addWidget(tabs, 1);
    layout->addWidget(root, 1);

    auto candidates = QSharedPointer<QVector<RccCandidate>>::create();
    auto selectedProfile = QSharedPointer<LanguageProfile>::create();

    const auto updateDetails = [candidateTable, details, planButton, candidates, selectedProfile, matrix]() {
        const int row = candidateTable->currentRow();
        if (row < 0 || row >= candidates->size()) {
            details->setPlainText(QStringLiteral("Выберите рекомендацию, чтобы увидеть доказательства, целевой слой и языки."));
            planButton->setEnabled(false);
            return;
        }
        const RccCandidate &candidate = candidates->at(row);
        const LanguageProfile profile = findLayerProfile(matrix, candidate.layerId);
        *selectedProfile = profile;
        QString text = candidate.title + QLatin1Char('\n');
        text += QStringLiteral("Целевой слой: %1\n").arg(profile.name.isEmpty() ? candidate.layerId : profile.name);
        text += QStringLiteral("Основной язык: %1\n").arg(profile.primary.join(QStringLiteral(", ")));
        text += QStringLiteral("Дополнительные языки: %1\n").arg(profile.additional.join(QStringLiteral(", ")));
        text += QStringLiteral("Правило активации: %1\n\n").arg(profile.activation);
        text += candidate.reason + QLatin1Char('\n');
        text += QStringLiteral("\nToolchain status:\n");
        for (const QString &language : candidateLanguages(profile)) {
            text += language + QStringLiteral(": ") + toolchainStatus(language, matrix) + QLatin1Char('\n');
        }
        text += QStringLiteral("\nПлан будет сохранён локально и не запускает компиляцию автоматически. ");
        text += QStringLiteral("Для ядра и драйверов RCC формирует только release-план; live hot-patching запрещён.");
        details->setPlainText(text);
        planButton->setEnabled(true);
    };

    const auto refreshCandidates = [summary, candidateTable, planButton, candidates, &journal, apps, matrix, updateDetails]() {
        candidates->clear();
        planButton->setEnabled(false);
        const QVector<RccUsageAggregate> usage = journal.aggregate();
        *candidates = analyzeBehavior(usage, apps);
        summary->setText(QStringLiteral("Событий: %1 · приложений с наблюдениями: %2 · рекомендаций: %3 · автообновление каждые 30 секунд.")
            .arg(journal.storedEventCount())
            .arg(usage.size())
            .arg(candidates->size()));

        candidateTable->setRowCount(candidates->size());
        for (int index = 0; index < candidates->size(); ++index) {
            const RccCandidate &candidate = candidates->at(index);
            const LanguageProfile profile = findLayerProfile(matrix, candidate.layerId);
            const int signals = candidate.evidence.missingSurfaces +
                                candidate.evidence.partialSurfaces +
                                candidate.evidence.failedActions;
            const QString layerName = profile.name.isEmpty() ? candidate.layerId : profile.name;
            auto *titleItem = new QTableWidgetItem(candidate.title);
            titleItem->setData(Qt::UserRole, candidate.id);
            candidateTable->setItem(index, 0, titleItem);
            candidateTable->setItem(index, 1, new QTableWidgetItem(layerName));
            candidateTable->setItem(index, 2, new QTableWidgetItem(QString::number(candidate.score)));
            candidateTable->setItem(index, 3, new QTableWidgetItem(
                QStringLiteral("%1 открытий · %2 пробелов").arg(candidate.evidence.opens).arg(signals)));
        }
        if (candidates->isEmpty()) {
            details->setPlainText(journal.enabled()
                ? QStringLiteral("Пока нет повторяющегося незавершённого поведения. Открывайте приложения Mora как обычно; центр автоматически накопит только агрегированные сигналы об открытии и доступности поверхностей.")
                : QStringLiteral("Локальный сбор выключен. Включите его, чтобы центр мог выявлять повторяющиеся незавершённые поверхности."));
        } else if (candidateTable->rowCount() > 0) {
            candidateTable->selectRow(0);
            updateDetails();
        }
    };

    QObject::connect(candidateTable, &QTableWidget::itemSelectionChanged, root, updateDetails);
    QObject::connect(refresh, &QPushButton::clicked, root, refreshCandidates);
    QObject::connect(clearButton, &QPushButton::clicked, root, [&journal, refreshCandidates, root]() {
        const auto answer = QMessageBox::question(
            root,
            QStringLiteral("Очистить историю RCC"),
            QStringLiteral("Удалить локальную историю наблюдений Mora? Рекомендации будут перестроены с нуля."),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
        journal.clear();
        refreshCandidates();
    });
    QObject::connect(planButton, &QPushButton::clicked, root,
        [candidateTable, candidates, selectedProfile, matrix, catalog, summary, root]() {
            const int row = candidateTable->currentRow();
            if (row < 0 || row >= candidates->size()) return;
            QString path;
            QString error;
            if (!writeCandidatePlan(candidates->at(row), *selectedProfile,
                                    matrix, catalog, &path, &error)) {
                QMessageBox::warning(root, QStringLiteral("RCC"), error);
                return;
            }
            summary->setText(QStringLiteral("План сохранён: %1").arg(path));
        });

    auto *autoRefresh = new QTimer(root);
    autoRefresh->setInterval(30000);
    QObject::connect(autoRefresh, &QTimer::timeout, root, refreshCandidates);
    autoRefresh->start();
    refreshCandidates();
}
