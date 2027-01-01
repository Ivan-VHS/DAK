#pragma once

#include <QDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class QPlainTextEdit;

class ControlCenterDialog final : public QDialog {
public:
    explicit ControlCenterDialog(const QString &repositoryRoot, QWidget *parent = nullptr);

    static QString discoverRepositoryRoot();
    bool isValid() const noexcept;
    bool hasLocalRepository() const noexcept;
    QString errorString() const;
    int componentCount() const noexcept;

private:
    bool loadCatalog();
    void buildUi();
    void rebuildTree();
    void updateSelection();
    void openSelectedLocal();
    void openSelectedRemote();
    bool validateRelativePath(const QString &relativePath) const;

    QString repositoryRoot_;
    QString repositoryUrl_;
    QString error_;
    QJsonObject catalog_;
    QJsonArray groups_;
    int componentCount_ = 0;

    QLineEdit *search_ = nullptr;
    QComboBox *groupFilter_ = nullptr;
    QTreeWidget *tree_ = nullptr;
    QLabel *componentName_ = nullptr;
    QLabel *componentStatus_ = nullptr;
    QLabel *componentPath_ = nullptr;
    QPlainTextEdit *componentDescription_ = nullptr;
    QPushButton *openLocal_ = nullptr;
    QPushButton *openRemote_ = nullptr;
};
