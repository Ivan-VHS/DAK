#include "control_center_dialog.hpp"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QPushButton>
#include <QStringList>
#include <QDir>

#include <cstdio>

namespace {

int visibleComponentCount(const QTreeWidget *tree)
{
    int count = 0;
    for (int index = 0; index < tree->topLevelItemCount(); ++index) {
        const QTreeWidgetItem *group = tree->topLevelItem(index);
        if (group != nullptr) {
            count += group->childCount();
        }
    }
    return count;
}

int expectedCount(const QJsonArray &groups, const QString &status)
{
    int count = 0;
    for (const QJsonValue &groupValue : groups) {
        const QJsonObject group = groupValue.toObject();
        for (const QJsonValue &itemValue : group.value(QStringLiteral("items")).toArray()) {
            const QJsonObject item = itemValue.toObject();
            if (status == QStringLiteral("all") ||
                item.value(QStringLiteral("status")).toString() == status) {
                ++count;
            }
        }
    }
    return count;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "usage: dak-control-center-tests <repository-root>\n");
        return 2;
    }

    const QString root = QString::fromLocal8Bit(argv[1]);
    QFile catalogFile(QDir(root).filePath(QStringLiteral("control-center/catalog.json")));
    if (!catalogFile.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "cannot read control-center/catalog.json\n");
        return 3;
    }

    QJsonParseError parseError;
    const QJsonDocument catalogDocument = QJsonDocument::fromJson(catalogFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !catalogDocument.isObject()) {
        std::fprintf(stderr, "invalid control-center catalog JSON\n");
        return 4;
    }
    const QJsonArray groups = catalogDocument.object().value(QStringLiteral("groups")).toArray();

    ControlCenterDialog dialog(root);
    if (!dialog.isValid()) {
        const QByteArray error = dialog.errorString().toUtf8();
        std::fprintf(stderr, "Control Center rejected catalog: %s\n", error.constData());
        return 5;
    }

    auto *tree = dialog.findChild<QTreeWidget *>(QStringLiteral("controlCenterTree"));
    auto *statusFilter = dialog.findChild<QComboBox *>(QStringLiteral("controlCenterStatusFilter"));
    const auto metricCards = dialog.findChildren<QFrame *>(QStringLiteral("maturityMetric"));
    if (tree == nullptr || statusFilter == nullptr || metricCards.size() != 6) {
        std::fprintf(stderr, "Control Center overview or filters are missing\n");
        return 6;
    }

    QTreeWidgetItem *reaperItem = nullptr;
    int upstreamCount = 0;
    for (int groupIndex = 0; groupIndex < tree->topLevelItemCount(); ++groupIndex) {
        QTreeWidgetItem *group = tree->topLevelItem(groupIndex);
        if (group == nullptr || group->text(0) != QStringLiteral("Федерация исходных проектов")) continue;
        upstreamCount = group->childCount();
        for (int itemIndex = 0; itemIndex < group->childCount(); ++itemIndex) {
            QTreeWidgetItem *item = group->child(itemIndex);
            if (item != nullptr && item->text(0) == QStringLiteral("Reaper")) reaperItem = item;
        }
    }
    auto *openLocal = dialog.findChild<QPushButton *>(QStringLiteral("openLocalButton"));
    auto *openRemote = dialog.findChild<QPushButton *>(QStringLiteral("openRemoteButton"));
    if (upstreamCount != 8 || reaperItem == nullptr || openLocal == nullptr || openRemote == nullptr) {
        std::fprintf(stderr, "Nexus federation must expose eight pinned upstream repositories\n");
        return 9;
    }
    tree->setCurrentItem(reaperItem);
    application.processEvents();
    if (openLocal->isEnabled() || !openRemote->isEnabled()) {
        std::fprintf(stderr, "Upstream repositories must open remotely, never as unverified local paths\n");
        return 10;
    }

    const QStringList statuses = {
        QStringLiteral("all"), QStringLiteral("primary"), QStringLiteral("host"),
        QStringLiteral("partial"), QStringLiteral("docs"), QStringLiteral("tool")
    };
    for (const QString &status : statuses) {
        const int filterIndex = statusFilter->findData(status);
        if (filterIndex < 0) {
            std::fprintf(stderr, "missing maturity filter option\n");
            return 7;
        }
        statusFilter->setCurrentIndex(filterIndex);
        application.processEvents();
        const int expected = expectedCount(groups, status);
        const int actual = visibleComponentCount(tree);
        if (actual != expected) {
            std::fprintf(stderr, "filter %s expected %d entries, got %d\n",
                status.toUtf8().constData(), expected, actual);
            return 8;
        }
    }

    std::puts("Mora Nexus: catalogue, six maturity metrics, eight pinned upstreams and all status filters OK.");
    return 0;
}
