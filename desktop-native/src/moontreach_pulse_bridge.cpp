#include "moontreach_pulse_bridge.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <array>

namespace {

struct ComponentDefinition {
    const char *id;
    const char *name;
    const char *dependsOn;
};

constexpr std::array<ComponentDefinition, 13> kComponents{{
    {"boot", "Boot", ""},
    {"abi", "ABI", ""},
    {"memory", "Memory", "boot · abi"},
    {"kernel", "Kernel", "boot · abi · memory"},
    {"security", "Security", "abi · runtime"},
    {"drivers", "Drivers", "kernel · abi · memory"},
    {"storage", "Storage", "kernel · drivers"},
    {"network", "Network", "kernel · drivers · abi"},
    {"runtime", "Runtime", "abi"},
    {"desktop", "Mora Desktop", "runtime · drivers"},
    {"toolchain", "Toolchain", "abi · runtime"},
    {"delivery", "Delivery", "security · runtime · storage"},
    {"ci", "CI / Evidence", ""}
}};

QString componentState(const SystemPulseSnapshot &pulse)
{
    if (!pulse.storageAvailable) return QStringLiteral("unknown");
    if (pulse.storageUsagePercent >= 95) return QStringLiteral("critical");
    if (pulse.storageUsagePercent >= 90) return QStringLiteral("degraded");
    return QStringLiteral("healthy");
}

QString stateLabel(const QString &state)
{
    if (state == QStringLiteral("healthy")) return QStringLiteral("В НОРМЕ");
    if (state == QStringLiteral("degraded")) return QStringLiteral("ВНИМАНИЕ");
    if (state == QStringLiteral("critical")) return QStringLiteral("КРИТИЧНО");
    return QStringLiteral("НЕТ ДАННЫХ");
}

QFrame *makeComponentCard(const MoonTreachPulseComponent &component, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("moontreachPulseNode"));
    card->setMinimumHeight(76);
    card->setToolTip(component.detail);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(4);

    auto *top = new QHBoxLayout;
    auto *name = new QLabel(component.name, card);
    name->setObjectName(QStringLiteral("moontreachPulseNodeName"));
    auto *state = new QLabel(stateLabel(component.state), card);
    state->setObjectName(QStringLiteral("moontreachPulseNodeState"));
    state->setProperty("componentState", component.state);
    top->addWidget(name, 1);
    top->addWidget(state);
    layout->addLayout(top);

    auto *dependencies = new QLabel(
        component.dependsOn.isEmpty()
            ? QStringLiteral("Зависимости: —")
            : QStringLiteral("Зависит от: %1").arg(component.dependsOn.join(QStringLiteral(" · "))),
        card);
    dependencies->setObjectName(QStringLiteral("moontreachPulseNodeDependencies"));
    dependencies->setWordWrap(true);
    layout->addWidget(dependencies);

    return card;
}

} // namespace

MoonTreachPulseSnapshot projectSystemPulseToMoonTreach(const SystemPulseSnapshot &pulse)
{
    MoonTreachPulseSnapshot result;
    result.source = QStringLiteral("Mora Pulse · native Qt host snapshot");
    result.observedAt = pulse.observedAt;
    if (result.observedAt.isEmpty()) {
        result.observedAt = pulse.updatedAt;
    }

    const QString storageState = componentState(pulse);
    for (const ComponentDefinition &definition : kComponents) {
        MoonTreachPulseComponent component;
        component.id = QString::fromLatin1(definition.id);
        component.name = QString::fromLatin1(definition.name);
        component.state = QStringLiteral("unknown");
        if (component.id == QStringLiteral("storage")) {
            component.state = storageState;
            component.detail = pulse.storageAvailable
                ? QStringLiteral(
                    "Подтверждённый сигнал Pulse: корневой том занят на %1%%. "
                    "Состояние относится только к хранилищу хостовой ОС.")
                    .arg(pulse.storageUsagePercent)
                : QStringLiteral("Pulse не получил достоверную ёмкость корневого тома.");
            if (pulse.storageAvailable) ++result.evidencedComponentCount;
        } else {
            component.detail = QStringLiteral(
                "Нет отдельного runtime evidence от Pulse для компонента %1.")
                .arg(component.name);
        }

        const QString dependencyText = QString::fromLatin1(definition.dependsOn);
        if (!dependencyText.isEmpty()) {
            component.dependsOn = dependencyText.split(QStringLiteral(" · "));
        }
        result.components.push_back(component);
    }

    if (pulse.storageAvailable && pulse.storageUsagePercent >= 90) {
        MoonTreachPulseRisk risk;
        risk.id = QStringLiteral("pulse-root-volume-pressure");
        risk.title = QStringLiteral("Давление на ёмкость корневого тома");
        risk.severity = pulse.storageUsagePercent >= 95
            ? QStringLiteral("critical")
            : QStringLiteral("high");
        risk.summary = QStringLiteral(
            "Это наблюдаемый порог заполнения, а не прогноз отказа. %1")
            .arg(pulse.explanation);
        risk.observedSignals = {
            QStringLiteral("root_volume_usage_percent=%1").arg(pulse.storageUsagePercent),
            QStringLiteral("root_volume_free_bytes=%1").arg(pulse.storageFreeBytes),
            QStringLiteral("source=QStorageInfo")
        };
        result.risks.push_back(risk);

        MoonTreachPulseImprovement improvement;
        improvement.id = QStringLiteral("pulse-review-root-volume");
        improvement.title = QStringLiteral("Проверить крупные файлы и кеши");
        improvement.priority = pulse.storageUsagePercent >= 95
            ? QStringLiteral("critical")
            : QStringLiteral("high");
        improvement.state = QStringLiteral("suggested");
        improvement.componentId = QStringLiteral("storage");
        improvement.summary = QStringLiteral(
            "Рекомендация по фактическому сигналу заполнения. Никакие файлы не удалялись, "
            "очистка не запускалась, задача не отправлялась во внешний backlog.");
        improvement.source = QStringLiteral("Mora Pulse observation");
        result.improvements.push_back(improvement);
    }

    if (!pulse.storageAvailable) {
        result.summary = QStringLiteral(
            "Pulse подключён локально, но не получил достоверный сигнал хранилища. "
            "Все 13 узлов остаются без подтверждённого статуса.");
    } else {
        result.summary = QStringLiteral(
            "Получено evidence для %1 из %2 компонентов. Подтверждён только Storage; "
            "остальные узлы остаются UNKNOWN до подключения собственных источников.")
            .arg(result.evidencedComponentCount)
            .arg(static_cast<int>(kComponents.size()));
    }
    return result;
}

QWidget *createMoonTreachPulsePanel(QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName(QStringLiteral("moontreachPulsePanel"));
    panel->setStyleSheet(QStringLiteral(R"(
        QFrame#moontreachPulsePanel {
            background: #101010;
            border: 1px solid #3B3B3B;
            border-radius: 13px;
        }
        QFrame#moontreachPulseNode {
            background: #191919;
            border: 1px solid #343434;
            border-radius: 8px;
        }
        QLabel#moontreachPulseEyebrow {
            color: #FFE600;
            font-size: 9px;
            font-weight: 800;
            letter-spacing: 1px;
        }
        QLabel#moontreachPulseHeading {
            color: #FFFFFF;
            font-size: 15px;
            font-weight: 800;
        }
        QLabel#moontreachPulseNodeName {
            color: #FFFFFF;
            font-size: 10px;
            font-weight: 800;
        }
        QLabel#moontreachPulseNodeState {
            color: #BDBDBD;
            font-size: 8px;
            font-weight: 800;
        }
        QLabel#moontreachPulseNodeState[componentState="healthy"] { color: #FFE600; }
        QLabel#moontreachPulseNodeState[componentState="degraded"] { color: #FFE16A; }
        QLabel#moontreachPulseNodeState[componentState="critical"] { color: #FF7777; }
        QLabel#moontreachPulseNodeDependencies {
            color: #858585;
            font-size: 8px;
        }
        QLabel#moontreachPulseSummary {
            color: #D5D5D5;
            background: rgba(255,230,0,0.05);
            border-left: 3px solid #FFE600;
            border-radius: 5px;
            padding: 8px 10px;
            font-size: 9px;
        }
        QLabel#moontreachPulseRisk {
            color: #E7D5A2;
            background: #211D12;
            border: 1px solid #594A22;
            border-radius: 7px;
            padding: 8px 10px;
            font-size: 9px;
        }
        QLabel#moontreachPulseImprovement {
            color: #D8D8D8;
            background: #191919;
            border: 1px solid #383838;
            border-radius: 7px;
            padding: 8px 10px;
            font-size: 9px;
        }
        QPushButton#moontreachPulseRefresh {
            color: #080808;
            background: #FFE600;
            border: 0;
            border-radius: 7px;
            padding: 7px 10px;
            font-size: 8px;
            font-weight: 800;
        }
    )"));

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(13, 12, 13, 12);
    layout->setSpacing(8);

    auto *header = new QHBoxLayout;
    auto *headingStack = new QVBoxLayout;
    auto *eyebrow = new QLabel(QStringLiteral("MOONTREACH  /  PULSE BRIDGE"), panel);
    eyebrow->setObjectName(QStringLiteral("moontreachPulseEyebrow"));
    auto *heading = new QLabel(QStringLiteral("Карта компонентов и сигналы"), panel);
    heading->setObjectName(QStringLiteral("moontreachPulseHeading"));
    headingStack->addWidget(eyebrow);
    headingStack->addWidget(heading);
    auto *refresh = new QPushButton(QStringLiteral("СИНХРОНИЗИРОВАТЬ"), panel);
    refresh->setObjectName(QStringLiteral("moontreachPulseRefresh"));
    header->addLayout(headingStack);
    header->addStretch(1);
    header->addWidget(refresh);
    layout->addLayout(header);

    auto *grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(7);
    grid->setVerticalSpacing(7);
    layout->addLayout(grid);

    auto *summary = new QLabel(panel);
    summary->setObjectName(QStringLiteral("moontreachPulseSummary"));
    summary->setWordWrap(true);
    layout->addWidget(summary);

    auto *risk = new QLabel(panel);
    risk->setObjectName(QStringLiteral("moontreachPulseRisk"));
    risk->setWordWrap(true);
    layout->addWidget(risk);

    auto *improvement = new QLabel(panel);
    improvement->setObjectName(QStringLiteral("moontreachPulseImprovement"));
    improvement->setWordWrap(true);
    layout->addWidget(improvement);

    auto *footer = new QLabel(
        QStringLiteral("IN-PROCESS BRIDGE · OBSERVED SIGNALS ONLY · NO AUTOMATIC REMEDIATION"),
        panel);
    footer->setStyleSheet(QStringLiteral("color:#858585;font-size:8px;"));
    layout->addWidget(footer);

    const auto refreshProjection = [=] {
        const MoonTreachPulseSnapshot snapshot =
            projectSystemPulseToMoonTreach(collectSystemPulse());

        while (QLayoutItem *item = grid->takeAt(0)) {
            if (QWidget *widget = item->widget()) widget->deleteLater();
            delete item;
        }
        for (int index = 0; index < snapshot.components.size(); ++index) {
            const int row = index / 4;
            const int column = index % 4;
            grid->addWidget(makeComponentCard(snapshot.components.at(index), panel), row, column);
        }
        for (int column = 0; column < 4; ++column) {
            grid->setColumnStretch(column, 1);
        }

        summary->setText(snapshot.summary);
        if (snapshot.risks.isEmpty()) {
            risk->setText(QStringLiteral(
                "RISK RADAR · Нет подтверждённых пороговых сигналов от Pulse."));
        } else {
            const MoonTreachPulseRisk &entry = snapshot.risks.first();
            risk->setText(QStringLiteral("OBSERVED RISK · %1 · %2\n%3\n%4")
                .arg(entry.severity.toUpper(), entry.title, entry.summary,
                     entry.observedSignals.join(QStringLiteral(" · "))));
        }
        if (snapshot.improvements.isEmpty()) {
            improvement->setText(QStringLiteral(
                "IMPROVEMENT QUEUE · Нет рекомендации по текущему снимку."));
        } else {
            const MoonTreachPulseImprovement &entry = snapshot.improvements.first();
            improvement->setText(QStringLiteral("SUGGESTED · %1 · %2\n%3")
                .arg(entry.priority.toUpper(), entry.title, entry.summary));
        }
        panel->setProperty("moontreachEvidenceCount", snapshot.evidencedComponentCount);
        panel->setProperty("moontreachRiskCount", snapshot.risks.size());
        panel->setProperty("moontreachSuggestionCount", snapshot.improvements.size());
        panel->setToolTip(QStringLiteral("%1\nSource: %2\nObserved: %3")
            .arg(snapshot.summary, snapshot.source, snapshot.observedAt));
    };

    QObject::connect(refresh, &QPushButton::clicked, panel, refreshProjection);
    auto *timer = new QTimer(panel);
    timer->setInterval(15000);
    QObject::connect(timer, &QTimer::timeout, panel, refreshProjection);
    timer->start();
    refreshProjection();

    return panel;
}
