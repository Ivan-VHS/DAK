#include <QAction>
#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QCursor>
#include <QDateTime>
#include <QDir>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsDropShadowEffect>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QShortcut>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QWebEngineDownloadRequest>
#include <QWebEngineFullScreenRequest>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineView>

#include <functional>
#include <utility>

namespace {

constexpr auto kBrand = "#FFD700";
constexpr auto kPage = "#080808";
constexpr auto kSurface = "#121212";
constexpr auto kElevated = "#1B1B1B";
constexpr auto kBorder = "#353535";

bool isWebUrl(const QUrl &url)
{
    const QString scheme = url.scheme().toLower();
    return (scheme == QStringLiteral("http") || scheme == QStringLiteral("https"))
        && !url.host().isEmpty()
        && url.userInfo().isEmpty()
        && url.isValid();
}

QString youtubeVideoId(const QUrl &url)
{
    const QString host = url.host().toLower();
    if (host == QStringLiteral("youtu.be")) {
        const QString candidate = url.path().section(QLatin1Char('/'), 1, 1);
        return QRegularExpression(QStringLiteral("^[A-Za-z0-9_-]{11}$")).match(candidate).hasMatch()
            ? candidate : QString();
    }

    if (host != QStringLiteral("youtube.com")
        && !host.endsWith(QStringLiteral(".youtube.com"))
        && host != QStringLiteral("youtube-nocookie.com")) {
        return {};
    }

    const QUrlQuery query(url);
    QString candidate = query.queryItemValue(QStringLiteral("v"));
    if (candidate.isEmpty()) {
        const QStringList parts = url.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
        if (parts.size() >= 2 &&
            (parts.at(0) == QStringLiteral("shorts")
             || parts.at(0) == QStringLiteral("embed")
             || parts.at(0) == QStringLiteral("live"))) {
            candidate = parts.at(1);
        }
    }

    return QRegularExpression(QStringLiteral("^[A-Za-z0-9_-]{11}$")).match(candidate).hasMatch()
        ? candidate : QString();
}

bool isYoutubeWatchNavigation(const QUrl &url)
{
    const QString host = url.host().toLower();
    if (host == QStringLiteral("youtu.be"))
        return !youtubeVideoId(url).isEmpty();

    const bool youtubeHost = host == QStringLiteral("youtube.com")
        || host.endsWith(QStringLiteral(".youtube.com"));
    if (!youtubeHost)
        return false;

    const QString path = url.path();
    const bool watchPath = path == QStringLiteral("/watch")
        || path.startsWith(QStringLiteral("/shorts/"))
        || path.startsWith(QStringLiteral("/live/"));
    return watchPath && !youtubeVideoId(url).isEmpty();
}

QUrl youtubeSearchUrl(const QString &query)
{
    QUrl url(QStringLiteral("https://www.youtube.com/results"));
    QUrlQuery params;
    params.addQueryItem(QStringLiteral("search_query"), query.trimmed());
    url.setQuery(params);
    return url;
}

QUrl youtubeEmbedUrl(const QString &videoId)
{
    QUrl url(QStringLiteral("https://www.youtube-nocookie.com/embed/%1").arg(videoId));
    QUrlQuery params;
    params.addQueryItem(QStringLiteral("rel"), QStringLiteral("0"));
    params.addQueryItem(QStringLiteral("playsinline"), QStringLiteral("1"));
    url.setQuery(params);
    return url;
}

QWidget *createStartPage(
    QWidget *parent,
    bool tubeMode,
    std::function<void(const QString &)> searchAction,
    std::function<void(const QUrl &)> navigateAction)
{
    auto *page = new QWidget(parent);
    page->setObjectName(QStringLiteral("browserStartPage"));

    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(26, 24, 26, 28);
    outer->addStretch(1);

    auto *surface = new QFrame(page);
    surface->setObjectName(QStringLiteral("startGlass"));
    surface->setMaximumWidth(920);

    auto *surfaceLayout = new QVBoxLayout(surface);
    surfaceLayout->setContentsMargins(34, 34, 34, 30);
    surfaceLayout->setSpacing(14);

    auto *eyebrow = new QLabel(
        tubeMode ? QStringLiteral("MORA  /  TUBE")
                 : QStringLiteral("DAK  /  PRIVATE WEB"),
        surface);
    eyebrow->setObjectName(QStringLiteral("startEyebrow"));

    auto *title = new QLabel(
        tubeMode ? QStringLiteral("Смотри. Своё.")
                 : QStringLiteral("Интернет. В своём ритме."),
        surface);
    title->setObjectName(QStringLiteral("startTitle"));
    title->setWordWrap(true);

    auto *subtitle = new QLabel(
        tubeMode
            ? QStringLiteral("Видео, каналы и подборки — в отдельном рабочем пространстве.")
            : QStringLiteral("Открывай страницы, исследуй темы и сохраняй важное."),
        surface);
    subtitle->setObjectName(QStringLiteral("startCaption"));
    subtitle->setWordWrap(true);

    auto *searchRow = new QHBoxLayout();
    searchRow->setSpacing(10);
    auto *searchField = new QLineEdit(surface);
    searchField->setObjectName(QStringLiteral("startSearch"));
    searchField->setPlaceholderText(
        tubeMode ? QStringLiteral("Найти видео или канал…")
                 : QStringLiteral("Поиск DuckDuckGo или адрес сайта…"));
    searchField->setClearButtonEnabled(true);
    searchField->setMinimumHeight(52);

    auto *searchButton = new QPushButton(QStringLiteral("Найти  ↗"), surface);
    searchButton->setObjectName(QStringLiteral("startSearchButton"));
    searchButton->setMinimumHeight(52);
    searchRow->addWidget(searchField, 1);
    searchRow->addWidget(searchButton);

    const auto submitSearch = [searchField, searchAction] {
        const QString query = searchField->text().trimmed();
        if (!query.isEmpty() && searchAction)
            searchAction(query);
    };
    QObject::connect(searchButton, &QPushButton::clicked, page, submitSearch);
    QObject::connect(searchField, &QLineEdit::returnPressed, page, submitSearch);

    auto *quickTitle = new QLabel(
        tubeMode ? QStringLiteral("ВЫБЕРИ НАСТРОЕНИЕ")
                 : QStringLiteral("БЫСТРЫЙ ДОСТУП"),
        surface);
    quickTitle->setObjectName(QStringLiteral("startEyebrow"));

    auto *quickRow = new QHBoxLayout();
    quickRow->setSpacing(10);

    const auto addQuickButton = [surface, quickRow](const QString &label,
                                                     const QString &detail,
                                                     std::function<void()> action) {
        auto *button = new QPushButton(label + QStringLiteral("\n") + detail, surface);
        button->setObjectName(QStringLiteral("startQuick"));
        button->setMinimumHeight(76);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        QObject::connect(button, &QPushButton::clicked, surface, [action] {
            if (action)
                action();
        });
        quickRow->addWidget(button, 1);
    };

    if (tubeMode) {
        addQuickButton(QStringLiteral("Музыка"), QStringLiteral("Миксы и лайвы"),
            [searchAction] { if (searchAction) searchAction(QStringLiteral("music mix")); });
        addQuickButton(QStringLiteral("Технологии"), QStringLiteral("Идеи и системы"),
            [searchAction] { if (searchAction) searchAction(QStringLiteral("technology documentary")); });
        addQuickButton(QStringLiteral("Кино"), QStringLiteral("Разборы и визуал"),
            [searchAction] { if (searchAction) searchAction(QStringLiteral("cinema analysis")); });
    } else {
        addQuickButton(QStringLiteral("DuckDuckGo"), QStringLiteral("Частный поиск"),
            [navigateAction] { if (navigateAction) navigateAction(QUrl(QStringLiteral("https://duckduckgo.com/"))); });
        addQuickButton(QStringLiteral("YouTube"), QStringLiteral("Видео и каналы"),
            [navigateAction] { if (navigateAction) navigateAction(QUrl(QStringLiteral("https://www.youtube.com/"))); });
        addQuickButton(QStringLiteral("Wikipedia"), QStringLiteral("Знания и справка"),
            [navigateAction] { if (navigateAction) navigateAction(QUrl(QStringLiteral("https://www.wikipedia.org/"))); });
    }

    auto *note = new QLabel(
        tubeMode
            ? QStringLiteral("Официальный YouTube Player. Реклама, вход и ограничения сервиса сохраняются.")
            : QStringLiteral("По умолчанию используется DuckDuckGo. Приватные вкладки не сохраняют историю и cookies на диск."),
        surface);
    note->setObjectName(QStringLiteral("startCaption"));
    note->setWordWrap(true);

    surfaceLayout->addWidget(eyebrow);
    surfaceLayout->addWidget(title);
    surfaceLayout->addWidget(subtitle);
    surfaceLayout->addSpacing(12);
    surfaceLayout->addLayout(searchRow);
    surfaceLayout->addSpacing(10);
    surfaceLayout->addWidget(quickTitle);
    surfaceLayout->addLayout(quickRow);
    surfaceLayout->addSpacing(4);
    surfaceLayout->addWidget(note);

    auto *shadow = new QGraphicsDropShadowEffect(surface);
    shadow->setBlurRadius(48.0);
    shadow->setOffset(0.0, 18.0);
    shadow->setColor(QColor(0, 0, 0, 190));
    surface->setGraphicsEffect(shadow);

    outer->addWidget(surface, 0, Qt::AlignHCenter);
    outer->addStretch(1);
    return page;
}

class BrowserWindow;

class BrowserPage final : public QWebEnginePage
{
public:
    using PopupHandler = std::function<QWebEnginePage *(WebWindowType)>;
    using VideoHandler = std::function<void(const QUrl &)>;

    BrowserPage(QWebEngineProfile *profile, QObject *parent)
        : QWebEnginePage(profile, parent)
    {
    }

    void setPopupHandler(PopupHandler handler) { popupHandler_ = std::move(handler); }
    void setVideoHandler(VideoHandler handler) { videoHandler_ = std::move(handler); }
    void setTubeMode(bool enabled) { tubeMode_ = enabled; }

protected:
    QWebEnginePage *createWindow(WebWindowType type) override
    {
        return popupHandler_ ? popupHandler_(type) : nullptr;
    }

    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override
    {
        if (isMainFrame && tubeMode_ && videoHandler_ && isYoutubeWatchNavigation(url)) {
            const auto handler = videoHandler_;
            QTimer::singleShot(0, this, [handler, url] { handler(url); });
            return false;
        }

        if (url.scheme() == QStringLiteral("about") && url.toString() == QStringLiteral("about:blank"))
            return true;

        if (!isWebUrl(url))
            return false;

        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    PopupHandler popupHandler_;
    VideoHandler videoHandler_;
    bool tubeMode_ = false;
};

class BrowserTab final : public QWidget
{
public:
    BrowserTab(BrowserWindow *owner, QWebEngineProfile *persistentProfile, bool privateMode, bool tubeMode);

    QWebEngineView *view() const { return view_; }
    BrowserPage *page() const { return page_; }
    bool isPrivate() const { return privateMode_; }
    bool isTube() const { return tubeMode_; }
    bool isStartPage() const { return startPage_; }
    void markNavigated() { startPage_ = false; }
    QString currentVideoId() const { return currentVideoId_; }

    void showStartPage()
    {
        startPage_ = true;
        content_->setCurrentWidget(startPageWidget_);
    }

    void navigate(const QUrl &url)
    {
        startPage_ = false;
        content_->setCurrentWidget(view_);
        const QString videoId = tubeMode_ ? youtubeVideoId(url) : QString();
        if (!videoId.isEmpty()) {
            playVideo(videoId);
            return;
        }
        view_->load(url);
    }

    void searchTube(const QString &query)
    {
        if (query.trimmed().isEmpty())
            return;
        startPage_ = false;
        content_->setCurrentWidget(view_);
        view_->load(youtubeSearchUrl(query));
    }

    void playVideo(const QUrl &url)
    {
        const QString id = youtubeVideoId(url);
        if (!id.isEmpty())
            playVideo(id);
        else {
            content_->setCurrentWidget(view_);
            view_->load(url);
        }
    }

    void playVideo(const QString &videoId)
    {
        if (videoId.isEmpty())
            return;
        content_->setCurrentWidget(view_);
        currentVideoId_ = videoId;
        if (nowPlaying_)
            nowPlaying_->setText(QStringLiteral("ВИДЕО · %1").arg(videoId));
        if (saveVideo_)
            saveVideo_->setEnabled(true);
        view_->load(youtubeEmbedUrl(videoId));
    }

    void refreshWatchLater(const QStringList &ids)
    {
        if (!watchLater_)
            return;
        watchLater_->clear();
        for (const QString &id : ids) {
            auto *item = new QListWidgetItem(QStringLiteral("▶   %1").arg(id), watchLater_);
            item->setData(Qt::UserRole, id);
        }
    }

private:
    BrowserWindow *owner_ = nullptr;
    QStackedWidget *content_ = nullptr;
    QWidget *startPageWidget_ = nullptr;
    QWebEngineView *view_ = nullptr;
    BrowserPage *page_ = nullptr;
    QWebEngineProfile *privateProfile_ = nullptr;
    QLineEdit *tubeSearch_ = nullptr;
    QLabel *nowPlaying_ = nullptr;
    QPushButton *saveVideo_ = nullptr;
    QListWidget *watchLater_ = nullptr;
    QString currentVideoId_;
    bool privateMode_ = false;
    bool tubeMode_ = false;
    bool startPage_ = false;
};

class BrowserWindow final : public QMainWindow
{
public:
    explicit BrowserWindow(const QUrl &initialUrl = QUrl(), QWidget *parent = nullptr)
        : QMainWindow(parent)
    {
        setWindowTitle(QStringLiteral("Mora Browser"));
        setMinimumSize(900, 600);
        resize(1440, 900);
        setStyleSheet(QStringLiteral(
            "QMainWindow,QWidget{background:%1;color:#fff;font-family:'Segoe UI';}"
            "QFrame#browserToolbar{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 rgba(48,48,48,238),stop:1 rgba(18,18,18,226));"
            "border:1px solid rgba(255,255,255,42);border-radius:18px;}"
            "QToolButton,QPushButton{min-height:38px;padding:0 12px;border:1px solid rgba(255,255,255,34);"
            "border-radius:11px;background:rgba(42,42,42,205);color:#eee;font-weight:600;}"
            "QToolButton:hover,QPushButton:hover{border-color:%4;color:%4;background:rgba(68,58,20,220);}"
            "QToolButton:pressed,QPushButton:pressed{background:#302700;}"
            "QLineEdit{min-height:38px;padding:0 14px;border:1px solid rgba(255,255,255,42);border-radius:12px;"
            "background:rgba(16,16,16,218);color:#fff;selection-background-color:%4;}"
            "QLineEdit:focus{border:1px solid %4;background:rgba(12,12,12,242);}"
            "QTabWidget::pane{border:0;background:%1;}"
            "QTabBar::tab{min-height:34px;padding:0 16px;margin:4px 3px 0 3px;"
            "border:1px solid rgba(255,255,255,34);border-bottom:0;border-top-left-radius:12px;"
            "border-top-right-radius:12px;background:rgba(20,20,20,210);color:#aaa;}"
            "QTabBar::tab:selected{background:rgba(55,45,12,235);color:#fff;border-color:%4;}"
            "QStatusBar{background:rgba(12,12,12,232);color:#aaa;border-top:1px solid rgba(255,255,255,28);}"
            "QProgressBar{height:3px;border:0;background:#222;}"
            "QProgressBar::chunk{background:%4;}"
            "QListWidget{background:rgba(16,16,16,232);border:1px solid rgba(255,255,255,42);border-radius:14px;}"
            "QListWidget::item{padding:9px;border-bottom:1px solid #242424;}"
            "QListWidget::item:selected{background:#302700;color:#fff;}"
            "QWidget#browserStartPage{background:qradialgradient(cx:0.52,cy:0.26,radius:0.92,stop:0 #24200f,stop:0.42 #101010,stop:1 #070707);}"
            "QFrame#startGlass{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 rgba(48,48,48,230),stop:0.52 rgba(25,25,25,238),stop:1 rgba(12,12,12,246));"
            "border:1px solid rgba(255,255,255,58);border-radius:28px;}"
            "QLabel#startEyebrow{color:%4;font-size:10px;font-weight:800;letter-spacing:2px;background:transparent;}"
            "QLabel#startTitle{font-size:46px;font-weight:800;letter-spacing:-1px;background:transparent;}"
            "QLabel#startCaption{color:rgba(255,255,255,168);font-size:13px;background:transparent;}"
            "QLineEdit#startSearch{min-height:50px;padding:0 16px;border:1px solid rgba(255,255,255,78);"
            "border-radius:15px;background:rgba(5,5,5,168);font-size:15px;}"
            "QPushButton#startSearchButton{min-height:50px;padding:0 22px;border:0;border-radius:15px;"
            "background:%4;color:#090909;font-weight:800;}"
            "QPushButton#startQuick{min-height:76px;padding:12px 16px;text-align:left;white-space:pre-wrap;"
            "border:1px solid rgba(255,255,255,48);border-radius:17px;background:rgba(255,255,255,14);color:#fff;}"
            "QPushButton#startQuick:hover{border-color:%4;background:rgba(255,215,0,28);}"
        ).arg(kPage, kBorder, kElevated, kBrand));

        buildInterface();
        buildProfile();
        createTab(initialUrl, false, false);
        statusBar()->showMessage(QStringLiteral("MORA WEB  ·  Защищённая навигация  ·  Данные профиля хранятся локально"));
    }

private:
    QWebEngineProfile *profile_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QLineEdit *address_ = nullptr;
    QLineEdit *findInput_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QStringList downloads_;
    QMenu *bookmarkMenu_ = nullptr;

    void buildProfile()
    {
        const QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/MoraBrowser");
        QDir().mkpath(dataRoot + QStringLiteral("/profile"));
        QDir().mkpath(dataRoot + QStringLiteral("/cache"));

        // The persistent profile is a user-mode browser profile, not an OS service.
        profile_ = new QWebEngineProfile(QStringLiteral("mora-browser"), centralWidget());
        profile_->setPersistentStoragePath(dataRoot + QStringLiteral("/profile"));
        profile_->setCachePath(dataRoot + QStringLiteral("/cache"));
        profile_->setPersistentCookiesPolicy(QWebEngineProfile::ForcePersistentCookies);
        profile_->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
        profile_->setHttpCacheMaximumSize(256 * 1024 * 1024);
        connect(profile_, &QWebEngineProfile::downloadRequested,
                this, [this](QWebEngineDownloadRequest *request) { handleDownload(request); });
    }

    void buildInterface()
    {
        auto *central = new QWidget(this);
        auto *root = new QVBoxLayout(central);
        root->setContentsMargins(12, 10, 12, 8);
        root->setSpacing(8);

        auto *toolbarSurface = new QFrame(central);
        toolbarSurface->setObjectName(QStringLiteral("browserToolbar"));
        auto *toolbar = new QHBoxLayout(toolbarSurface);
        toolbar->setContentsMargins(10, 8, 10, 8);
        toolbar->setSpacing(6);
        auto *back = makeButton(QStringLiteral("‹"), QStringLiteral("Назад"));
        auto *forward = makeButton(QStringLiteral("›"), QStringLiteral("Вперёд"));
        auto *reload = makeButton(QStringLiteral("↻"), QStringLiteral("Обновить"));
        auto *home = makeButton(QStringLiteral("⌂"), QStringLiteral("Домой"));
        auto *tube = makeButton(QStringLiteral("▶  Tube"), QStringLiteral("Открыть режим Tube"));
        auto *privateTab = makeButton(QStringLiteral("◌"), QStringLiteral("Приватная вкладка"));
        auto *bookmark = makeButton(QStringLiteral("☆"), QStringLiteral("Добавить закладку"));
        auto *history = makeButton(QStringLiteral("◷"), QStringLiteral("История"));
        auto *downloads = makeButton(QStringLiteral("↓"), QStringLiteral("Загрузки"));
        auto *find = makeButton(QStringLiteral("⌕"), QStringLiteral("Найти на странице"));

        address_ = new QLineEdit(central);
        address_->setPlaceholderText(QStringLiteral("Введите адрес или поисковый запрос"));
        address_->setClearButtonEnabled(true);
        address_->setMinimumWidth(260);
        address_->setToolTip(QStringLiteral("Ctrl+L · Адрес или поиск"));
        toolbar->addWidget(back);
        toolbar->addWidget(forward);
        toolbar->addWidget(reload);
        toolbar->addWidget(home);
        toolbar->addWidget(address_, 1);
        bookmark->setPopupMode(QToolButton::MenuButtonPopup);
        bookmarkMenu_ = new QMenu(bookmark);
        bookmark->setMenu(bookmarkMenu_);
        connect(bookmarkMenu_, &QMenu::aboutToShow, this, [this] {
            bookmarkMenu_->clear();
            QSettings settings;
            const QVariantList entries = settings.value(QStringLiteral("browser/bookmarks")).toList();
            if (entries.isEmpty()) {
                QAction *empty = bookmarkMenu_->addAction(QStringLiteral("Закладок пока нет"));
                empty->setEnabled(false);
                return;
            }
            for (const QVariant &value : entries) {
                const QVariantMap entry = value.toMap();
                const QUrl url(entry.value(QStringLiteral("url")).toString());
                if (!isWebUrl(url)) continue;
                const QString label = entry.value(QStringLiteral("title")).toString();
                QAction *action = bookmarkMenu_->addAction(label.isEmpty() ? url.host() : label);
                connect(action, &QAction::triggered, this, [this, url] {
                    createTab(url, false, false);
                });
            }
        });
        toolbar->addWidget(bookmark);
        toolbar->addWidget(tube);
        toolbar->addWidget(privateTab);
        toolbar->addWidget(history);
        toolbar->addWidget(downloads);
        toolbar->addWidget(find);
        auto *toolbarShadow = new QGraphicsDropShadowEffect(toolbarSurface);
        toolbarShadow->setBlurRadius(30.0);
        toolbarShadow->setOffset(0.0, 8.0);
        toolbarShadow->setColor(QColor(0, 0, 0, 150));
        toolbarSurface->setGraphicsEffect(toolbarShadow);
        root->addWidget(toolbarSurface);

        auto *findRow = new QWidget(central);
        auto *findLayout = new QHBoxLayout(findRow);
        findLayout->setContentsMargins(0, 0, 0, 0);
        findInput_ = new QLineEdit(findRow);
        findInput_->setPlaceholderText(QStringLiteral("Найти на странице…"));
        auto *findClose = makeButton(QStringLiteral("×"), QStringLiteral("Закрыть поиск"));
        auto *findNext = makeButton(QStringLiteral("Найти →"), QStringLiteral("Следующее совпадение"));
        findLayout->addWidget(findInput_, 1);
        findLayout->addWidget(findNext);
        findLayout->addWidget(findClose);
        findRow->setVisible(false);
        root->addWidget(findRow);

        tabs_ = new QTabWidget(central);
        tabs_->setDocumentMode(true);
        tabs_->setMovable(true);
        tabs_->setTabsClosable(true);
        root->addWidget(tabs_, 1);
        setCentralWidget(central);

        progress_ = new QProgressBar(this);
        progress_->setRange(0, 100);
        progress_->setTextVisible(false);
        progress_->setMaximumHeight(4);
        progress_->setVisible(false);
        statusBar()->addPermanentWidget(progress_, 1);

        connect(back, &QToolButton::clicked, this, [this] {
            if (auto *tab = currentTab()) tab->view()->back();
        });
        connect(forward, &QToolButton::clicked, this, [this] {
            if (auto *tab = currentTab()) tab->view()->forward();
        });
        connect(reload, &QToolButton::clicked, this, [this] {
            if (auto *tab = currentTab()) tab->view()->reload();
        });
        connect(home, &QToolButton::clicked, this, [this] {
            if (auto *tab = currentTab()) tab->showStartPage();
        });
        connect(tube, &QToolButton::clicked, this, [this] { createTab(QUrl(), false, true); });
        connect(privateTab, &QToolButton::clicked, this, [this] { createTab(QUrl(), true, false); });
        connect(bookmark, &QToolButton::clicked, this, [this] { addBookmark(); });
        connect(history, &QToolButton::clicked, this, [this] { showHistory(); });
        connect(downloads, &QToolButton::clicked, this, [this] { showDownloads(); });
        connect(find, &QToolButton::clicked, this, [findRow, findInput] {
            findRow->setVisible(!findRow->isVisible());
            if (findRow->isVisible()) findInput->setFocus();
        });
        connect(findClose, &QToolButton::clicked, this, [findRow] { findRow->hide(); });
        connect(findNext, &QToolButton::clicked, this, [this] { findInPage(); });
        connect(findInput_, &QLineEdit::returnPressed, this, [this] { findInPage(); });
        connect(address_, &QLineEdit::returnPressed, this, [this] { navigateAddress(); });

        connect(tabs_, &QTabWidget::currentChanged, this, [this](int) { syncCurrentTab(); });
        connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) { closeTab(index); });

        auto shortcut = [this](const QKeySequence &key, std::function<void()> action) {
            auto *item = new QShortcut(key, this);
            connect(item, &QShortcut::activated, this, [action] { action(); });
        };
        shortcut(QKeySequence(QStringLiteral("Ctrl+L")), [this] { address_->setFocus(); address_->selectAll(); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+T")), [this] { createTab(QUrl(), false, false); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+Shift+N")), [this] { createTab(QUrl(), true, false); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+W")), [this] { closeTab(tabs_->currentIndex()); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+D")), [this] { addBookmark(); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+H")), [this] { showHistory(); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+J")), [this] { showDownloads(); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+F")), [findRow, findInput] { findRow->show(); findInput->setFocus(); });
        shortcut(QKeySequence(QStringLiteral("Alt+Left")), [this] { if (auto *tab = currentTab()) tab->view()->back(); });
        shortcut(QKeySequence(QStringLiteral("Alt+Right")), [this] { if (auto *tab = currentTab()) tab->view()->forward(); });
        shortcut(QKeySequence(QStringLiteral("Ctrl++")), [this] { changeZoom(0.1); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+-")), [this] { changeZoom(-0.1); });
        shortcut(QKeySequence(QStringLiteral("Ctrl+0")), [this] { if (auto *tab = currentTab()) tab->view()->setZoomFactor(1.0); });
    }

    static QToolButton *makeButton(const QString &text, const QString &tooltip)
    {
        auto *button = new QToolButton();
        button->setText(text);
        button->setToolTip(tooltip);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumWidth(text.size() > 2 ? 70 : 40);
        return button;
    }

    BrowserTab *currentTab() const
    {
        return dynamic_cast<BrowserTab *>(tabs_->currentWidget());
    }

    BrowserTab *createTab(const QUrl &url, bool privateMode, bool tubeMode)
    {
        auto *tab = new BrowserTab(this, profile_, privateMode, tubeMode);
        auto *page = tab->page();

        page->setPopupHandler([this, privateMode, tubeMode](QWebEnginePage::WebWindowType) {
            BrowserTab *popup = createTab(QUrl(), privateMode, tubeMode);
            return popup ? popup->page() : nullptr;
        });
        page->setVideoHandler([tab](const QUrl &videoUrl) { tab->playVideo(videoUrl); });

        connect(tab->view(), &QWebEngineView::titleChanged, this, [this, tab](const QString &title) {
            const int index = tabs_->indexOf(tab);
            if (index >= 0) {
                const QString tabTitle = title.isEmpty()
                    ? (tab->isTube() ? QStringLiteral("Tube") : QStringLiteral("Новая вкладка"))
                    : title.left(36);
                tabs_->setTabText(index, (tab->isPrivate() ? QStringLiteral("◌ ") : QString()) + tabTitle);
            }
            if (currentTab() == tab) setWindowTitle((title.isEmpty() ? QStringLiteral("Mora Browser") : title)
                + QStringLiteral(" · Mora Browser"));
        });
        connect(tab->view(), &QWebEngineView::urlChanged, this, [this, tab](const QUrl &changed) {
            if (!changed.host().endsWith(QStringLiteral(".duck.local")))
                tab->markNavigated();
            if (currentTab() == tab) {
                address_->setText(tab->isStartPage() ? QString() : changed.toDisplayString());
                address_->setCursorPosition(0);
            }
        });
        connect(tab->view(), &QWebEngineView::loadProgress, this, [this, tab](int value) {
            if (currentTab() == tab) {
                progress_->setValue(value);
                progress_->setVisible(value < 100);
            }
        });
        connect(tab->view(), &QWebEngineView::loadFinished, this, [this, tab](bool ok) {
            if (currentTab() == tab) {
                progress_->setVisible(false);
                if (!ok) statusBar()->showMessage(QStringLiteral("Страница не загрузилась. Проверьте сеть или адрес."), 5000);
                else statusBar()->showMessage(tab->isPrivate()
                    ? QStringLiteral("Приватная вкладка · история и cookies не сохраняются на диск")
                    : QStringLiteral("Готово · Mora Browser"), 3500);
            }
            if (ok && !tab->isPrivate() && !tab->isStartPage())
                recordHistory(tab);
        });

        if (privateMode) {
            connect(tab->page()->profile(), &QWebEngineProfile::downloadRequested,
                    this, [this](QWebEngineDownloadRequest *request) { handleDownload(request); });
        }

        const int index = tabs_->addTab(tab, tubeMode ? QStringLiteral("Tube") :
            (privateMode ? QStringLiteral("Приватная") : QStringLiteral("Новая вкладка")));
        tabs_->setCurrentIndex(index);
        if (url.isEmpty())
            tab->showStartPage();
        else
            tab->navigate(url);
        syncCurrentTab();
        return tab;
    }

    void closeTab(int index)
    {
        if (index < 0 || index >= tabs_->count())
            return;
        QWidget *widget = tabs_->widget(index);
        tabs_->removeTab(index);
        widget->deleteLater();
        if (tabs_->count() == 0)
            createTab(QUrl(), false, false);
    }

    void syncCurrentTab()
    {
        BrowserTab *tab = currentTab();
        if (!tab)
            return;
        address_->setText(tab->isStartPage() ? QString() : tab->view()->url().toDisplayString());
        setWindowTitle(tab->isTube() ? QStringLiteral("Tube · Mora Browser")
            : QStringLiteral("Mora Browser"));
        tab->view()->setFocus(Qt::OtherFocusReason);
    }

    void navigateAddress()
    {
        const QString input = address_->text().trimmed();
        if (input.isEmpty())
            return;

        QUrl url(input);
        if (url.scheme().isEmpty()) {
            const bool looksLikeHost = !input.contains(QRegularExpression(QStringLiteral("\\s")))
                && (input.contains(QLatin1Char('.')) || input.startsWith(QStringLiteral("localhost"))
                    || input.startsWith(QLatin1Char('[')));
            if (looksLikeHost)
                url = QUrl(QStringLiteral("https://") + input);
            else
                url = QUrl(QStringLiteral("https://duckduckgo.com/?q=")
                    + QString::fromLatin1(QUrl::toPercentEncoding(input)));
        }

        if (!isWebUrl(url)) {
            statusBar()->showMessage(QStringLiteral("Разрешены только обычные HTTP и HTTPS адреса."), 5000);
            return;
        }

        if (auto *tab = currentTab()) {
            tab->navigate(url);
            tab->setFocus();
        }
    }

    void addBookmark()
    {
        auto *tab = currentTab();
        if (!tab || tab->isStartPage() || !isWebUrl(tab->view()->url()))
            return;

        QSettings settings;
        QVariantList bookmarks = settings.value(QStringLiteral("browser/bookmarks")).toList();
        const QString url = tab->view()->url().toString();
        for (const QVariant &value : bookmarks) {
            if (value.toMap().value(QStringLiteral("url")).toString() == url) {
                statusBar()->showMessage(QStringLiteral("Эта страница уже в закладках."), 3000);
                return;
            }
        }
        QVariantMap entry;
        entry.insert(QStringLiteral("title"), tab->view()->title().left(160));
        entry.insert(QStringLiteral("url"), url);
        bookmarks.prepend(entry);
        while (bookmarks.size() > 200) bookmarks.removeLast();
        settings.setValue(QStringLiteral("browser/bookmarks"), bookmarks);
        statusBar()->showMessage(QStringLiteral("Закладка сохранена локально."), 3000);
    }

    void showBookmarkMenu()
    {
        QMenu menu(this);
        QAction *add = menu.addAction(QStringLiteral("☆  Добавить текущую страницу"));
        connect(add, &QAction::triggered, this, [this] { addBookmark(); });
        menu.addSeparator();
        QSettings settings;
        const QVariantList bookmarks = settings.value(QStringLiteral("browser/bookmarks")).toList();
        for (const QVariant &value : bookmarks) {
            const QVariantMap item = value.toMap();
            const QString title = item.value(QStringLiteral("title")).toString();
            const QUrl url(item.value(QStringLiteral("url")).toString());
            if (!isWebUrl(url)) continue;
            QAction *action = menu.addAction(title.isEmpty() ? url.host() : title);
            connect(action, &QAction::triggered, this, [this, url] { createTab(url, false, false); });
        }
        menu.exec(QCursor::pos());
    }

    void recordHistory(BrowserTab *tab)
    {
        if (!tab || tab->isPrivate() || !isWebUrl(tab->view()->url()))
            return;
        const QUrl url = tab->view()->url();
        if (url.host().endsWith(QStringLiteral(".duck.local")))
            return;

        QSettings settings;
        QVariantList history = settings.value(QStringLiteral("browser/history")).toList();
        const QString value = url.toString();
        if (!history.isEmpty() && history.first().toMap().value(QStringLiteral("url")).toString() == value)
            return;
        QVariantMap entry;
        entry.insert(QStringLiteral("title"), tab->view()->title().left(160));
        entry.insert(QStringLiteral("url"), value);
        entry.insert(QStringLiteral("visited"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        history.prepend(entry);
        while (history.size() > 500) history.removeLast();
        settings.setValue(QStringLiteral("browser/history"), history);
    }

    void showHistory()
    {
        QSettings settings;
        const QVariantList history = settings.value(QStringLiteral("browser/history")).toList();
        showEntryDialog(QStringLiteral("История посещений"), history, QStringLiteral("История хранится локально. Приватные вкладки в неё не попадают."));
    }

    void showEntryDialog(const QString &title, const QVariantList &entries, const QString &note)
    {
        QDialog dialog(this);
        dialog.setWindowTitle(title);
        dialog.resize(680, 520);
        auto *layout = new QVBoxLayout(&dialog);
        auto *list = new QListWidget(&dialog);
        for (const QVariant &value : entries) {
            const QVariantMap entry = value.toMap();
            const QString url = entry.value(QStringLiteral("url")).toString();
            if (!isWebUrl(QUrl(url))) continue;
            const QString label = entry.value(QStringLiteral("title")).toString().isEmpty()
                ? url : entry.value(QStringLiteral("title")).toString();
            auto *item = new QListWidgetItem(label + QStringLiteral("\n") + url, list);
            item->setData(Qt::UserRole, url);
        }
        auto *hint = new QLabel(note, &dialog);
        hint->setWordWrap(true);
        hint->setStyleSheet(QStringLiteral("color:#aaa;padding:6px;"));
        auto *close = new QPushButton(QStringLiteral("Закрыть"), &dialog);
        layout->addWidget(list, 1);
        layout->addWidget(hint);
        layout->addWidget(close, 0, Qt::AlignRight);
        connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
        connect(list, &QListWidget::itemDoubleClicked, &dialog, [this, &dialog](QListWidgetItem *item) {
            const QUrl url(item->data(Qt::UserRole).toString());
            if (isWebUrl(url)) createTab(url, false, false);
            dialog.accept();
        });
        dialog.exec();
    }

    void showDownloads()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Загрузки"));
        dialog.resize(680, 480);
        auto *layout = new QVBoxLayout(&dialog);
        auto *list = new QListWidget(&dialog);
        for (const QString &path : downloads_) {
            const QFileInfo info(path);
            const QString state = info.isFile() ? QStringLiteral("Сохранено") : QStringLiteral("Файл ещё не завершён");
            auto *item = new QListWidgetItem(
                QStringLiteral("%1  ·  %2\\n%3").arg(state, info.fileName(), info.absoluteFilePath()), list);
            item->setData(Qt::UserRole, path);
        }
        auto *hint = new QLabel(QStringLiteral("Загрузки создаются только после выбора пути сохранения. Список относится к текущему сеансу браузера."), &dialog);
        hint->setWordWrap(true);
        hint->setStyleSheet(QStringLiteral("color:#aaa;padding:6px;"));
        auto *actions = new QHBoxLayout();
        auto *clear = new QPushButton(QStringLiteral("Очистить список"), &dialog);
        auto *close = new QPushButton(QStringLiteral("Закрыть"), &dialog);
        actions->addWidget(clear);
        actions->addStretch(1);
        actions->addWidget(close);
        layout->addWidget(list, 1);
        layout->addWidget(hint);
        layout->addLayout(actions);
        connect(clear, &QPushButton::clicked, &dialog, [this, list] {
            downloads_.clear();
            list->clear();
        });
        connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }

    void handleDownload(QWebEngineDownloadRequest *request)
    {
        if (!request)
            return;
        const QString suggested = QFileInfo(request->downloadFileName()).fileName();
        const QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
        const QString target = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить загрузку"),
            QDir(folder).filePath(suggested.isEmpty() ? QStringLiteral("download") : suggested));
        if (target.isEmpty()) {
            request->cancel();
            return;
        }

        const QFileInfo destination(target);
        request->setDownloadDirectory(destination.absolutePath());
        request->setDownloadFileName(destination.fileName());
        downloads_.prepend(target);
        if (downloads_.size() > 100) downloads_.removeLast();
        connect(request, &QWebEngineDownloadRequest::stateChanged, this, [this, request](QWebEngineDownloadRequest::DownloadState state) {
            if (state == QWebEngineDownloadRequest::DownloadCompleted) {
                statusBar()->showMessage(QStringLiteral("Загрузка завершена: %1").arg(request->downloadFileName()), 6000);
            } else if (state == QWebEngineDownloadRequest::DownloadInterrupted) {
                statusBar()->showMessage(QStringLiteral("Загрузка прервана: %1").arg(request->interruptReasonString()), 6000);
            }
        });
        request->accept();
        statusBar()->showMessage(QStringLiteral("Загрузка началась: %1").arg(destination.fileName()), 4000);
    }

    void findInPage()
    {
        auto *tab = currentTab();
        if (!tab || !findInput_)
            return;
        tab->view()->findText(findInput_->text());
    }

    void changeZoom(double delta)
    {
        if (auto *tab = currentTab()) {
            const double next = qBound(0.5, tab->view()->zoomFactor() + delta, 2.0);
            tab->view()->setZoomFactor(next);
            statusBar()->showMessage(QStringLiteral("Масштаб страницы: %1%").arg(qRound(next * 100)), 2500);
        }
    }

public:
    void searchTube(BrowserTab *tab, const QString &query)
    {
        if (tab)
            tab->searchTube(query);
    }

    void searchWeb(BrowserTab *tab, const QString &query)
    {
        if (!tab || query.trimmed().isEmpty())
            return;
        QUrl url(QStringLiteral("https://duckduckgo.com/"));
        QUrlQuery parameters;
        parameters.addQueryItem(QStringLiteral("q"), query.trimmed());
        url.setQuery(parameters);
        tab->navigate(url);
    }

    void navigateTab(BrowserTab *tab, const QUrl &url)
    {
        if (tab && isWebUrl(url))
            tab->navigate(url);
    }

    void saveWatchLater(const QString &videoId)
    {
        if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9_-]{11}$")).match(videoId).hasMatch())
            return;
        QSettings settings;
        QStringList ids = settings.value(QStringLiteral("browser/tube/watch-later")).toStringList();
        ids.removeAll(videoId);
        ids.prepend(videoId);
        while (ids.size() > 100) ids.removeLast();
        settings.setValue(QStringLiteral("browser/tube/watch-later"), ids);
        for (int i = 0; i < tabs_->count(); ++i) {
            if (auto *tab = dynamic_cast<BrowserTab *>(tabs_->widget(i)))
                tab->refreshWatchLater(ids);
        }
        statusBar()->showMessage(QStringLiteral("Видео добавлено в локальный список «Смотреть позже»."), 3500);
    }

    QStringList watchLater() const
    {
        QSettings settings;
        return settings.value(QStringLiteral("browser/tube/watch-later")).toStringList();
    }
};

BrowserTab::BrowserTab(BrowserWindow *owner, QWebEngineProfile *persistentProfile,
                       bool privateMode, bool tubeMode)
    : QWidget(owner), owner_(owner), privateMode_(privateMode), tubeMode_(tubeMode)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    if (tubeMode_) {
        auto *tubeBar = new QFrame(this);
        tubeBar->setStyleSheet(QStringLiteral("QFrame{background:#111;border-bottom:1px solid %1;}").arg(kBorder));
        auto *tubeLayout = new QHBoxLayout(tubeBar);
        tubeLayout->setContentsMargins(14, 10, 14, 10);
        auto *brand = new QLabel(QStringLiteral("<b style='color:#ffd700'>▶ TUBE</b><span style='color:#888'>  /  MORA</span>"), tubeBar);
        brand->setTextFormat(Qt::RichText);
        tubeSearch_ = new QLineEdit(tubeBar);
        tubeSearch_->setPlaceholderText(QStringLiteral("Искать видео и каналы…"));
        tubeSearch_->setMinimumWidth(220);
        auto *search = new QPushButton(QStringLiteral("Найти"), tubeBar);
        auto *official = new QPushButton(QStringLiteral("YouTube ↗"), tubeBar);
        tubeLayout->addWidget(brand);
        tubeLayout->addSpacing(20);
        tubeLayout->addWidget(tubeSearch_, 1);
        tubeLayout->addWidget(search);
        tubeLayout->addWidget(official);
        root->addWidget(tubeBar);

        connect(search, &QPushButton::clicked, this, [this] {
            owner_->searchTube(this, tubeSearch_->text());
        });
        connect(tubeSearch_, &QLineEdit::returnPressed, this, [this] {
            owner_->searchTube(this, tubeSearch_->text());
        });
        connect(official, &QPushButton::clicked, this, [this] {
            view_->load(QUrl(QStringLiteral("https://www.youtube.com/")));
        });
    }

    auto *body = new QHBoxLayout();
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);

    content_ = new QStackedWidget(this);
    startPageWidget_ = createStartPage(
        content_,
        tubeMode_,
        [this](const QString &query) {
            if (tubeMode_)
                owner_->searchTube(this, query);
            else
                owner_->searchWeb(this, query);
        },
        [this](const QUrl &url) {
            owner_->navigateTab(this, url);
        });
    view_ = new QWebEngineView(this);
    content_->addWidget(startPageWidget_);
    content_->addWidget(view_);
    content_->setCurrentWidget(startPageWidget_);
    body->addWidget(content_, 1);

    if (tubeMode_) {
        auto *rail = new QFrame(this);
        rail->setFixedWidth(235);
        rail->setStyleSheet(QStringLiteral("QFrame{background:#101010;border-left:1px solid %1;}").arg(kBorder));
        auto *railLayout = new QVBoxLayout(rail);
        railLayout->setContentsMargins(14, 18, 14, 14);
        auto *kicker = new QLabel(QStringLiteral("ВАША ПОДБОРКА"), rail);
        kicker->setStyleSheet(QStringLiteral("color:#ffd700;font-size:10px;font-weight:800;letter-spacing:1px;"));
        auto *title = new QLabel(QStringLiteral("Смотреть позже"), rail);
        title->setStyleSheet(QStringLiteral("font-size:17px;font-weight:700;"));
        nowPlaying_ = new QLabel(QStringLiteral("ВЫБЕРИТЕ ВИДЕО"), rail);
        nowPlaying_->setWordWrap(true);
        nowPlaying_->setStyleSheet(QStringLiteral("color:#aaa;font-size:11px;"));
        saveVideo_ = new QPushButton(QStringLiteral("＋  Сохранить видео"), rail);
        saveVideo_->setEnabled(false);
        saveVideo_->setStyleSheet(QStringLiteral("QPushButton{background:#ffd700;color:#080808;border:0;border-radius:10px;min-height:40px;font-weight:800;}"));
        watchLater_ = new QListWidget(rail);
        watchLater_->setMinimumHeight(180);
        railLayout->addWidget(kicker);
        railLayout->addWidget(title);
        railLayout->addWidget(nowPlaying_);
        railLayout->addWidget(saveVideo_);
        railLayout->addSpacing(12);
        railLayout->addWidget(watchLater_, 1);
        auto *note = new QLabel(QStringLiteral("Официальный YouTube Player · без обхода рекламы и ограничений платформы."), rail);
        note->setWordWrap(true);
        note->setStyleSheet(QStringLiteral("color:#777;font-size:10px;"));
        railLayout->addWidget(note);
        body->addWidget(rail);

        connect(saveVideo_, &QPushButton::clicked, this, [this] {
            if (!currentVideoId_.isEmpty())
                owner_->saveWatchLater(currentVideoId_);
        });
        connect(watchLater_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
            playVideo(item->data(Qt::UserRole).toString());
        });
        refreshWatchLater(owner_->watchLater());
    }

    root->addLayout(body, 1);

    if (privateMode_) {
        // Create the view before its transient profile so the view/page are destroyed first.
        privateProfile_ = new QWebEngineProfile(this);
        privateProfile_->setHttpCacheType(QWebEngineProfile::MemoryHttpCache);
        privateProfile_->setPersistentCookiesPolicy(QWebEngineProfile::NoPersistentCookies);
    }

    QWebEngineProfile *effectiveProfile = privateMode_ ? privateProfile_ : persistentProfile;
    page_ = new BrowserPage(effectiveProfile, view_);
    page_->setTubeMode(tubeMode_);
    view_->setPage(page_);

    QWebEngineSettings *settings = page_->settings();
    settings->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, false);
    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, false);
    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, false);
    settings->setAttribute(QWebEngineSettings::AllowRunningInsecureContent, false);
    settings->setAttribute(QWebEngineSettings::PluginsEnabled, false);
    settings->setAttribute(QWebEngineSettings::FullScreenSupportEnabled, true);
    page_->setBackgroundColor(QColor(QStringLiteral("#080808")));

    if (tubeMode_) {
        connect(page_, &QWebEnginePage::featurePermissionRequested, owner_, [owner, page = page_](const QUrl &origin, QWebEnginePage::Feature feature) {
            bool granted = false;
            if (feature == QWebEnginePage::MediaAudioCapture
                || feature == QWebEnginePage::MediaVideoCapture
                || feature == QWebEnginePage::MediaAudioVideoCapture) {
                granted = QMessageBox::question(owner, QStringLiteral("Разрешение сайта"),
                    QStringLiteral("%1 запрашивает доступ к микрофону или камере. Разрешить?")
                        .arg(origin.host()),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
            }
            page->setFeaturePermission(origin, feature, granted
                ? QWebEnginePage::PermissionGrantedByUser
                : QWebEnginePage::PermissionDeniedByUser);
        });
    } else {
        connect(page_, &QWebEnginePage::featurePermissionRequested, owner_, [owner, page = page_](const QUrl &origin, QWebEnginePage::Feature feature) {
            const bool media = feature == QWebEnginePage::MediaAudioCapture
                || feature == QWebEnginePage::MediaVideoCapture
                || feature == QWebEnginePage::MediaAudioVideoCapture;
            const bool granted = media && QMessageBox::question(owner, QStringLiteral("Разрешение сайта"),
                QStringLiteral("%1 запрашивает доступ к микрофону или камере. Разрешить?").arg(origin.host()),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
            page->setFeaturePermission(origin, feature, granted
                ? QWebEnginePage::PermissionGrantedByUser
                : QWebEnginePage::PermissionDeniedByUser);
        });
    }

    connect(page_, &QWebEnginePage::fullScreenRequested, owner_, [owner](QWebEngineFullScreenRequest request) {
        request.accept();
        if (request.toggleOn())
            owner->showFullScreen();
        else
            owner->showNormal();
    });
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("ivan-vhs.local"));
    QCoreApplication::setApplicationName(QStringLiteral("DAK Browser"));
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication app(argc, argv);
    app.setApplicationDisplayName(QStringLiteral("DAK Browser"));

    bool kiosk = false;
    QString initialTarget;
    const QStringList arguments = app.arguments();
    for (int index = 1; index < arguments.size(); ++index) {
        const QString argument = arguments.at(index);
        if (argument == QStringLiteral("--kiosk")) {
            kiosk = true;
        } else if (argument.startsWith(QStringLiteral("--"))) {
            QMessageBox::critical(nullptr, QStringLiteral("DAK Browser"),
                QStringLiteral("Неизвестный параметр запуска: %1").arg(argument));
            return 2;
        } else if (initialTarget.isEmpty()) {
            initialTarget = argument;
        } else {
            QMessageBox::critical(nullptr, QStringLiteral("DAK Browser"),
                QStringLiteral("Можно передать только один начальный URL."));
            return 2;
        }
    }

    QUrl initialUrl;
    if (!initialTarget.isEmpty()) {
        initialUrl = QUrl::fromUserInput(initialTarget);
        if (!isWebUrl(initialUrl)) {
            QMessageBox::critical(nullptr, QStringLiteral("DAK Browser"),
                QStringLiteral("Разрешены только HTTP и HTTPS адреса."));
            return 2;
        }
    }

    BrowserWindow window(initialUrl);
    if (kiosk)
        window.showFullScreen();
    else
        window.show();
    return app.exec();
}
