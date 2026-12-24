#pragma once

#include "repository_catalog.hpp"

#include <QJsonObject>
#include <QMainWindow>
#include <QVector>

class QComboBox;
class QFrame;
class QGridLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QWidget;

class RepositoryWorkspaceWindow final : public QMainWindow {
public:
    RepositoryWorkspaceWindow(QVector<RepositoryEntry> repositories,
                              const QJsonObject &tokens,
                              QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void buildUi();
    void applyTheme();
    void applyFilters();
    void rebuildCards();
    void selectRepository(const QString &id);
    void updateInspector(const RepositoryEntry &entry);
    void setTheme(bool dark);
    void setCompact(bool compact);
    QString themeStyleSheet() const;
    int gridColumnCount() const;
    QFrame *metric(const QString &value, const QString &caption, QWidget *parent);

    QVector<RepositoryEntry> repositories_;
    QJsonObject tokens_;
    QJsonObject activeTheme_;
    QString selectedId_;
    QString selectedDomain_;
    bool darkTheme_ = true;
    bool compact_ = false;

    QLineEdit *search_ = nullptr;
    QComboBox *domainFilter_ = nullptr;
    QPushButton *themeButton_ = nullptr;
    QPushButton *densityButton_ = nullptr;
    QLabel *resultCount_ = nullptr;
    QListWidget *domainList_ = nullptr;
    QScrollArea *cardScroll_ = nullptr;
    QWidget *cardHost_ = nullptr;
    QGridLayout *cardGrid_ = nullptr;
    QLabel *inspectorName_ = nullptr;
    QLabel *inspectorDomain_ = nullptr;
    QLabel *inspectorDescription_ = nullptr;
    QLabel *inspectorFullName_ = nullptr;
    QLabel *inspectorVisibility_ = nullptr;
    QLabel *inspectorBranch_ = nullptr;
    QLabel *providerBoundary_ = nullptr;
    QPushButton *openGitHubButton_ = nullptr;
    QPushButton *copyCloneButton_ = nullptr;
};
