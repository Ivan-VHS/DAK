#include "system_pulse.hpp"

#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QString formatBytes(qint64 bytes)
{
    constexpr double kibibyte = 1024.0;
    constexpr double mebibyte = kibibyte * 1024.0;
    constexpr double gibibyte = mebibyte * 1024.0;
    const double value = static_cast<double>(qMax<qint64>(0, bytes));

    if (value >= gibibyte) {
        return QStringLiteral("%1 GiB").arg(value / gibibyte, 0, 'f', 1);
    }
    if (value >= mebibyte) {
        return QStringLiteral("%1 MiB").arg(value / mebibyte, 0, 'f', 0);
    }
    return QStringLiteral("%1 KiB").arg(value / kibibyte, 0, 'f', 0);
}

struct MetricCard {
    QFrame *frame = nullptr;
    QLabel *value = nullptr;
    QLabel *detail = nullptr;
};

MetricCard makeMetricCard(const QString &title, QWidget *parent)
{
    MetricCard card;
    card.frame = new QFrame(parent);
    card.frame->setObjectName(QStringLiteral("moraPulseCard"));
    card.frame->setMinimumHeight(112);

    auto *layout = new QVBoxLayout(card.frame);
    layout->setContentsMargins(13, 11, 13, 11);
    layout->setSpacing(6);

    auto *caption = new QLabel(title, card.frame);
    caption->setObjectName(QStringLiteral("moraPulseCaption"));
    card.value = new QLabel(QStringLiteral("—"), card.frame);
    card.value->setObjectName(QStringLiteral("moraPulseValue"));
    card.value->setWordWrap(true);
    card.detail = new QLabel(card.frame);
    card.detail->setObjectName(QStringLiteral("moraPulseDetail"));
    card.detail->setWordWrap(true);

    layout->addWidget(caption);
    layout->addWidget(card.value, 1);
    layout->addWidget(card.detail);
    return card;
}

} // namespace

SystemPulseSnapshot collectSystemPulse()
{
    SystemPulseSnapshot snapshot;

    snapshot.platform = QSysInfo::prettyProductName();
    if (snapshot.platform.trimmed().isEmpty()) {
        snapshot.platform = QStringLiteral("Unknown host platform");
    }

    snapshot.processor = QSysInfo::currentCpuArchitecture();
    const int logicalThreads = QThread::idealThreadCount();
    if (logicalThreads > 0) {
        snapshot.processor += QStringLiteral(" · %1 logical threads").arg(logicalThreads);
    } else {
        snapshot.processor += QStringLiteral(" · topology unavailable");
    }
    if (snapshot.processor.trimmed().isEmpty()) {
        snapshot.processor = QStringLiteral("CPU topology unavailable");
    }

    QStorageInfo rootStorage = QStorageInfo::root();
    rootStorage.refresh();
    const qint64 totalBytes = rootStorage.bytesTotal();
    if (rootStorage.isValid() && rootStorage.isReady() && totalBytes > 0) {
        const qint64 freeBytes = qBound<qint64>(0, rootStorage.bytesAvailable(), totalBytes);
        const qint64 usedBytes = totalBytes - freeBytes;
        const double usage = static_cast<double>(usedBytes) * 100.0 /
            static_cast<double>(totalBytes);

        snapshot.storageAvailable = true;
        snapshot.storageTotalBytes = totalBytes;
        snapshot.storageUsedBytes = usedBytes;
        snapshot.storageFreeBytes = freeBytes;
        snapshot.storageUsagePercent = qBound(0, static_cast<int>(usage + 0.5), 100);
        snapshot.storage = QStringLiteral("%1 used · %2 free")
            .arg(formatBytes(usedBytes), formatBytes(freeBytes));

        if (snapshot.storageUsagePercent >= 95) {
            snapshot.state = QStringLiteral("CRITICAL");
            snapshot.explanation = QStringLiteral(
                "Корневой том заполнен на %1%. Свободно %2. Освободи место перед крупными обновлениями.")
                .arg(snapshot.storageUsagePercent)
                .arg(formatBytes(freeBytes));
        } else if (snapshot.storageUsagePercent >= 90) {
            snapshot.state = QStringLiteral("ATTENTION");
            snapshot.explanation = QStringLiteral(
                "Корневой том заполнен на %1%. Запас места сокращается; проверь крупные файлы и кеши.")
                .arg(snapshot.storageUsagePercent);
        } else {
            snapshot.state = QStringLiteral("STABLE");
            snapshot.explanation = QStringLiteral(
                "Порог заполнения корневого тома не превышен. Снимок показывает сведения хостовой ОС, "
                "а не телеметрию ядра DAK.");
        }
    } else {
        snapshot.storage = QStringLiteral("Provider unavailable");
        snapshot.state = QStringLiteral("LIMITED");
        snapshot.explanation = QStringLiteral(
            "Хост не предоставил достоверные данные корневого тома. Ёмкость и процент заполнения не оцениваются; "
            "телеметрия ядра DAK не подключена.");
    }

    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen != nullptr) {
        const QRect geometry = screen->geometry();
        const int displayCount = QGuiApplication::screens().size();
        snapshot.display = QStringLiteral("%1 × %2 px · %3 display(s)")
            .arg(geometry.width())
            .arg(geometry.height())
            .arg(displayCount);
    } else {
        snapshot.display = QStringLiteral("Display provider unavailable");
    }

    const QDateTime observed = QDateTime::currentDateTimeUtc();
    snapshot.updatedAt = observed.toLocalTime().toString(QStringLiteral("HH:mm:ss"));
    snapshot.observedAt = observed.toString(Qt::ISODateWithMs);
    return snapshot;
}

QWidget *createSystemPulsePanel(QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName(QStringLiteral("moraPulsePanel"));
    panel->setStyleSheet(QStringLiteral(R"(
        QFrame#moraPulsePanel {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #171717,stop:1 #090909);
            border: 1px solid #414141;
            border-radius: 13px;
        }
        QFrame#moraPulseCard {
            background: rgba(255,255,255,0.035);
            border: 1px solid #343434;
            border-radius: 9px;
        }
        QLabel#moraPulseEyebrow {
            color: #FFE600;
            font-size: 9px;
            font-weight: 700;
            letter-spacing: 1px;
        }
        QLabel#moraPulseHeading {
            color: #FFFFFF;
            font-size: 16px;
            font-weight: 800;
        }
        QLabel#moraPulseCaption {
            color: #AFAFAF;
            font-size: 9px;
            font-weight: 700;
        }
        QLabel#moraPulseValue {
            color: #FFFFFF;
            font-size: 16px;
            font-weight: 700;
        }
        QLabel#moraPulseDetail {
            color: #BDBDBD;
            font-size: 9px;
        }
        QLabel#moraPulseExplanation {
            color: #E0E0E0;
            background: rgba(255,230,0,0.055);
            border-left: 3px solid #FFE600;
            border-radius: 5px;
            padding: 8px 10px;
            font-size: 10px;
        }
        QLabel#moraPulseStatus {
            color: #080808;
            background: #FFE600;
            border-radius: 8px;
            padding: 6px 10px;
            font-size: 9px;
            font-weight: 800;
        }
        QPushButton#moraPulseRefresh {
            background: #FFE600;
            color: #080808;
            border: 0;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 9px;
            font-weight: 800;
        }
        QProgressBar#moraPulseStorage {
            min-height: 7px;
            max-height: 7px;
            background: #303030;
            border: 0;
            border-radius: 3px;
        }
        QProgressBar#moraPulseStorage::chunk {
            background: #FFE600;
            border-radius: 3px;
        }
    )"));

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(9);

    auto *header = new QHBoxLayout;
    auto *headingStack = new QVBoxLayout;
    auto *eyebrow = new QLabel(QStringLiteral("MORA PULSE  /  SYSTEM INTELLIGENCE"), panel);
    eyebrow->setObjectName(QStringLiteral("moraPulseEyebrow"));
    auto *heading = new QLabel(QStringLiteral("Состояние системы"), panel);
    heading->setObjectName(QStringLiteral("moraPulseHeading"));
    headingStack->addWidget(eyebrow);
    headingStack->addWidget(heading);

    auto *status = new QLabel(QStringLiteral("CHECKING"), panel);
    status->setObjectName(QStringLiteral("moraPulseStatus"));
    status->setAlignment(Qt::AlignCenter);
    status->setAccessibleName(QStringLiteral("System health status"));

    auto *refresh = new QPushButton(QStringLiteral("ОБНОВИТЬ"), panel);
    refresh->setObjectName(QStringLiteral("moraPulseRefresh"));
    refresh->setAccessibleName(QStringLiteral("Refresh host system snapshot"));

    header->addLayout(headingStack);
    header->addStretch(1);
    header->addWidget(status);
    header->addWidget(refresh);
    layout->addLayout(header);

    auto *grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(9);
    grid->setVerticalSpacing(9);

    const MetricCard platform = makeMetricCard(QStringLiteral("HOST PLATFORM"), panel);
    const MetricCard processor = makeMetricCard(QStringLiteral("CPU TOPOLOGY"), panel);
    const MetricCard storage = makeMetricCard(QStringLiteral("ROOT VOLUME"), panel);
    const MetricCard display = makeMetricCard(QStringLiteral("DISPLAY"), panel);

    auto *storageLayout = qobject_cast<QVBoxLayout *>(storage.frame->layout());
    auto *storageProgress = new QProgressBar(storage.frame);
    storageProgress->setObjectName(QStringLiteral("moraPulseStorage"));
    storageProgress->setRange(0, 100);
    storageProgress->setTextVisible(false);
    storageProgress->setAccessibleName(QStringLiteral("Root volume usage"));
    storageLayout->addWidget(storageProgress);

    grid->addWidget(platform.frame, 0, 0);
    grid->addWidget(processor.frame, 0, 1);
    grid->addWidget(storage.frame, 0, 2);
    grid->addWidget(display.frame, 0, 3);
    for (int column = 0; column < 4; ++column) {
        grid->setColumnStretch(column, 1);
    }
    layout->addLayout(grid);

    auto *explanation = new QLabel(panel);
    explanation->setObjectName(QStringLiteral("moraPulseExplanation"));
    explanation->setWordWrap(true);
    layout->addWidget(explanation);

    auto *footer = new QHBoxLayout;
    auto *scope = new QLabel(
        QStringLiteral("READ-ONLY HOST SNAPSHOT · DAK KERNEL TELEMETRY NOT CONNECTED"), panel);
    scope->setStyleSheet(QStringLiteral("color:#8C8C8C;font-size:8px;"));
    auto *updated = new QLabel(panel);
    updated->setStyleSheet(QStringLiteral("color:#8C8C8C;font-size:8px;"));
    footer->addWidget(scope);
    footer->addStretch(1);
    footer->addWidget(updated);
    layout->addLayout(footer);

    const auto refreshSnapshot = [=] {
        const SystemPulseSnapshot snapshot = collectSystemPulse();

        platform.value->setText(snapshot.platform);
        platform.detail->setText(QStringLiteral("Операционная система хоста приложения"));
        processor.value->setText(snapshot.processor);
        processor.detail->setText(QStringLiteral("Число логических потоков; не загрузка CPU"));
        storage.value->setText(snapshot.storage);
        storage.detail->setText(snapshot.storageAvailable
            ? QStringLiteral("%1% занято · %2 всего")
                .arg(snapshot.storageUsagePercent)
                .arg(formatBytes(snapshot.storageTotalBytes))
            : QStringLiteral("Достоверная ёмкость не получена"));
        storageProgress->setVisible(snapshot.storageAvailable);
        storageProgress->setValue(snapshot.storageAvailable ? snapshot.storageUsagePercent : 0);
        display.value->setText(snapshot.display);
        display.detail->setText(QStringLiteral("Основной экран хостовой сессии"));

        status->setText(snapshot.state);
        if (snapshot.state == QStringLiteral("CRITICAL")) {
            status->setStyleSheet(QStringLiteral(
                "QLabel#moraPulseStatus { color:#FFFFFF; background:#9B2525; border-radius:8px; padding:6px 10px; font-size:9px; font-weight:800; }"));
        } else {
            status->setStyleSheet(QStringLiteral(
                "QLabel#moraPulseStatus { color:#080808; background:#FFE600; border-radius:8px; padding:6px 10px; font-size:9px; font-weight:800; }"));
        }
        explanation->setText(snapshot.explanation);
        updated->setText(QStringLiteral("UPDATED · %1").arg(snapshot.updatedAt));
    };

    QObject::connect(refresh, &QPushButton::clicked, panel, refreshSnapshot);
    auto *timer = new QTimer(panel);
    timer->setInterval(15000);
    QObject::connect(timer, &QTimer::timeout, panel, refreshSnapshot);
    timer->start();
    refreshSnapshot();

    return panel;
}

QPushButton *createSystemPulseIndicator(QWidget *parent)
{
    auto *button = new QPushButton(parent);
    button->setObjectName(QStringLiteral("moraPulseIndicator"));
    button->setMinimumHeight(32);
    button->setMinimumWidth(118);
    button->setCursor(Qt::PointingHandCursor);
    button->setAccessibleName(QStringLiteral(
        "Mora Pulse system status. Activate to open System Control."));

    const auto refresh = [button] {
        const SystemPulseSnapshot snapshot = collectSystemPulse();

        QString background = QStringLiteral("#151515");
        QString foreground = QStringLiteral("#FFE600");
        QString border = QStringLiteral("#FFE600");
        if (snapshot.state == QStringLiteral("ATTENTION")) {
            background = QStringLiteral("#FFE16A");
            foreground = QStringLiteral("#080808");
            border = QStringLiteral("#FFE16A");
        } else if (snapshot.state == QStringLiteral("CRITICAL")) {
            background = QStringLiteral("#9B2525");
            foreground = QStringLiteral("#FFFFFF");
            border = QStringLiteral("#C94B4B");
        } else if (snapshot.state == QStringLiteral("LIMITED")) {
            background = QStringLiteral("#242424");
            foreground = QStringLiteral("#BDBDBD");
            border = QStringLiteral("#555555");
        }

        button->setText(QStringLiteral("PULSE  ·  %1").arg(snapshot.state));
        button->setProperty("pulseState", snapshot.state);
        button->setProperty("pulseStorageAvailable", snapshot.storageAvailable);
        button->setStyleSheet(QStringLiteral(
            "QPushButton#moraPulseIndicator {"
            "background:%1;color:%2;border:1px solid %3;border-radius:8px;"
            "padding:7px 11px;font-size:9px;font-weight:800;}"
            "QPushButton#moraPulseIndicator:hover { border-width:2px; }"
            "QPushButton#moraPulseIndicator:focus { outline:2px solid #FFFFFF; }")
            .arg(background, foreground, border));

        const QString storageLine = snapshot.storageAvailable
            ? QStringLiteral("Root volume: %1% used").arg(snapshot.storageUsagePercent)
            : QStringLiteral("Root volume: provider unavailable");
        const QString scope = QStringLiteral(
            "Read-only host snapshot. Kernel telemetry is not connected.");
        const QString tooltip = QStringLiteral(
            "Mora Pulse · %1\n%2\n%3\n%4\nUpdated · %5\nClick to open System Control.")
            .arg(snapshot.state, storageLine, snapshot.explanation, scope, snapshot.updatedAt);
        button->setToolTip(tooltip);
        button->setAccessibleDescription(tooltip);
    };

    refresh();
    auto *timer = new QTimer(button);
    timer->setInterval(15000);
    QObject::connect(timer, &QTimer::timeout, button, refresh);
    timer->start();
    return button;
}
