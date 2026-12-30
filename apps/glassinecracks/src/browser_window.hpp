#pragma once

#include <QMainWindow>
#include <QString>
#include <QUrl>
#include <QPointer>

class QLineEdit;
class QMenu;
class QTabWidget;
class QWebEngineProfile;
class QWebEngineView;

namespace glassinecracks {

class BrowserWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit BrowserWindow(QWidget* parent = nullptr);

private:
    [[nodiscard]] QWebEngineView* current_view() const;
    QWebEngineView* new_tab(const QUrl& url);
    void navigate_from_address();
    void update_address(const QUrl& url);
    void update_tab_title(QWebEngineView* view, const QString& title);
    void close_tab(int index);
    void add_bookmark();
    void show_bookmarks();
    void open_home();

    QPointer<QTabWidget> tabs_;
    QPointer<QLineEdit> address_;
    QWebEngineProfile* profile_{nullptr};
};

} // namespace glassinecracks
