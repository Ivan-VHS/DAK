#pragma once

#include "alarm_scheduler.hpp"

#include <QMainWindow>
#include <QPointer>
#include <QVector>

class QLabel;
class QCloseEvent;
class QDialog;
class QSoundEffect;
class QSystemTrayIcon;
class QTableWidget;
class QTimer;

namespace glassinecracks {

class AlarmClockWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit AlarmClockWindow(QWidget* parent = nullptr);
    ~AlarmClockWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void build_ui();
    void build_tray();
    void load_alarms();
    void save_alarms() const;
    void refresh_alarm_table();
    void refresh_clock();
    void check_due_alarms();
    void show_alarm_alert(const AlarmEntry& alarm);
    void stop_alarm_sound();
    void snooze_active_alarm();
    void dismiss_active_alarm();
    void add_alarm();
    void edit_selected_alarm();
    void delete_selected_alarm();
    void handle_enabled_changed(int row, int column);
    void update_next_alarm_label();
    void show_window();
    void create_alarm_tone();

    [[nodiscard]] int selected_alarm_index() const;
    [[nodiscard]] AlarmEntry* find_alarm(const QString& id);
    [[nodiscard]] const AlarmEntry* find_alarm(const QString& id) const;

    QVector<AlarmEntry> alarms_;
    QString active_alarm_id_;
    QPointer<QDialog> alert_dialog_;

    QLabel* clock_label_{nullptr};
    QLabel* date_label_{nullptr};
    QLabel* zone_label_{nullptr};
    QLabel* next_alarm_label_{nullptr};
    QLabel* status_label_{nullptr};
    QTableWidget* alarm_table_{nullptr};
    QSoundEffect* sound_{nullptr};
    QSystemTrayIcon* tray_{nullptr};
    QTimer* tick_timer_{nullptr};

    bool rebuilding_table_{false};
    bool exiting_{false};
};

} // namespace glassinecracks
