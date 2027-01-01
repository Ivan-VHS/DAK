#pragma once

#include <QByteArray>
#include <QDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class ControlCenterDialog final : public QDialog {
public:
    explicit ControlCenterDialog(const QString &repositoryRoot, QWidget *parent = nullptr);

    bool isValid() const noexcept;
    QString errorString() const;

private:
    bool loadCatalog();
    void buildUi();
    void rebuildTree();
    void updateSelection();
    void openSelectedLocal();
    void openSelectedRemote();
    bool validateRelativePath(const QString &relativePath, QByteArray *utf8Path = nullptr) const;

    QString repositoryRoot_;
    QString error_;
    QString repositoryUrl_;
    QJsonObject catalog_;
    QJsonArray groups_;

    QLineEdit *search_ = nullptr;
    QComboBox *groupFilter_ = nullptr;
    QComboBox *statusFilter_ = nullptr;
    QTreeWidget *tree_ = nullptr;
    QLabel *componentName_ = nullptr;
    QLabel *componentStatus_ = nullptr;
    QLabel *componentPath_ = nullptr;
    QPlainTextEdit *componentDescription_ = nullptr;
    QPushButton *openLocal_ = nullptr;
    QPushButton *openRemote_ = nullptr;
};
