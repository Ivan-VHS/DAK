#include "system_observatory.hpp"

#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QLinearGradient>
#include <QPen>
#include <QRectF>
#include <QStyle>
#include <QPainterPath>
#include <QProgressBar>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace dak::desktop {
namespace {

QString human_bytes(std::uint64_t bytes)
{
    constexpr double kib = 1024.0;
    constexpr double mib = kib * 1024.0;
    constexpr double gib = mib * 1024.0;
    const double value = static_cast<double>(bytes);
    if (value >= gib) return QStringLiteral("%1 GB").arg(value / gib, 0, 'f', 1);
    if (value >= mib) return QStringLiteral("%1 MB").arg(value / mib, 0, 'f', 1);
    if (value >= kib) return QStringLiteral("%1 KB").arg(value / kib, 0, 'f', 1);
    return QStringLiteral("%1 B").arg(static_cast<qulonglong>(bytes));
}

int progress_value(double percent)
{
    return qBound(0, qRound(percent), 100);
}

} // namespace

class SparklineWidget final : public QWidget {
public:
    explicit SparklineWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(34);
        setMaximumHeight(44);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    void push(double value)
    {
        samples_.push_back(std::clamp(value, 0.0, 100.0));
        constexpr std::size_t maximum_samples = 48;
        if (samples_.size() > maximum_samples) {
            samples_.erase(samples_.begin(),
                samples_.begin() + static_cast<std::ptrdiff_t>(samples_.size() - maximum_samples));
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF area = QRectF(rect()).adjusted(2.0, 5.0, -2.0, -5.0);
        if (area.width() <= 0.0 || area.height() <= 0.0) return;

        painter.setPen(QPen(QColor(QStringLiteral("#343434")), 1.0, Qt::DashLine));
        painter.drawLine(area.left(), area.bottom(), area.right(), area.bottom());
        if (samples_.size() < 2) return;

        QPainterPath line;
        for (std::size_t index = 0; index < samples_.size(); ++index) {
            const double fraction = static_cast<double>(index) /
                static_cast<double>(samples_.size() - 1);
            const double x = area.left() + (area.width() * fraction);
            const double y = area.bottom() -
                (area.height() * (samples_[index] / 100.0));
            if (index == 0) line.moveTo(x, y);
            else line.lineTo(x, y);
        }

        QPainterPath fill = line;
        fill.lineTo(area.right(), area.bottom());
        fill.lineTo(area.left(), area.bottom());
        fill.closeSubpath();

        QLinearGradient gradient(area.left(), area.top(), area.left(), area.bottom());
        gradient.setColorAt(0.0, QColor(255, 230, 0, 48));
        gradient.setColorAt(1.0, QColor(255, 230, 0, 0));
        painter.fillPath(fill, gradient);
        painter.setPen(QPen(QColor(QStringLiteral("#FFE600")), 1.8,
            Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPath(line);
    }

private:
    std::vector<double> samples_;
};

namespace {

QFrame *make_metric_card(
    const QString &title,
    const QString &caption,
    QLabel *&value,
    QLabel *&detail,
    QProgressBar *&bar,
    SparklineWidget *&history,
    QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("pulseMetricCard"));
    card->setMinimumHeight(176);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 12);
    layout->setSpacing(6);

    auto *heading = new QLabel(title, card);
    heading->setObjectName(QStringLiteral("pulseMetricHeading"));
    auto *subheading = new QLabel(caption, card);
    subheading->setObjectName(QStringLiteral("pulseMuted"));
    value = new QLabel(QStringLiteral("—"), card);
    value->setObjectName(QStringLiteral("pulseMetricValue"));
    detail = new QLabel(QStringLiteral("Источник ожидает подключения"), card);
    detail->setObjectName(QStringLiteral("pulseMuted"));
    detail->setWordWrap(true);

    bar = new QProgressBar(card);
    bar->setRange(0, 100);
    bar->setValue(0);
    bar->setTextVisible(false);
    bar->setFixedHeight(7);

    history = new SparklineWidget(card);

    layout->addWidget(heading);
    layout->addWidget(subheading);
    layout->addWidget(value);
    layout->addWidget(detail);
    layout->addSpacing(2);
    layout->addWidget(bar);
    layout->addWidget(history);
    return card;
}

QLabel *make_provider_state(const QString &source, const QString &state, QWidget *parent)
{
    auto *label = new QLabel(QStringLiteral("%1   ·   %2").arg(source, state), parent);
    label->setObjectName(QStringLiteral("pulseProviderState"));
    label->setWordWrap(true);
    return label;
}

void set_provider_state(QLabel *label, const QString &source, bool available)
{
    if (label == nullptr) return;
    label->setText(QStringLiteral("%1   ·   %2").arg(source,
        available ? QStringLiteral("CONNECTED") : QStringLiteral("UNAVAILABLE")));
    label->setProperty("available", available);
    label->style()->unpolish(label);
    label->style()->polish(label);
}

} // namespace

SystemObservatoryPanel::SystemObservatoryPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("systemObservatoryPanel"));
    setStyleSheet(QStringLiteral(
        "QFrame#pulseMetricCard { background:#141414; border:1px solid #343434; border-radius:15px; }"
        "QLabel#pulseMetricHeading { color:#FFE600; font-size:10px; font-weight:800; letter-spacing:1.1px; }"
        "QLabel#pulseMetricValue { color:#FFFFFF; font-size:27px; font-weight:850; }"
        "QLabel#pulseMuted { color:#B8B8B8; font-size:10px; }"
        "QProgressBar { background:#292929; border:0; border-radius:3px; }"
        "QProgressBar::chunk { background:#FFE600; border-radius:3px; }"
        "QLabel#pulseProviderState { color:#B8B8B8; font-size:10px; padding:5px 0; }"
        "QLabel#pulseProviderState[available=\"true\"] { color:#FFE600; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    auto *top = new QHBoxLayout;
    auto *identity = new QVBoxLayout;
    auto *heading = new QLabel(QStringLiteral("SYSTEM PULSE"), this);
    heading->setStyleSheet(QStringLiteral(
        "font-size:22px;font-weight:900;letter-spacing:1.5px;color:#FFFFFF;"));
    auto *subtitle = new QLabel(QStringLiteral(
        "LIVE RESOURCE TELEMETRY  /  READ-ONLY HOST SESSION"), this);
    subtitle->setStyleSheet(QStringLiteral(
        "font-size:9px;font-weight:700;letter-spacing:1px;color:#FFE600;"));
    identity->addWidget(heading);
    identity->addWidget(subtitle);
    top->addLayout(identity);
    top->addStretch();

    overallState_ = new QLabel(QStringLiteral("● STARTING"), this);
    overallState_->setStyleSheet(QStringLiteral(
        "background:#24220B;color:#FFE600;border:1px solid #665B00;"
        "border-radius:9px;padding:7px 10px;font-size:10px;font-weight:800;"));
    top->addWidget(overallState_, 0, Qt::AlignTop);
    root->addLayout(top);

    auto *boundary = new QLabel(QStringLiteral(
        "Метрики читаются из API хостовой ОС. Это не телеметрия ядра DAK; "
        "неподключённые источники остаются явно помеченными."), this);
    boundary->setWordWrap(true);
    boundary->setStyleSheet(QStringLiteral("color:#B8B8B8;font-size:10px;"));
    root->addWidget(boundary);

    auto *metrics = new QGridLayout;
    metrics->setSpacing(10);
    metrics->addWidget(make_metric_card(QStringLiteral("CPU / LOAD"),
        QStringLiteral("ЛОГИЧЕСКИЕ ПРОЦЕССОРЫ"),
        cpuValue_, cpuDetail_, cpuBar_, cpuHistory_, this), 0, 0);
    metrics->addWidget(make_metric_card(QStringLiteral("MEMORY / PRESSURE"),
        QStringLiteral("ФИЗИЧЕСКАЯ ПАМЯТЬ"),
        memoryValue_, memoryDetail_, memoryBar_, memoryHistory_, this), 0, 1);
    metrics->addWidget(make_metric_card(QStringLiteral("ROOT / STORAGE"),
        QStringLiteral("КОРНЕВОЙ ТОМ ХОСТА"),
        storageValue_, storageDetail_, storageBar_, storageHistory_, this), 0, 2);
    metrics->setColumnStretch(0, 1);
    metrics->setColumnStretch(1, 1);
    metrics->setColumnStretch(2, 1);
    root->addLayout(metrics);

    auto *fabric = new QFrame(this);
    fabric->setStyleSheet(QStringLiteral(
        "QFrame { background:#101010;border:1px solid #303030;border-radius:13px; }"
        "QLabel#fabricTitle { color:#FFFFFF;font-size:10px;font-weight:800;letter-spacing:1px; }"
        "QLabel#fabricMeta { color:#A7A7A7;font-size:9px; }"));
    auto *fabricLayout = new QVBoxLayout(fabric);
    fabricLayout->setContentsMargins(14, 10, 14, 10);
    fabricLayout->setSpacing(2);
    auto *fabricTitle = new QLabel(QStringLiteral("SYSTEM FABRIC  /  PROVIDER STATUS"), fabric);
    fabricTitle->setObjectName(QStringLiteral("fabricTitle"));
    fabricLayout->addWidget(fabricTitle);

    auto *states = new QGridLayout;
    cpuProviderState_ = make_provider_state(QStringLiteral("HOST CPU API"), QStringLiteral("STARTING"), fabric);
    memoryProviderState_ = make_provider_state(QStringLiteral("HOST MEMORY API"), QStringLiteral("STARTING"), fabric);
    storageProviderState_ = make_provider_state(QStringLiteral("ROOT STORAGE API"), QStringLiteral("STARTING"), fabric);
    auto *kernelState = make_provider_state(QStringLiteral("DAK KERNEL TELEMETRY"),
        QStringLiteral("PROVIDER NOT ATTACHED"), fabric);
    auto *networkState = make_provider_state(QStringLiteral("NETWORK TELEMETRY"),
        QStringLiteral("PROVIDER NOT ATTACHED"), fabric);
    auto *gpuState = make_provider_state(QStringLiteral("GPU / NPU"),
        QStringLiteral("OPEN HARDWARE MONITOR"), fabric);
    for (QLabel *label : {cpuProviderState_, memoryProviderState_, storageProviderState_,
                          kernelState, networkState, gpuState}) {
        label->setObjectName(QStringLiteral("pulseProviderState"));
    }
    states->addWidget(cpuProviderState_, 0, 0);
    states->addWidget(memoryProviderState_, 0, 1);
    states->addWidget(storageProviderState_, 0, 2);
    states->addWidget(kernelState, 1, 0);
    states->addWidget(networkState, 1, 1);
    states->addWidget(gpuState, 1, 2);
    fabricLayout->addLayout(states);
    root->addWidget(fabric);

    auto *footer = new QHBoxLayout;
    auto *host = new QLabel(QStringLiteral("%1  ·  %2")
        .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture()), this);
    host->setStyleSheet(QStringLiteral("color:#A7A7A7;font-size:9px;"));
    updatedAt_ = new QLabel(QStringLiteral("ОЖИДАНИЕ ИЗМЕРЕНИЯ"), this);
    updatedAt_->setStyleSheet(QStringLiteral("color:#FFE600;font-size:9px;font-weight:700;"));
    footer->addWidget(host);
    footer->addStretch();
    footer->addWidget(updatedAt_);
    root->addLayout(footer);

    auto *timer = new QTimer(this);
    timer->setInterval(1200);
    timer->setTimerType(Qt::CoarseTimer);
    connect(timer, &QTimer::timeout, this, [this] { refresh(); });
    refresh();
    timer->start();
}

void SystemObservatoryPanel::refresh()
{
    const HostTelemetrySnapshot snapshot = sampler_.sample();

    if (snapshot.cpu.sample_available) {
        cpuValue_->setText(QStringLiteral("%1%").arg(snapshot.cpu.percent, 0, 'f', 0));
        cpuDetail_->setText(snapshot.cpu.percent >= 85.0
            ? QStringLiteral("Высокая текущая загрузка")
            : QStringLiteral("Загрузка хостовой ОС"));
        cpuBar_->setValue(progress_value(snapshot.cpu.percent));
        cpuHistory_->push(snapshot.cpu.percent);
    } else if (snapshot.cpu.provider_available) {
        cpuValue_->setText(QStringLiteral("…"));
        cpuDetail_->setText(QStringLiteral("Собираем пару измерений для расчёта"));
        cpuBar_->setValue(0);
    } else {
        cpuValue_->setText(QStringLiteral("N/A"));
        cpuDetail_->setText(QStringLiteral("Счётчик CPU недоступен на этой платформе"));
        cpuBar_->setValue(0);
    }

    if (snapshot.memory.sample_available && snapshot.memory.total_bytes > 0) {
        memoryValue_->setText(QStringLiteral("%1%")
            .arg(snapshot.memory.percent, 0, 'f', 0));
        memoryDetail_->setText(QStringLiteral("%1 / %2 занято")
            .arg(human_bytes(snapshot.memory.used_bytes),
                 human_bytes(snapshot.memory.total_bytes)));
        memoryBar_->setValue(progress_value(snapshot.memory.percent));
        memoryHistory_->push(snapshot.memory.percent);
    } else {
        memoryValue_->setText(QStringLiteral("N/A"));
        memoryDetail_->setText(QStringLiteral("Провайдер памяти недоступен"));
        memoryBar_->setValue(0);
    }

    const QStorageInfo storage = QStorageInfo::root();
    bool storage_available = false;
    if (storage.isValid() && storage.isReady() && storage.bytesTotal() > 0 &&
        storage.bytesAvailable() >= 0) {
        const auto total = static_cast<std::uint64_t>(storage.bytesTotal());
        const auto available = static_cast<std::uint64_t>(storage.bytesAvailable());
        if (available <= total) {
            const std::uint64_t used = total - available;
            const double percent = (static_cast<double>(used) * 100.0) /
                static_cast<double>(total);
            storageValue_->setText(QStringLiteral("%1%").arg(percent, 0, 'f', 0));
            storageDetail_->setText(QStringLiteral("%1 / %2 · %3 свободно")
                .arg(human_bytes(used), human_bytes(total), human_bytes(available)));
            storageBar_->setValue(progress_value(percent));
            storageHistory_->push(percent);
            storage_available = true;
        }
    }
    if (!storage_available) {
        storageValue_->setText(QStringLiteral("N/A"));
        storageDetail_->setText(QStringLiteral("Корневой том не предоставил данные"));
        storageBar_->setValue(0);
    }

    set_provider_state(cpuProviderState_, QStringLiteral("HOST CPU API"),
        snapshot.cpu.provider_available);
    set_provider_state(memoryProviderState_, QStringLiteral("HOST MEMORY API"),
        snapshot.memory.provider_available);
    set_provider_state(storageProviderState_, QStringLiteral("ROOT STORAGE API"),
        storage_available);

    const int active_sources =
        static_cast<int>(snapshot.cpu.provider_available) +
        static_cast<int>(snapshot.memory.provider_available) +
        static_cast<int>(storage_available);
    overallState_->setText(active_sources == 3
        ? QStringLiteral("● LIVE · 3 SOURCES")
        : QStringLiteral("● PARTIAL · %1 SOURCES").arg(active_sources));
    updatedAt_->setText(QStringLiteral("ОБНОВЛЕНО  %1")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))));
}

} // namespace dak::desktop
