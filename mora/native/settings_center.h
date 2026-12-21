#ifndef DAK_MORA_SETTINGS_CENTER_H
#define DAK_MORA_SETTINGS_CENTER_H

#include <QDialog>
#include <memory>

class SettingsCenterDialog final : public QDialog {
public:
    explicit SettingsCenterDialog(QWidget *parent = nullptr);
    ~SettingsCenterDialog() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

#endif
