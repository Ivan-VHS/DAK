#include "alarm_clock_window.hpp"

#include <QAction>
#include <QAbstractItemView>
#include <QByteArray>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDataStream>
#include <QCloseEvent>
#include <QDateTime>
#include <QFrame>
#include <QDateTimeEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLocale>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSoundEffect>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimeEdit>
#include <QTimeZone>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QUuid>

#include <algorithm>
#include <array>
#include <utility>
#include <cmath>
#include <numbers>

namespace glassinecracks {
namespace {

constexpr int kSnoozeMinutes = 5;
constexpr int kClockRefreshMs = 250;
constexpr int kSchedulerRefreshMs = 500;
constexpr quint8 kEveryDay = 0x7Fu;

const std::array<const char*, 7> kDayNames{
    "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
};

QString application_style() {
    return QStringLiteral(R"(
        QMainWindow, QWidget {
            background: #F6F5EF;
            color: #171715;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 10pt;
        }
        QFrame#hero, QFrame#panel {
            background: rgba(255,255,255,238);
            border: 1px solid #E4E1D5;
            border-radius: 18px;
        }
        QLabel#eyebrow {
            color: #77756B;
            font-size: 9pt;
            font-weight: 600;
            letter-spacing: 1px;
        }
        QLabel#clock {
            color: #111111;
            font-size: 56pt;
            font-weight: 600;
        }
        QLabel#date {
            color: #59584F;
            font-size: 13pt;
        }
        QLabel#nextAlarm {
            color: #1A1A16;
            font-size: 13pt;
            font-weight: 600;
        }
        QTableWidget {
            background: #FFFFFF;
            alternate-background-color: #FAF9F5;
            border: 1px solid #E7E4D9;
            border-radius: 12px;
            gridline-color: #ECE9DF;
            selection-background-color: #FFF3A9;
            selection-color: #171715;
        }
        QHeaderView::section {
            background: #F4F2E9;
            color: #555348;
            border: 0;
            border-bottom: 1px solid #DFDCCF;
            padding: 11px 9px;
            font-weight: 600;
        }
        QTableWidget::item { padding: 8px; }
        QPushButton {
            background: #FFFFFF;
            border: 1px solid #DAD7CC;
            border-radius: 11px;
            padding: 10px 15px;
            min-height: 22px;
            color: #20201B;
        }
        QPushButton:hover { background: #FFF8D1; border-color: #C7B75C; }
        QPushButton:pressed { background: #F2E6A4; }
        QPushButton#primary {
            background: #FFE600;
            border-color: #DCC600;
            color: #171715;
            font-weight: 700;
        }
        QPushButton#primary:hover { background: #FFEF69; }
        QPushButton#danger {
            background: #FFF5F1;
            border-color: #E5B9AA;
            color: #8B3528;
        }
        QLineEdit, QTimeEdit {
            background: #FFFFFF;
            border: 1px solid #DAD7CC;
            border-radius: 9px;
            padding: 8px 10px;
            min-height: 22px;
            selection-background-color: #FFE600;
            color: #171715;
        }
        QCheckBox { spacing: 7px; color: #333229; }
        QStatusBar {
            background: #F6F5EF;
            color: #626055;
            border-top: 1px solid #E5E2D8;
        }
        QToolBar {
            background: transparent;
            border: 0;
            spacing: 8px;
            padding: 4px;
        }
    )");
}

[[nodiscard]] QByteArray alarm_wave_data() {
    constexpr quint32 sample_rate = 44100u;
    constexpr quint32 duration_seconds = 3u;
    constexpr quint32 sample_count = sample_rate * duration_seconds;
    constexpr quint32 data_bytes = sample_count * 2u;

    QByteArray wave;
    wave.reserve(static_cast<qsizetype>(44u + data_bytes));
    QDataStream stream(&wave, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);

    stream.writeRawData("RIFF", 4);
    stream << quint32(36u + data_bytes);
    stream.writeRawData("WAVE", 4);
    stream.writeRawData("fmt ", 4);
    stream << quint32(16u);
    stream << quint16(1u);
    stream << quint16(1u);
    stream << sample_rate;
    stream << quint32(sample_rate * 2u);
    stream << quint16(2u);
    stream << quint16(16u);
    stream.writeRawData("data", 4);
    stream << data_bytes;

    for (quint32 index = 0u; index < sample_count; ++index) {
        const double seconds = static_cast<double>(index) /
            static_cast<double>(sample_rate);
        const double cycle = std::fmod(seconds, 1.0);
        const double pulse = std::fmod(seconds, 0.25);
        const bool audible = cycle < 0.78;
        const double frequency = pulse < 0.125 ? 880.0 : 1174.66;
        double envelope = 0.0;
        if (audible) {
            envelope = pulse < 0.012
                ? pulse / 0.012
                : (pulse > 0.205 ? std::max(0.0, (0.25 - pulse) / 0.045) : 1.0);
        }
        const double sample = std::sin(2.0 * std::numbers::pi * frequency * seconds)
            * envelope * 0.58;
        const auto pcm = static_cast<qint16>(sample * 32767.0);
        stream << pcm;
    }
    return wave;
}

class AlarmEditorDialog final : public QDialog {
public:
    AlarmEditorDialog(const AlarmEntry* initial, QWidget* parent)
        : QDialog(parent) {
        setWindowTitle(initial == nullptr
            ? QStringLiteral("Add alarm")
            : QStringLiteral("Edit alarm"));
        setModal(true);
        setMinimumWidth(440);

        auto* outer = new QVBoxLayout(this);
        auto* heading = new QLabel(
            initial == nullptr ? QStringLiteral("NEW ALARM") : QStringLiteral("ALARM SETTINGS"),
            this
        );
        heading->setObjectName(QStringLiteral("eyebrow"));
        outer->addWidget(heading);

        auto* form = new QFormLayout();
        label_edit_ = new QLineEdit(this);
        label_edit_->setPlaceholderText(QStringLiteral("Wake up, medication, meeting…"));
        time_edit_ = new QTimeEdit(this);
        time_edit_->setDisplayFormat(QStringLiteral("HH:mm"));
        time_edit_->setTime(initial != nullptr && initial->time.isValid()
            ? initial->time
            : QTime(7, 0));

        form->addRow(QStringLiteral("Label"), label_edit_);
        form->addRow(QStringLiteral("Time"), time_edit_);
        outer->addLayout(form);

        auto* repeat_label = new QLabel(QStringLiteral("REPEAT"), this);
        repeat_label->setObjectName(QStringLiteral("eyebrow"));
        outer->addWidget(repeat_label);

        auto* day_row = new QHBoxLayout();
        for (std::size_t index = 0; index < day_checks_.size(); ++index) {
            day_checks_[index] = new QCheckBox(
                QString::fromLatin1(kDayNames[index]), this
            );
            const quint8 bit = static_cast<quint8>(
                1u << static_cast<unsigned>(index)
            );
            const bool checked = initial == nullptr
                ? true
                : (initial->repeat_days & bit) != 0u;
            day_checks_[index]->setChecked(checked);
            day_row->addWidget(day_checks_[index]);
        }
        outer->addLayout(day_row);

        auto* hint = new QLabel(
            QStringLiteral("No days selected creates a one-time alarm. "
                           "The app must remain running for alarms to sound."),
            this
        );
        hint->setWordWrap(true);
        hint->setStyleSheet(QStringLiteral("color:#77756B;"));
        outer->addWidget(hint);

        auto* buttons = new QDialogButtonBox(
            QDialogButtonBox::Save | QDialogButtonBox::Cancel,
            Qt::Horizontal,
            this
        );
        buttons->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("primary"));
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        outer->addWidget(buttons);

        if (initial != nullptr) {
            label_edit_->setText(initial->label);
        }
    }

    [[nodiscard]] QString alarm_label() const {
        const QString trimmed = label_edit_->text().trimmed();
        return trimmed.isEmpty() ? QStringLiteral("Alarm") : trimmed.left(80);
    }

    [[nodiscard]] QTime alarm_time() const {
        return time_edit_->time();
    }

    [[nodiscard]] quint8 repeat_days() const {
        quint8 mask = 0u;
        for (std::size_t index = 0; index < day_checks_.size(); ++index) {
            if (day_checks_[index]->isChecked()) {
                mask = static_cast<quint8>(
                    mask | static_cast<quint8>(1u << static_cast<unsigned>(index))
                );
            }
        }
        return mask;
    }

private:
    QLineEdit* label_edit_{nullptr};
    QTimeEdit* time_edit_{nullptr};
    std::array<QCheckBox*, 7> day_checks_{};
};

} // namespace

AlarmClockWindow::AlarmClockWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Glassinecracks · Alarms"));
    resize(1160, 820);
    setMinimumSize(900, 660);
    setStyleSheet(application_style());

    QSettings::setDefaultFormat(QSettings::IniFormat);
    create_alarm_tone();
    sound_ = new QSoundEffect(this);
    sound_->setLoopCount(QSoundEffect::Infinite);
    sound_->setVolume(0.82);
    const QString app_data = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation
    );
    sound_->setSource(QUrl::fromLocalFile(
        QDir(app_data).filePath(QStringLiteral("alarm-tone.wav"))
    ));

    build_ui();
    build_tray();
    load_alarms();
    refresh_alarm_table();
    refresh_clock();

    tick_timer_ = new QTimer(this);
    tick_timer_->setTimerType(Qt::PreciseTimer);
    tick_timer_->setInterval(kSchedulerRefreshMs);
    connect(tick_timer_, &QTimer::timeout, this, [this] {
        refresh_clock();
        check_due_alarms();
    });
    tick_timer_->start();
}

AlarmClockWindow::~AlarmClockWindow() {
    stop_alarm_sound();
    save_alarms();
}

void AlarmClockWindow::build_ui() {
    auto* shell = new QWidget(this);
    auto* outer = new QVBoxLayout(shell);
    outer->setContentsMargins(24, 22, 24, 18);
    outer->setSpacing(16);

    auto* masthead = new QHBoxLayout();
    auto* brand = new QVBoxLayout();
    auto* brand_name = new QLabel(QStringLiteral("GLASSINECRACKS"), shell);
    brand_name->setStyleSheet(QStringLiteral(
        "font-size:15pt;font-weight:800;letter-spacing:2px;color:#171715;"
    ));
    auto* brand_subtitle = new QLabel(
        QStringLiteral("LOCAL ALARM CLOCK  /  MORA"),
        shell
    );
    brand_subtitle->setObjectName(QStringLiteral("eyebrow"));
    brand->addWidget(brand_name);
    brand->addWidget(brand_subtitle);
    masthead->addLayout(brand);
    masthead->addStretch(1);

    auto* add_button = new QPushButton(QStringLiteral("+  Add alarm"), shell);
    add_button->setObjectName(QStringLiteral("primary"));
    connect(add_button, &QPushButton::clicked, this, &AlarmClockWindow::add_alarm);
    masthead->addWidget(add_button);
    outer->addLayout(masthead);

    auto* hero = new QFrame(shell);
    hero->setObjectName(QStringLiteral("hero"));
    auto* hero_layout = new QHBoxLayout(hero);
    hero_layout->setContentsMargins(24, 22, 24, 22);
    auto* clock_column = new QVBoxLayout();
    auto* eyebrow = new QLabel(QStringLiteral("CURRENT LOCAL TIME"), hero);
    eyebrow->setObjectName(QStringLiteral("eyebrow"));
    clock_label_ = new QLabel(QStringLiteral("--:--:--"), hero);
    clock_label_->setObjectName(QStringLiteral("clock"));
    date_label_ = new QLabel(QStringLiteral(""), hero);
    date_label_->setObjectName(QStringLiteral("date"));
    clock_column->addWidget(eyebrow);
    clock_column->addWidget(clock_label_);
    clock_column->addWidget(date_label_);
    hero_layout->addLayout(clock_column, 3);

    auto* vertical_rule = new QFrame(hero);
    vertical_rule->setFrameShape(QFrame::VLine);
    vertical_rule->setStyleSheet(QStringLiteral("color:#E7E3D7;"));
    hero_layout->addWidget(vertical_rule);

    auto* next_column = new QVBoxLayout();
    auto* next_title = new QLabel(QStringLiteral("NEXT ALARM"), hero);
    next_title->setObjectName(QStringLiteral("eyebrow"));
    next_alarm_label_ = new QLabel(QStringLiteral("No active alarms"), hero);
    next_alarm_label_->setObjectName(QStringLiteral("nextAlarm"));
    next_alarm_label_->setWordWrap(true);
    zone_label_ = new QLabel(QStringLiteral(""), hero);
    zone_label_->setStyleSheet(QStringLiteral("color:#77756B;"));
    next_column->addWidget(next_title);
    next_column->addWidget(next_alarm_label_);
    next_column->addStretch(1);
    next_column->addWidget(zone_label_);
    hero_layout->addLayout(next_column, 2);
    outer->addWidget(hero);

    auto* panel = new QFrame(shell);
    panel->setObjectName(QStringLiteral("panel"));
    auto* panel_layout = new QVBoxLayout(panel);
    panel_layout->setContentsMargins(16, 15, 16, 15);
    auto* section_header = new QHBoxLayout();
    auto* section_title = new QLabel(QStringLiteral("YOUR ALARMS"), panel);
    section_title->setObjectName(QStringLiteral("eyebrow"));
    section_header->addWidget(section_title);
    section_header->addStretch(1);
    auto* edit_button = new QPushButton(QStringLiteral("Edit"), panel);
    auto* delete_button = new QPushButton(QStringLiteral("Delete"), panel);
    delete_button->setObjectName(QStringLiteral("danger"));
    connect(edit_button, &QPushButton::clicked,
            this, &AlarmClockWindow::edit_selected_alarm);
    connect(delete_button, &QPushButton::clicked,
            this, &AlarmClockWindow::delete_selected_alarm);
    section_header->addWidget(edit_button);
    section_header->addWidget(delete_button);
    panel_layout->addLayout(section_header);

    alarm_table_ = new QTableWidget(panel);
    alarm_table_->setColumnCount(5);
    alarm_table_->setHorizontalHeaderLabels({
        QStringLiteral("On"), QStringLiteral("Time"),
        QStringLiteral("Alarm"), QStringLiteral("Repeat"),
        QStringLiteral("Next occurrence")
    });
    alarm_table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    alarm_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    alarm_table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    alarm_table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    alarm_table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    alarm_table_->verticalHeader()->setVisible(false);
    alarm_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    alarm_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    alarm_table_->setAlternatingRowColors(true);
    alarm_table_->setShowGrid(false);
    alarm_table_->setMinimumHeight(260);
    alarm_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(alarm_table_, &QTableWidget::cellChanged,
            this, &AlarmClockWindow::handle_enabled_changed);
    connect(alarm_table_, &QTableWidget::itemDoubleClicked,
            this, [this](QTableWidgetItem*) { edit_selected_alarm(); });
    panel_layout->addWidget(alarm_table_);
    outer->addWidget(panel, 1);

    auto* footer = new QHBoxLayout();
    status_label_ = new QLabel(
        QStringLiteral("Alarms are stored locally on this device."),
        shell
    );
    status_label_->setStyleSheet(QStringLiteral("color:#77756B;"));
    footer->addWidget(status_label_);
    footer->addStretch(1);
    auto* sound_test = new QPushButton(QStringLiteral("Test sound"), shell);
    connect(sound_test, &QPushButton::clicked, this, [this] {
        if (sound_ == nullptr) return;
        sound_->play();
        QTimer::singleShot(1800, this, [this] {
            if (active_alarm_id_.isEmpty()) stop_alarm_sound();
        });
        status_label_->setText(QStringLiteral("Alarm sound test."));
    });
    footer->addWidget(sound_test);
    outer->addLayout(footer);

    setCentralWidget(shell);
    statusBar()->showMessage(
        QStringLiteral("Keep Glassinecracks running to receive alarms. "
                       "System wake-from-sleep scheduling is not yet connected.")
    );
}

void AlarmClockWindow::build_tray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    tray_ = new QSystemTrayIcon(
        style()->standardIcon(QStyle::SP_ComputerIcon),
        this
    );
    tray_->setToolTip(QStringLiteral("Glassinecracks alarms"));

    auto* menu = new QMenu(this);
    QAction* show_action = menu->addAction(QStringLiteral("Open Glassinecracks"));
    QAction* quit_action = menu->addAction(QStringLiteral("Quit"));
    connect(show_action, &QAction::triggered, this, &AlarmClockWindow::show_window);
    connect(quit_action, &QAction::triggered, this, [this] {
        exiting_ = true;
        close();
    });
    tray_->setContextMenu(menu);
    connect(tray_, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger ||
                    reason == QSystemTrayIcon::DoubleClick) {
                    show_window();
                }
            });
    tray_->show();
}

void AlarmClockWindow::create_alarm_tone() {
    const QString app_data = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation
    );
    if (app_data.isEmpty() || !QDir().mkpath(app_data)) {
        return;
    }

    const QString tone_path = QDir(app_data).filePath(
        QStringLiteral("alarm-tone.wav")
    );
    QFile file(tone_path);
    if (file.exists() && file.size() > 44) {
        return;
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    const QByteArray wave = alarm_wave_data();
    (void)file.write(wave);
    file.close();
}

void AlarmClockWindow::load_alarms() {
    QSettings settings;
    const QByteArray data = settings.value(
        QStringLiteral("clock/alarms-v1")
    ).toByteArray();
    const QJsonDocument document = QJsonDocument::fromJson(data);
    if (!document.isArray()) {
        alarms_.clear();
        return;
    }

    const QDateTime now = QDateTime::currentDateTime();
    for (const QJsonValue& value : document.array()) {
        if (!value.isObject()) continue;
        const QJsonObject object = value.toObject();
        AlarmEntry alarm;
        alarm.id = object.value(QStringLiteral("id")).toString();
        alarm.label = object.value(QStringLiteral("label")).toString();
        alarm.time = QTime::fromString(
            object.value(QStringLiteral("time")).toString(),
            QStringLiteral("HH:mm")
        );
        alarm.repeat_days = static_cast<quint8>(
            object.value(QStringLiteral("repeatDays")).toInt(0) & 0x7F
        );
        alarm.enabled = object.value(QStringLiteral("enabled")).toBool(true);
        alarm.next_occurrence = QDateTime::fromString(
            object.value(QStringLiteral("nextOccurrence")).toString(),
            Qt::ISODateWithMs
        );
        alarm.snooze_until = QDateTime::fromString(
            object.value(QStringLiteral("snoozeUntil")).toString(),
            Qt::ISODateWithMs
        );

        if (alarm.id.isEmpty() || !alarm.time.isValid()) continue;
        if (alarm.label.isEmpty()) alarm.label = QStringLiteral("Alarm");
        if (alarm.enabled && !alarm.next_occurrence.isValid()) {
            AlarmScheduler::schedule(alarm, now);
        }
        if (alarm.snooze_until.isValid() && alarm.snooze_until <= now) {
            // A snooze that elapsed while the app was closed should ring on
            // launch rather than silently disappearing.
        }
        alarms_.push_back(std::move(alarm));
    }
}

void AlarmClockWindow::save_alarms() const {
    QJsonArray values;
    for (const AlarmEntry& alarm : alarms_) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), alarm.id);
        object.insert(QStringLiteral("label"), alarm.label);
        object.insert(QStringLiteral("time"), alarm.time.toString(QStringLiteral("HH:mm")));
        object.insert(QStringLiteral("repeatDays"), static_cast<int>(alarm.repeat_days));
        object.insert(QStringLiteral("enabled"), alarm.enabled);
        object.insert(QStringLiteral("nextOccurrence"),
                       alarm.next_occurrence.toString(Qt::ISODateWithMs));
        object.insert(QStringLiteral("snoozeUntil"),
                       alarm.snooze_until.toString(Qt::ISODateWithMs));
        values.push_back(object);
    }

    QSettings settings;
    settings.setValue(
        QStringLiteral("clock/alarms-v1"),
        QJsonDocument(values).toJson(QJsonDocument::Compact)
    );
    settings.sync();
}

void AlarmClockWindow::refresh_alarm_table() {
    rebuilding_table_ = true;
    alarm_table_->setRowCount(0);

    for (const AlarmEntry& alarm : alarms_) {
        const int row = alarm_table_->rowCount();
        alarm_table_->insertRow(row);

        auto* enabled = new QTableWidgetItem();
        enabled->setFlags(
            Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable
        );
        enabled->setCheckState(alarm.enabled ? Qt::Checked : Qt::Unchecked);
        enabled->setData(Qt::UserRole, alarm.id);
        alarm_table_->setItem(row, 0, enabled);

        auto* time = new QTableWidgetItem(alarm.time.toString(QStringLiteral("HH:mm")));
        time->setData(Qt::UserRole, alarm.id);
        alarm_table_->setItem(row, 1, time);

        auto* label = new QTableWidgetItem(alarm.label);
        label->setData(Qt::UserRole, alarm.id);
        alarm_table_->setItem(row, 2, label);

        auto* repeat = new QTableWidgetItem(
            AlarmScheduler::repeat_summary(alarm.repeat_days)
        );
        repeat->setData(Qt::UserRole, alarm.id);
        alarm_table_->setItem(row, 3, repeat);

        QString next = QStringLiteral("—");
        if (alarm.snooze_until.isValid()) {
            next = QStringLiteral("Snoozed · %1").arg(
                alarm.snooze_until.toString(QStringLiteral("dd MMM HH:mm"))
            );
        } else if (alarm.next_occurrence.isValid()) {
            next = alarm.next_occurrence.toString(QStringLiteral("ddd, dd MMM HH:mm"));
        }
        if (!alarm.enabled) next = QStringLiteral("Off");

        auto* next_item = new QTableWidgetItem(next);
        next_item->setData(Qt::UserRole, alarm.id);
        alarm_table_->setItem(row, 4, next_item);
        alarm_table_->setRowHeight(row, 42);
    }

    rebuilding_table_ = false;
    update_next_alarm_label();
}

void AlarmClockWindow::refresh_clock() {
    const QDateTime now = QDateTime::currentDateTime();
    clock_label_->setText(now.toString(QStringLiteral("HH:mm:ss")));
    date_label_->setText(QLocale().toString(
        now.date(),
        QLocale::LongFormat
    ));
    const QByteArray zone = QTimeZone::systemTimeZoneId();
    zone_label_->setText(QStringLiteral("Local time · %1")
        .arg(QString::fromUtf8(zone).replace(QLatin1Char('_'), QLatin1Char(' '))));
}

void AlarmClockWindow::check_due_alarms() {
    if (!active_alarm_id_.isEmpty()) {
        return;
    }

    const QDateTime now = QDateTime::currentDateTime();
    for (AlarmEntry& alarm : alarms_) {
        if (AlarmScheduler::is_due(alarm, now)) {
            active_alarm_id_ = alarm.id;
            save_alarms();
            refresh_alarm_table();
            show_alarm_alert(alarm);
            if (sound_ != nullptr) {
                sound_->play();
                if (sound_->status() == QSoundEffect::Error) {
                    status_label_->setText(
                        QStringLiteral("Alarm is active, but the audio backend could not start.")
                    );
                } else {
                    status_label_->setText(QStringLiteral("Alarm ringing: %1").arg(alarm.label));
                }
            }
            if (tray_ != nullptr) {
                tray_->showMessage(
                    QStringLiteral("Glassinecracks alarm"),
                    alarm.label,
                    QSystemTrayIcon::Warning,
                    10000
                );
            }
            return;
        }
    }
}

void AlarmClockWindow::show_alarm_alert(const AlarmEntry& alarm) {
    if (alert_dialog_ != nullptr) {
        return;
    }

    auto* dialog = new QDialog(this);
    alert_dialog_ = dialog;
    dialog->setWindowTitle(QStringLiteral("Alarm"));
    dialog->setWindowFlags(
        dialog->windowFlags() | Qt::WindowStaysOnTopHint
    );
    dialog->setWindowFlag(Qt::WindowCloseButtonHint, false);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setMinimumWidth(380);

    connect(dialog, &QDialog::finished, this, [this](int) {
        if (!active_alarm_id_.isEmpty()) {
            QTimer::singleShot(80, this, [this] {
                if (active_alarm_id_.isEmpty() || alert_dialog_ != nullptr) {
                    return;
                }
                const AlarmEntry* alarm = find_alarm(active_alarm_id_);
                if (alarm != nullptr) {
                    show_alarm_alert(*alarm);
                }
            });
        }
    });

    auto* layout = new QVBoxLayout(dialog);
    auto* heading = new QLabel(QStringLiteral("TIME TO WAKE UP"), dialog);
    heading->setObjectName(QStringLiteral("eyebrow"));
    auto* time = new QLabel(
        QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")),
        dialog
    );
    time->setStyleSheet(QStringLiteral("font-size:42pt;font-weight:700;color:#171715;"));
    auto* label = new QLabel(alarm.label, dialog);
    label->setStyleSheet(QStringLiteral("font-size:14pt;color:#555348;"));
    label->setAlignment(Qt::AlignCenter);
    layout->addWidget(heading, 0, Qt::AlignHCenter);
    layout->addWidget(time, 0, Qt::AlignHCenter);
    layout->addWidget(label, 0, Qt::AlignHCenter);

    auto* buttons = new QHBoxLayout();
    auto* snooze_button = new QPushButton(
        QStringLiteral("Snooze %1 min").arg(kSnoozeMinutes), dialog
    );
    auto* dismiss_button = new QPushButton(QStringLiteral("Dismiss"), dialog);
    dismiss_button->setObjectName(QStringLiteral("primary"));
    buttons->addWidget(snooze_button);
    buttons->addWidget(dismiss_button);
    layout->addLayout(buttons);

    connect(snooze_button, &QPushButton::clicked,
            this, &AlarmClockWindow::snooze_active_alarm);
    connect(dismiss_button, &QPushButton::clicked,
            this, &AlarmClockWindow::dismiss_active_alarm);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void AlarmClockWindow::stop_alarm_sound() {
    if (sound_ != nullptr) {
        sound_->stop();
    }
}

void AlarmClockWindow::snooze_active_alarm() {
    AlarmEntry* alarm = find_alarm(active_alarm_id_);
    if (alarm == nullptr) return;

    AlarmScheduler::snooze(
        *alarm,
        QDateTime::currentDateTime(),
        kSnoozeMinutes
    );
    stop_alarm_sound();
    active_alarm_id_.clear();
    if (alert_dialog_ != nullptr) alert_dialog_->close();
    save_alarms();
    refresh_alarm_table();
    status_label_->setText(QStringLiteral("Snoozed for %1 minutes.").arg(kSnoozeMinutes));
}

void AlarmClockWindow::dismiss_active_alarm() {
    AlarmEntry* alarm = find_alarm(active_alarm_id_);
    if (alarm == nullptr) return;

    AlarmScheduler::dismiss(*alarm, QDateTime::currentDateTime());
    stop_alarm_sound();
    active_alarm_id_.clear();
    if (alert_dialog_ != nullptr) alert_dialog_->close();
    save_alarms();
    refresh_alarm_table();
    status_label_->setText(QStringLiteral("Alarm dismissed."));
}

void AlarmClockWindow::add_alarm() {
    AlarmEditorDialog dialog(nullptr, this);
    if (dialog.exec() != QDialog::Accepted) return;

    AlarmEntry alarm;
    alarm.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    alarm.label = dialog.alarm_label();
    alarm.time = dialog.alarm_time();
    alarm.repeat_days = dialog.repeat_days();
    alarm.enabled = true;
    AlarmScheduler::schedule(alarm, QDateTime::currentDateTime());
    alarms_.push_back(std::move(alarm));
    save_alarms();
    refresh_alarm_table();
    status_label_->setText(QStringLiteral("Alarm added."));
}

void AlarmClockWindow::edit_selected_alarm() {
    const int index = selected_alarm_index();
    if (index < 0 || index >= alarms_.size()) return;

    AlarmEntry& alarm = alarms_[index];
    AlarmEditorDialog dialog(&alarm, this);
    if (dialog.exec() != QDialog::Accepted) return;

    alarm.label = dialog.alarm_label();
    alarm.time = dialog.alarm_time();
    alarm.repeat_days = dialog.repeat_days();
    alarm.snooze_until = {};
    if (alarm.enabled) {
        AlarmScheduler::schedule(alarm, QDateTime::currentDateTime());
    }
    save_alarms();
    refresh_alarm_table();
    status_label_->setText(QStringLiteral("Alarm updated."));
}

void AlarmClockWindow::delete_selected_alarm() {
    const int index = selected_alarm_index();
    if (index < 0 || index >= alarms_.size()) return;

    const QString label = alarms_[index].label;
    if (QMessageBox::question(
            this,
            QStringLiteral("Delete alarm"),
            QStringLiteral("Delete “%1”?").arg(label)
        ) != QMessageBox::Yes) {
        return;
    }

    if (alarms_[index].id == active_alarm_id_) {
        stop_alarm_sound();
        active_alarm_id_.clear();
        if (alert_dialog_ != nullptr) alert_dialog_->close();
    }
    alarms_.removeAt(index);
    save_alarms();
    refresh_alarm_table();
    status_label_->setText(QStringLiteral("Alarm deleted."));
}

void AlarmClockWindow::handle_enabled_changed(int row, int column) {
    if (rebuilding_table_ || column != 0) return;
    QTableWidgetItem* item = alarm_table_->item(row, 0);
    if (item == nullptr) return;

    AlarmEntry* alarm = find_alarm(item->data(Qt::UserRole).toString());
    if (alarm == nullptr) return;

    const bool enabled = item->checkState() == Qt::Checked;
    AlarmScheduler::set_enabled(*alarm, enabled, QDateTime::currentDateTime());
    if (!enabled && alarm->id == active_alarm_id_) {
        stop_alarm_sound();
        active_alarm_id_.clear();
        if (alert_dialog_ != nullptr) alert_dialog_->close();
    }
    save_alarms();
    refresh_alarm_table();
}

void AlarmClockWindow::update_next_alarm_label() {
    const AlarmEntry* next = nullptr;
    QDateTime next_time;
    for (const AlarmEntry& alarm : alarms_) {
        if (!alarm.enabled) continue;
        const QDateTime candidate = alarm.snooze_until.isValid()
            ? alarm.snooze_until
            : alarm.next_occurrence;
        if (candidate.isValid() && (!next_time.isValid() || candidate < next_time)) {
            next = &alarm;
            next_time = candidate;
        }
    }
    if (next == nullptr) {
        next_alarm_label_->setText(QStringLiteral("No active alarms"));
        return;
    }
    next_alarm_label_->setText(
        QStringLiteral("%1  ·  %2
%3")
            .arg(next->time.toString(QStringLiteral("HH:mm")),
                 next->label,
                 next_time.toString(QStringLiteral("ddd, dd MMM")))
    );
}

void AlarmClockWindow::show_window() {
    showNormal();
    raise();
    activateWindow();
    if (alert_dialog_ != nullptr) {
        alert_dialog_->show();
        alert_dialog_->raise();
        alert_dialog_->activateWindow();
    }
}

int AlarmClockWindow::selected_alarm_index() const {
    const int row = alarm_table_->currentRow();
    if (row < 0) return -1;
    const QTableWidgetItem* item = alarm_table_->item(row, 0);
    if (item == nullptr) return -1;
    const QString id = item->data(Qt::UserRole).toString();
    for (int index = 0; index < alarms_.size(); ++index) {
        if (alarms_[index].id == id) return index;
    }
    return -1;
}

AlarmEntry* AlarmClockWindow::find_alarm(const QString& id) {
    for (AlarmEntry& alarm : alarms_) {
        if (alarm.id == id) return &alarm;
    }
    return nullptr;
}

const AlarmEntry* AlarmClockWindow::find_alarm(const QString& id) const {
    for (const AlarmEntry& alarm : alarms_) {
        if (alarm.id == id) return &alarm;
    }
    return nullptr;
}

void AlarmClockWindow::closeEvent(QCloseEvent* event) {
    if (!exiting_ && tray_ != nullptr && tray_->isVisible()) {
        hide();
        tray_->showMessage(
            QStringLiteral("Glassinecracks"),
            QStringLiteral("Alarms remain active in the system tray."),
            QSystemTrayIcon::Information,
            3500
        );
        event->ignore();
        return;
    }

    stop_alarm_sound();
    save_alarms();
    exiting_ = true;
    QCoreApplication::quit();
    event->accept();
}

} // namespace glassinecracks
