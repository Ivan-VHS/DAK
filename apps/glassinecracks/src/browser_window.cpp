#include "browser_window.hpp"

#include "address_resolver.hpp"

#include <QAction>
#include <QCursor>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QKeySequence>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QWebEngineDownloadRequest>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <QSettings>
#include <QStringList>

namespace glassinecracks {
namespace {

const QUrl kHomeUrl(QStringLiteral("https://duckduckgo.com/"));

class SafePage final : public QWebEnginePage {
public:
    SafePage(QWebEngineProfile* profile, QObject* parent)
        : QWebEnginePage(profile, parent) {}

protected:
    bool acceptNavigationRequest(
        const QUrl& url,
        NavigationType type,
        bool is_main_frame
    ) override {
        Q_UNUSED(type);
        const QString scheme = url.scheme().toLower();
        if (is_main_frame) {
            return scheme == QStringLiteral("http")
                || scheme == QStringLiteral("https")
                || scheme == QStringLiteral("about");
        }
        return scheme == QStringLiteral("http")
            || scheme == QStringLiteral("https")
            || scheme == QStringLiteral("about")
            || scheme == QStringLiteral("data")
            || scheme == QStringLiteral("blob");
    }
};

QString application_style() {
    return QStringLiteral(R"(
        QMainWindow, QWidget {
            background: #F7F7F2;
            color: #141414;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 10pt;
        }
        QToolBar {
            background: rgba(255,255,255,238);
            border: 1px solid #E4E2D9;
            border-radius: 14px;
            spacing: 6px;
            padding: 7px;
        }
        QToolButton, QToolBar QToolButton {
            background: rgba(255,255,255,220);
            color: #171717;
            border: 1px solid #E4E2D9;
            border-radius: 10px;
            min-width: 34px;
            min-height: 32px;
            padding: 3px 8px;
        }
        QToolButton:hover, QToolBar QToolButton:hover {
            background: #FFF4B0;
            border-color: #D7BD27;
        }
        QToolButton:pressed, QToolBar QToolButton:pressed {
            background: #FFE600;
            color: #111111;
        }
        QLineEdit {
            background: rgba(255,255,255,245);
            color: #141414;
            selection-background-color: #FFE600;
            border: 1px solid #D7D5CB;
            border-radius: 12px;
            padding: 8px 14px;
            min-height: 20px;
        }
        QLineEdit:focus {
            border: 2px solid #D9B900;
            background: #FFFFFF;
        }
        QTabWidget::pane {
            background: #FFFFFF;
            border: 1px solid #E4E2D9;
            border-radius: 13px;
            top: -1px;
        }
        QTabBar::tab {
            background: rgba(255,255,255,190);
            color: #565656;
            border: 1px solid #E4E2D9;
            border-bottom: 0;
            border-top-left-radius: 10px;
            border-top-right-radius: 10px;
            padding: 9px 16px;
            margin-right: 3px;
        }
        QTabBar::tab:selected {
            background: #FFFFFF;
            color: #111111;
            border-bottom: 2px solid #FFE600;
        }
        QStatusBar {
            background: #F7F7F2;
            color: #65645F;
            border-top: 1px solid #E4E2D9;
        }
        QMenu {
            background: #FFFFFF;
            color: #171717;
            border: 1px solid #D8D6CC;
            padding: 5px;
        }
        QMenu::item:selected { background: #FFF4B0; color: #111111; }
    )");
}

} // namespace

BrowserWindow::BrowserWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Glassinecracks"));
    resize(1440, 920);
    setMinimumSize(860, 600);
    setStyleSheet(application_style());

    QString data_root =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (data_root.isEmpty()) {
        data_root = QDir::home().filePath(
            QStringLiteral(".local/share/Ivan-VHS/Glassinecracks")
        );
    }

    if (QDir().mkpath(data_root)) {
        profile_ = new QWebEngineProfile(QStringLiteral("Glassinecracks"), this);
        profile_->setPersistentStoragePath(data_root + QStringLiteral("/browser-data"));
        profile_->setCachePath(data_root + QStringLiteral("/cache"));
        profile_->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
        profile_->setPersistentCookiesPolicy(
            QWebEngineProfile::ForcePersistentCookies
        );
    } else {
        profile_ = new QWebEngineProfile(this);
        statusBar()->showMessage(
            QStringLiteral("Persistent storage is unavailable; this session is temporary."),
            7000
        );
    }

    connect(
        profile_,
        &QWebEngineProfile::downloadRequested,
        this,
        [this](QWebEngineDownloadRequest* download) {
            if (download == nullptr) {
                return;
            }
            const QString suggested = download->suggestedFileName();
            const QString destination = QFileDialog::getSaveFileName(
                this,
                QStringLiteral("Save download"),
                suggested
            );
            if (destination.isEmpty()) {
                download->cancel();
                statusBar()->showMessage(QStringLiteral("Download cancelled."), 4000);
                return;
            }
            const QFileInfo target(destination);
            download->setDownloadDirectory(target.absolutePath());
            download->setDownloadFileName(target.fileName());
            download->accept();
            statusBar()->showMessage(
                QStringLiteral("Download accepted: %1").arg(target.fileName()),
                5000
            );
        }
    );

    auto* toolbar = addToolBar(QStringLiteral("Navigation"));
    toolbar->setMovable(false);
    toolbar->setFloatable(false);

    const auto add_action = [toolbar](const QString& text, const auto& slot) {
        QAction* action = toolbar->addAction(text);
        QObject::connect(action, &QAction::triggered, slot);
        return action;
    };

    add_action(QStringLiteral("←"), [this] {
        if (auto* view = current_view()) view->back();
    });
    add_action(QStringLiteral("→"), [this] {
        if (auto* view = current_view()) view->forward();
    });
    add_action(QStringLiteral("↻"), [this] {
        if (auto* view = current_view()) view->reload();
    });
    add_action(QStringLiteral("⌂"), [this] { open_home(); });

    address_ = new QLineEdit(toolbar);
    address_->setPlaceholderText(
        QStringLiteral("Search or enter an address")
    );
    address_->setClearButtonEnabled(true);
    toolbar->addWidget(address_);
    connect(address_, &QLineEdit::returnPressed,
            this, &BrowserWindow::navigate_from_address);

    QAction* focus_address = add_action(QStringLiteral("Address"), [this] {
        if (address_ != nullptr) {
            address_->setFocus();
            address_->selectAll();
        }
    });
    focus_address->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
    focus_address->setShortcutContext(Qt::WindowShortcut);

    add_action(QStringLiteral("☆"), [this] { add_bookmark(); });
    add_action(QStringLiteral("Bookmarks"), [this] { show_bookmarks(); });

    QAction* create_tab = add_action(QStringLiteral("+"), [this] {
        new_tab(kHomeUrl);
    });
    create_tab->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    create_tab->setShortcutContext(Qt::WindowShortcut);

    QAction* close_current_tab = add_action(QStringLiteral("×"), [this] {
        if (tabs_ != nullptr) close_tab(tabs_->currentIndex());
    });
    close_current_tab->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_W));
    close_current_tab->setShortcutContext(Qt::WindowShortcut);

    tabs_ = new QTabWidget(this);
    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    setCentralWidget(tabs_);
    connect(tabs_, &QTabWidget::tabCloseRequested,
            this, &BrowserWindow::close_tab);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) {
        if (auto* view = current_view()) {
            update_address(view->url());
            setWindowTitle(
                QStringLiteral("%1 · Glassinecracks").arg(view->title())
            );
        }
    });

    new_tab(kHomeUrl);
    statusBar()->showMessage(
        QStringLiteral("Light glass workspace · HTTP(S) only · downloads ask first")
    );
}

QWebEngineView* BrowserWindow::current_view() const {
    if (tabs_ == nullptr) {
        return nullptr;
    }
    return qobject_cast<QWebEngineView*>(tabs_->currentWidget());
}

QWebEngineView* BrowserWindow::new_tab(const QUrl& url) {
    auto* view = new QWebEngineView(tabs_);
    auto* page = new SafePage(profile_, view);
    view->setPage(page);
    view->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
    view->settings()->setAttribute(QWebEngineSettings::PluginsEnabled, false);
    view->settings()->setAttribute(
        QWebEngineSettings::LocalContentCanAccessFileUrls,
        false
    );
    view->settings()->setAttribute(
        QWebEngineSettings::LocalContentCanAccessRemoteUrls,
        false
    );

    const int index = tabs_->addTab(view, QStringLiteral("New Tab"));
    tabs_->setCurrentIndex(index);

    connect(view, &QWebEngineView::titleChanged, this,
            [this, view](const QString& title) {
                update_tab_title(view, title);
            });
    connect(view, &QWebEngineView::urlChanged, this,
            [this, view](const QUrl& next_url) {
                if (view == current_view()) update_address(next_url);
            });
    connect(view, &QWebEngineView::loadStarted, this, [this] {
        statusBar()->showMessage(QStringLiteral("Loading…"));
    });
    connect(view, &QWebEngineView::loadFinished, this, [this](bool ok) {
        statusBar()->showMessage(
            ok ? QStringLiteral("Page loaded.")
               : QStringLiteral("Page could not be loaded."),
            5000
        );
    });

    view->setUrl(url.isEmpty() ? kHomeUrl : url);
    address_->setFocus();
    address_->selectAll();
    return view;
}

void BrowserWindow::navigate_from_address() {
    const AddressResolution result = resolve_address(address_->text());
    if (result.kind == AddressKind::Invalid) {
        statusBar()->showMessage(result.error, 6000);
        return;
    }
    if (auto* view = current_view()) {
        view->setUrl(result.url);
    } else {
        new_tab(result.url);
    }
}

void BrowserWindow::update_address(const QUrl& url) {
    if (address_ != nullptr) {
        address_->setText(url.toString(QUrl::FullyEncoded));
    }
}

void BrowserWindow::update_tab_title(QWebEngineView* view, const QString& title) {
    if (tabs_ == nullptr || view == nullptr) {
        return;
    }
    const int index = tabs_->indexOf(view);
    if (index >= 0) {
        const QString safe_title = title.trimmed().isEmpty()
            ? QStringLiteral("New Tab")
            : title.left(32);
        tabs_->setTabText(index, safe_title);
        if (view == current_view()) {
            setWindowTitle(QStringLiteral("%1 · Glassinecracks").arg(safe_title));
        }
    }
}

void BrowserWindow::close_tab(int index) {
    if (tabs_ == nullptr || index < 0 || index >= tabs_->count()) {
        return;
    }
    if (tabs_->count() == 1) {
        if (auto* view = current_view()) view->setUrl(kHomeUrl);
        return;
    }
    QWidget* page = tabs_->widget(index);
    tabs_->removeTab(index);
    page->deleteLater();
}

void BrowserWindow::add_bookmark() {
    auto* view = current_view();
    if (view == nullptr || !view->url().isValid()) {
        return;
    }

    QSettings settings;
    QStringList bookmarks = settings.value(QStringLiteral("bookmarks")).toStringList();
    const QString address = view->url().toString(QUrl::FullyEncoded);
    if (!bookmarks.contains(address)) {
        bookmarks.push_back(address);
        settings.setValue(QStringLiteral("bookmarks"), bookmarks);
        statusBar()->showMessage(QStringLiteral("Bookmark saved."), 4000);
    } else {
        statusBar()->showMessage(QStringLiteral("Bookmark already exists."), 4000);
    }
}

void BrowserWindow::show_bookmarks() {
    QMenu menu(this);
    QSettings settings;
    const QStringList bookmarks =
        settings.value(QStringLiteral("bookmarks")).toStringList();
    for (const QString& address : bookmarks) {
        const QUrl url(address);
        QAction* action = menu.addAction(url.host().isEmpty() ? address : url.host());
        connect(action, &QAction::triggered, this, [this, url] {
            if (auto* view = current_view()) view->setUrl(url);
            else new_tab(url);
        });
    }
    if (bookmarks.isEmpty()) {
        QAction* empty = menu.addAction(QStringLiteral("No bookmarks yet"));
        empty->setEnabled(false);
    }
    menu.exec(QCursor::pos());
}

void BrowserWindow::open_home() {
    if (auto* view = current_view()) {
        view->setUrl(kHomeUrl);
    } else {
        new_tab(kHomeUrl);
    }
}

} // namespace glassinecracks
