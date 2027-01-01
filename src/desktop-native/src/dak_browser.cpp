#include "glassine_privacy_interceptor.hpp"

#include <QAction>
#include <QCheckBox>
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
#include <QHash>
#include <QList>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QPointer>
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
#include <QWebEngineCookieStore>
#include <QWebEngineView>

#include <functional>
#include <utility>

namespace {

constexpr auto kBrand = "#FFD400";
constexpr auto kPage = "#F6F4EE";
constexpr auto kSurface = "#FFFEFA";
constexpr auto kElevated = "#F0EEE8";
constexpr auto kBorder = "#D8D6D0";


bool isTrackingParameter(const QString &rawName)
{
    const QString name = rawName.toLower();
    static const QStringList exact{
        QStringLiteral("fbclid"), QStringLiteral("gclid"), QStringLiteral("dclid"),
        QStringLiteral("gbraid"), QStringLiteral("wbraid"), QStringLiteral("msclkid"),
        QStringLiteral("ttclid"), QStringLiteral("twclid"), QStringLiteral("yclid"),
        QStringLiteral("igshid"), QStringLiteral("mc_cid"), QStringLiteral("mc_eid"),
        QStringLiteral("vero_id"), QStringLiteral("oly_anon_id"), QStringLiteral("oly_enc_id"),
        QStringLiteral("mkt_tok"), QStringLiteral("s_cid"), QStringLiteral("ref_src"),
        QStringLiteral("spm"), QStringLiteral("campaign_id"), QStringLiteral("ad_id")
    };
    if (exact.contains(name))
        return true;
    return name.startsWith(QStringLiteral("utm_"))
        || name.startsWith(QStringLiteral("pk_"))
        || name.startsWith(QStringLiteral("vero_"))
        || name.startsWith(QStringLiteral("oly_"));
}

QUrl stripTrackingParameters(const QUrl &url)
{
    QUrl cleaned = url;
    QUrlQuery query(cleaned);
    const auto items = query.queryItems(QUrl::FullyDecoded);
    bool changed = false;
    for (const auto &item : items) {
        if (isTrackingParameter(item.first)) {
            query.removeAllQueryItems(item.first);
            changed = true;
        }
    }
    if (changed)
        cleaned.setQuery(query);
    return cleaned;
}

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
    return QStringLiteral(R"HTML(
<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Glassinecracks · Private browser</title>
<style>
:root{color-scheme:light;--paper:#f7f5ef;--surface:rgba(255,255,251,.78);--ink:#17191d;--muted:#656b73;--line:rgba(104,110,118,.22);--yellow:#ffd400;--blue:#526bff;--coral:#ff8d78}
*{box-sizing:border-box}
body{margin:0;min-height:100vh;color:var(--ink);font:15px "Segoe UI",Inter,Arial,sans-serif;background:radial-gradient(ellipse at 12% 8%,#fff 0,transparent 42%),radial-gradient(ellipse at 90% 5%,#f9e8b4 0,transparent 35%),linear-gradient(135deg,#f4f1e9,#fbfaf6 48%,#e9edf4);overflow-x:hidden}
body:before{content:"";position:fixed;inset:0;pointer-events:none;opacity:.22;background:repeating-linear-gradient(0deg,transparent 0 3px,rgba(20,28,38,.035) 4px,transparent 5px);mix-blend-mode:multiply}
main{width:min(1180px,calc(100% - 52px));margin:5vh auto 54px;position:relative}
.top{display:flex;align-items:center;justify-content:space-between;gap:18px}
.brand{display:flex;align-items:center;gap:13px;font-weight:900;letter-spacing:-.045em;font-size:20px}
.mark{display:grid;place-items:center;width:42px;height:42px;border-radius:14px;background:linear-gradient(140deg,#ffe45a,#ffd400);box-shadow:0 9px 25px #d6b40044;border:1px solid #ffffff88;color:#17191d;font-size:23px}
.edition{font:11px ui-monospace,monospace;letter-spacing:.14em;color:#797d83}
.hero{display:grid;grid-template-columns:1.03fr .97fr;gap:20px;align-items:stretch;margin-top:36px}
.copy,.art,.search,.feature{border:1px solid var(--line);background:var(--surface);backdrop-filter:blur(22px) saturate(1.25);-webkit-backdrop-filter:blur(22px) saturate(1.25);box-shadow:0 18px 60px rgba(77,80,89,.10),inset 0 1px 0 #fff;border-radius:26px}
.copy{padding:clamp(26px,4vw,48px);display:flex;flex-direction:column;justify-content:center}
.kicker{font:800 10px ui-monospace,monospace;letter-spacing:.22em;color:#8b7200}
h1{font-size:clamp(48px,7vw,84px);line-height:.94;letter-spacing:-.075em;margin:18px 0 17px}
h1 span{background:linear-gradient(90deg,#ffd400,#ffe77a);padding:0 .08em;box-decoration-break:clone;-webkit-box-decoration-break:clone}
.lead{max-width:440px;color:var(--muted);font-size:16px;line-height:1.65;margin:0}
.search{display:flex;gap:10px;padding:9px;margin-top:26px;border-color:#d7c45e;background:#fffdf5;box-shadow:0 14px 40px #b9a34c22}
.search input{flex:1;min-width:0;border:0;outline:0;background:transparent;color:var(--ink);font:inherit;padding:12px 13px}
button{border:0;border-radius:14px;min-height:46px;padding:0 19px;background:var(--yellow);color:#17191d;font-weight:800;cursor:pointer;box-shadow:0 7px 18px #d7b50033;transition:transform .16s,filter .16s}
button:hover{transform:translateY(-1px);filter:saturate(1.14)}
.art{min-height:350px;position:relative;overflow:hidden;background:linear-gradient(145deg,#fff9e8,#f5e7c7 42%,#d9e2f0);isolation:isolate}
.sun{position:absolute;width:220px;height:220px;border-radius:50%;background:repeating-linear-gradient(0deg,#ffd400 0 13px,#f5be2d 14px 17px);top:35px;right:14%;box-shadow:0 0 75px #ffdb5a88}
.skyline{position:absolute;left:0;right:0;bottom:0;height:54%;background:linear-gradient(180deg,#78879c,#3f4b60);clip-path:polygon(0 42%,9% 42%,9% 21%,16% 21%,16% 54%,24% 54%,24% 12%,31% 12%,31% 35%,41% 35%,41% 4%,49% 4%,49% 49%,59% 49%,59% 25%,69% 25%,69% 0,77% 0,77% 41%,88% 41%,88% 18%,100% 18%,100% 100%,0 100%)}
.art:after{content:"";position:absolute;inset:0;z-index:2;pointer-events:none;background:repeating-linear-gradient(0deg,transparent 0 3px,#fff4 4px,transparent 5px);opacity:.48;mix-blend-mode:screen}
.stamp{position:absolute;z-index:3;left:24px;top:22px;font:700 10px ui-monospace,monospace;letter-spacing:.12em;color:#384354}
.timestamp{position:absolute;z-index:3;right:22px;bottom:18px;color:#fff;font:700 12px ui-monospace,monospace;text-shadow:0 2px 9px #1b253d}
.art-tag{position:absolute;z-index:3;left:24px;bottom:22px;padding:8px 12px;border:1px solid #ffffffaa;border-radius:99px;background:#ffffff88;backdrop-filter:blur(12px);font-size:11px;font-weight:800;letter-spacing:.1em}
.section{margin-top:22px;display:grid;grid-template-columns:repeat(3,1fr);gap:14px}
.feature{padding:20px;min-height:128px}
.glyph{display:grid;place-items:center;width:34px;height:34px;border-radius:12px;background:#fff4c7;color:#8a7000;font-weight:900}
.feature h2{font-size:15px;margin:13px 0 5px}
.feature p{margin:0;color:var(--muted);font-size:12px;line-height:1.55}
.footer{display:flex;justify-content:space-between;gap:14px;flex-wrap:wrap;margin-top:18px;color:#858991;font:10px ui-monospace,monospace;letter-spacing:.1em}
@media(max-width:760px){main{width:min(100% - 28px,600px);margin-top:20px}.hero{grid-template-columns:1fr}.art{min-height:240px}.section{grid-template-columns:1fr}.edition{display:none}}
</style></head><body><main>
<header class="top"><div class="brand"><span class="mark">G</span><span>GLASSINECRACKS</span></div><div class="edition">IVAN VHS EDITION&nbsp; // &nbsp;PRIVATE WEB</div></header>
<section class="hero"><div class="copy">
<div class="kicker">PRIVACY / FREEDOM / CONTROL</div>
<h1>The web.<br><span>Yours.</span></h1>
<p class="lead">Свободное пространство для поиска, работы и исследований. Меньше цифрового шума — больше контроля над собственным браузером.</p>
<form class="search" action="https://duckduckgo.com/" method="get">
<input name="q" type="search" autofocus placeholder="Искать приватно или ввести адрес…" aria-label="Приватный поиск">
<button type="submit">Искать ↗</button>
</form></div>
<div class="art"><div class="sun"></div><div class="skyline"></div><div class="stamp">IVAN VHS / GLASSINECRACKS<br>ANALOG SIGNAL · 01</div><div class="art-tag">PRIVATE BY DEFAULT</div><div class="timestamp">REC ● &nbsp; 00:00:01</div></div></section>
<section class="section">
<article class="feature"><div class="glyph">⌕</div><h2>Private Search</h2><p>DuckDuckGo по умолчанию. Поиск не превращается в профиль пользователя.</p></article>
<article class="feature"><div class="glyph">◈</div><h2>Glass Spaces</h2><p>Раздельные пространства для личного, работы, исследований и покупок.</p></article>
<article class="feature"><div class="glyph">◇</div><h2>Privacy Center</h2><p>Контроль трекеров, GPC и очистки данных в одном месте.</p></article>
</section>
<footer class="footer"><span>GLASSINECRACKS · IVAN VHS</span><span>CHROMIUM ENGINE · LOCAL-FIRST PROFILE</span></footer>
</main></body></html>)HTML");
}

QString tubeHomeHtml()
{
    return QStringLiteral(R"HTML(
<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tube · Glassinecracks</title><style>
:root{color-scheme:light;--gold:#ffd400;--line:#d8d6d0;--muted:#666b74}
*{box-sizing:border-box}body{margin:0;padding:34px;background:radial-gradient(ellipse at 55% 0,#fff4ca 0,transparent 45%),linear-gradient(135deg,#f7f5ef,#edf0f6);color:#17191d;font:15px "Segoe UI",sans-serif}
main{max-width:980px;margin:auto}.eyebrow{font-size:11px;letter-spacing:.2em;color:var(--gold);font-weight:800}
h1{font-size:clamp(40px,7vw,66px);letter-spacing:-.06em;margin:12px 0}.lead{color:var(--muted);margin:0 0 28px}
form{display:flex;gap:10px;padding:9px;border:1px solid #d5c35e;border-radius:16px;background:#fffdf5;box-shadow:0 12px 36px #b9a34c22}
input{flex:1;min-width:0;padding:12px;border:0;outline:0;background:transparent;color:#17191d;font:inherit}
button{min-height:46px;border:0;border-radius:11px;padding:0 20px;background:var(--gold);color:#080808;font-weight:800;cursor:pointer}
.section{margin-top:38px}.section h2{font-size:17px;margin-bottom:14px}
.grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}
a{display:block;padding:18px;border:1px solid var(--line);border-radius:15px;background:rgba(255,255,251,.78);color:#17191d;text-decoration:none;box-shadow:0 12px 35px #4d50590d}
a:hover{border-color:var(--gold)}a b{display:block;margin-bottom:7px}a span{font-size:12px;color:var(--muted)}
.note{margin-top:30px;padding:15px;border-left:3px solid var(--gold);background:rgba(255,255,255,.72);color:#666b74;font-size:12px;line-height:1.6}
@media(max-width:720px){body{padding:22px}.grid{grid-template-columns:repeat(2,minmax(0,1fr))}form{flex-wrap:wrap}form button{width:100%}}
</style></head><body><main>
<div class="eyebrow">MORA / TUBE</div><h1>Смотри. <span style="color:#9a7900">Своё.</span></h1>
<p class="lead">Лаконичная видеосцена поверх официального YouTube Player. Поиск остаётся настоящим, подборки — под рукой.</p>
<form action="https://www.youtube.com/results" method="get"><input name="search_query" type="search" autofocus placeholder="Найти видео или канал…" aria-label="Поиск видео"><button>Найти видео ↗</button></form>
<section class="section"><h2>Выбери настроение</h2><div class="grid">
<a href="https://www.youtube.com/results?search_query=music+mix"><b>Музыка</b><span>Миксы, лайвы, открытия</span></a>
<a href="https://www.youtube.com/results?search_query=technology+documentary"><b>Технологии</b><span>Идеи и большие системы</span></a>
<a href="https://www.youtube.com/results?search_query=cinema+analysis"><b>Кино</b><span>Разборы и визуальная культура</span></a>
<a href="https://www.youtube.com/results?search_query=educational+science"><b>Знания</b><span>Наука и обучение</span></a>
</div></section>
<div class="note">Воспроизведение использует официальный YouTube Player. Реклама, вход в аккаунт, возрастные ограничения и условия самого сервиса сохраняются; этот режим меняет оболочку, а не обходится с правилами YouTube.</div>
</main></body></html>)HTML");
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

        if (isMainFrame) {
            const QUrl cleaned = stripTrackingParameters(url);
            if (cleaned != url) {
                QTimer::singleShot(0, this, [this, cleaned] { load(cleaned); });
                return false;
            }
        }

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
    BrowserTab(BrowserWindow *owner, QWebEngineProfile *persistentProfile, bool privateMode, bool tubeMode, const QString &containerId);

    QWebEngineView *view() const { return view_; }
    BrowserPage *page() const { return page_; }
    bool isPrivate() const { return privateMode_; }
    bool isTube() const { return tubeMode_; }
    bool isStartPage() const { return startPage_; }
    void markNavigated() { startPage_ = false; }
    QString currentVideoId() const { return currentVideoId_; }
    QString containerId() const { return containerId_; }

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
    QString containerId_;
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
        setWindowTitle(QStringLiteral("Glassinecracks"));
        setMinimumSize(900, 600);
        resize(1440, 900);
        setStyleSheet(QStringLiteral(
            "QMainWindow,QWidget{background:%1;color:#17191d;font-family:'Segoe UI';}"
            "QToolButton,QPushButton{min-height:38px;padding:0 12px;border:1px solid %2;"
            "border-radius:13px;background:rgba(255,255,251,.82);color:#25282e;font-weight:650;}"
            "QToolButton:hover,QPushButton:hover{border-color:#d0ad00;background:#fff8d9;}"
            "QToolButton:pressed,QPushButton:pressed{background:#ffe56b;}"
            "QLineEdit{min-height:40px;padding:0 15px;border:1px solid %2;border-radius:14px;"
            "background:rgba(255,255,251,.92);color:#17191d;selection-background-color:%4;}"
            "QLineEdit:focus{border:1px solid #d3b400;background:#fffef8;}"
            "QFrame#glassineRail{background:rgba(255,255,251,.78);border:1px solid %2;border-radius:18px;}"
            "QLabel#glassineBrand{font-size:11px;font-weight:900;letter-spacing:1.1px;color:#25282e;padding:5px 2px;}"
            "QLabel#glassineKicker{font-size:9px;font-weight:800;letter-spacing:1.5px;color:#858991;padding:7px 2px 2px;}"
            "QLabel#glassineFooter{font-size:9px;font-family:monospace;color:#888d95;padding:8px 2px;}"
            "QToolButton#glassineSpace{min-height:38px;text-align:left;padding:0 11px;border-radius:11px;background:transparent;border:1px solid transparent;color:#444951;}"
            "QToolButton#glassineSpace:hover{background:#fff9df;border-color:#e5d17a;}"
            "QToolButton#glassineSpace:checked{background:#fff4bd;border-color:#d7bd42;color:#181a1e;font-weight:800;}"
            "QTabWidget::pane{border:1px solid %2;border-radius:17px;background:rgba(255,255,251,.58);top:-1px;}"
            "QTabBar::tab{min-height:34px;padding:0 16px;margin:4px 3px 0 3px;"
            "border:1px solid %2;border-bottom:0;border-top-left-radius:12px;"
            "border-top-right-radius:12px;background:#eeece5;color:#5f646c;}"
            "QTabBar::tab:selected{background:#fff7cf;color:#17191d;border-color:#d0ad00;}"
            "QStatusBar{background:#f1efe8;color:#666b74;border-top:1px solid %2;}"
            "QProgressBar{height:3px;border:0;background:#e3e0d7;}"
            "QProgressBar::chunk{background:%4;}"
            "QListWidget{background:rgba(255,255,251,.9);color:#17191d;border:1px solid %2;border-radius:12px;}"
            "QListWidget::item{padding:9px;border-bottom:1px solid #e9e6de;}"
            "QListWidget::item:selected{background:#fff2ae;color:#17191d;}"
        ).arg(kPage, kBorder, kElevated, kBrand));

        buildInterface();
        buildProfile();
        createTab(QUrl(), false, false);
        statusBar()->showMessage(QStringLiteral("GLASSINECRACKS  ·  Защищённая навигация  ·  Данные профиля хранятся локально"));
    }

private:
    QWebEngineProfile *profile_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QLineEdit *address_ = nullptr;
    QLineEdit *findInput_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QStringList downloads_;
    QMenu *bookmarkMenu_ = nullptr;
    QHash<QString, QWebEngineProfile *> containerProfiles_;
    QHash<QString, QToolButton *> spaceButtons_;
    QList<QPointer<GlassinePrivacyInterceptor>> privacyInterceptors_;

    void installPrivacyProtection(QWebEngineProfile *profile)
    {
        if (profile == nullptr)
            return;
        QSettings settings;
        auto *interceptor = new GlassinePrivacyInterceptor(profile);
        interceptor->setTrackingProtectionEnabled(
            settings.value(QStringLiteral("browser/privacy/tracking"), true).toBool());
        interceptor->setGlobalPrivacyControlEnabled(
            settings.value(QStringLiteral("browser/privacy/gpc"), true).toBool());
        profile->setUrlRequestInterceptor(interceptor);
        privacyInterceptors_.append(QPointer<GlassinePrivacyInterceptor>(interceptor));
    }

    QWebEngineProfile *profileForContainer(const QString &rawContainerId)
    {
        QString containerId = rawContainerId.toLower().trimmed();
        containerId.remove(QRegularExpression(QStringLiteral("[^a-z0-9_-]")));
        if (containerId.isEmpty() || containerId == QStringLiteral("personal"))
            return profile_;
        if (containerProfiles_.contains(containerId))
            return containerProfiles_.value(containerId);

        const QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/Glassinecracks/containers/") + containerId;
        QDir().mkpath(dataRoot + QStringLiteral("/profile"));
        QDir().mkpath(dataRoot + QStringLiteral("/cache"));
        auto *containerProfile = new QWebEngineProfile(
            QStringLiteral("glassine-%1").arg(containerId), centralWidget());
        containerProfile->setPersistentStoragePath(dataRoot + QStringLiteral("/profile"));
        containerProfile->setCachePath(dataRoot + QStringLiteral("/cache"));
        containerProfile->setPersistentCookiesPolicy(QWebEngineProfile::ForcePersistentCookies);
        containerProfile->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
        containerProfile->setHttpCacheMaximumSize(128 * 1024 * 1024);
        installPrivacyProtection(containerProfile);
        connect(containerProfile, &QWebEngineProfile::downloadRequested,
                this, [this](QWebEngineDownloadRequest *request) { handleDownload(request); });
        containerProfiles_.insert(containerId, containerProfile);
        return containerProfile;
    }

    void buildProfile()
    {
        const QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/Glassinecracks");
        QDir().mkpath(dataRoot + QStringLiteral("/profile"));
        QDir().mkpath(dataRoot + QStringLiteral("/cache"));

        // The persistent profile is a user-mode browser profile, not an OS service.
        profile_ = new QWebEngineProfile(QStringLiteral("glassinecracks"), centralWidget());
        profile_->setPersistentStoragePath(dataRoot + QStringLiteral("/profile"));
        profile_->setCachePath(dataRoot + QStringLiteral("/cache"));
        profile_->setPersistentCookiesPolicy(QWebEngineProfile::ForcePersistentCookies);
        profile_->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
        profile_->setHttpCacheMaximumSize(256 * 1024 * 1024);
        installPrivacyProtection(profile_);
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
        auto *spaces = makeButton(QStringLiteral("Glass Spaces"), QStringLiteral("Открыть изолированное рабочее пространство"));
        auto *privacy = makeButton(QStringLiteral("◈ Privacy"), QStringLiteral("Открыть Privacy Center"));
        auto *fire = makeButton(QStringLiteral("✦ Fire"), QStringLiteral("Очистить локальные следы браузера"));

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
                const QString containerId = entry.value(QStringLiteral("container"),
                    QStringLiteral("personal")).toString();
                QAction *action = bookmarkMenu_->addAction(label.isEmpty() ? url.host() : label);
                connect(action, &QAction::triggered, this, [this, url, containerId] {
                    createTab(url, false, false, containerId);
                });
            }
        });
        toolbar->addWidget(bookmark);
        toolbar->addWidget(tube);
        toolbar->addWidget(privateTab);
        toolbar->addWidget(history);
        toolbar->addWidget(downloads);
        toolbar->addWidget(find);
        auto *spacesMenu = new QMenu(spaces);
        const QList<QPair<QString, QString>> spaceEntries{
            {QStringLiteral("Personal"), QStringLiteral("personal")},
            {QStringLiteral("Work"), QStringLiteral("work")},
            {QStringLiteral("Research"), QStringLiteral("research")},
            {QStringLiteral("Shopping"), QStringLiteral("shopping")}
        };
        for (const auto &entry : spaceEntries) {
            QAction *action = spacesMenu->addAction(entry.first);
            connect(action, &QAction::triggered, this, [this, id = entry.second] {
                createTab(QUrl(), false, false, id);
            });
        }
        spaces->setPopupMode(QToolButton::InstantPopup);
        spaces->setMenu(spacesMenu);
        toolbar->addWidget(spaces);
        toolbar->addWidget(privacy);
        toolbar->addWidget(fire);
        root->addLayout(toolbar);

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

        auto *browserWorkspace = new QWidget(central);
        auto *workspaceLayout = new QHBoxLayout(browserWorkspace);
        workspaceLayout->setContentsMargins(0, 0, 0, 0);
        workspaceLayout->setSpacing(10);

        auto *rail = new QFrame(browserWorkspace);
        rail->setObjectName(QStringLiteral("glassineRail"));
        rail->setFixedWidth(188);
        auto *railLayout = new QVBoxLayout(rail);
        railLayout->setContentsMargins(10, 14, 10, 12);
        railLayout->setSpacing(6);

        auto *brand = new QLabel(QStringLiteral("GLASSINECRACKS"), rail);
        brand->setObjectName(QStringLiteral("glassineBrand"));
        railLayout->addWidget(brand);
        auto *spaceKicker = new QLabel(QStringLiteral("GLASS SPACES"), rail);
        spaceKicker->setObjectName(QStringLiteral("glassineKicker"));
        railLayout->addWidget(spaceKicker);

        const QList<QPair<QString, QString>> railSpaces{
            {QStringLiteral("◉  Personal"), QStringLiteral("personal")},
            {QStringLiteral("▣  Work"), QStringLiteral("work")},
            {QStringLiteral("⌕  Research"), QStringLiteral("research")},
            {QStringLiteral("◇  Shopping"), QStringLiteral("shopping")}
        };
        for (const auto &entry : railSpaces) {
            auto *spaceButton = makeButton(entry.first, QStringLiteral("Open %1 space").arg(entry.second));
            spaceButton->setObjectName(QStringLiteral("glassineSpace"));
            spaceButton->setCheckable(true);
            spaceButton->setMinimumHeight(38);
            spaceButtons_.insert(entry.second, spaceButton);
            railLayout->addWidget(spaceButton);
            connect(spaceButton, &QToolButton::clicked, this, [this, id = entry.second] {
                if (auto *tab = currentTab(); tab != nullptr && tab->containerId() == id)
                    return;
                createTab(QUrl(), false, false, id);
            });
        }

        auto *quickKicker = new QLabel(QStringLiteral("QUICK ACCESS"), rail);
        quickKicker->setObjectName(QStringLiteral("glassineKicker"));
        railLayout->addSpacing(8);
        railLayout->addWidget(quickKicker);
        const auto addRailAction = [this, railLayout, rail](const QString &label,
                                                             const QString &hint,
                                                             std::function<void()> callback) {
            auto *button = makeButton(label, hint);
            button->setObjectName(QStringLiteral("glassineSpace"));
            button->setMinimumHeight(36);
            railLayout->addWidget(button);
            connect(button, &QToolButton::clicked, this, [callback] { callback(); });
        };
        addRailAction(QStringLiteral("☆  Bookmarks"), QStringLiteral("Open saved bookmarks"),
                      [this] { showBookmarkMenu(); });
        addRailAction(QStringLiteral("◷  History"), QStringLiteral("Open browsing history"),
                      [this] { showHistory(); });
        addRailAction(QStringLiteral("↓  Downloads"), QStringLiteral("Open downloads"),
                      [this] { showDownloads(); });
        addRailAction(QStringLiteral("◈  Privacy Center"), QStringLiteral("Review privacy protection"),
                      [this] { showPrivacyCenter(); });
        railLayout->addStretch(1);
        auto *footer = new QLabel(QStringLiteral("IVAN VHS  /  REC ● 01"), rail);
        footer->setObjectName(QStringLiteral("glassineFooter"));
        railLayout->addWidget(footer);

        tabs_ = new QTabWidget(browserWorkspace);
        tabs_->setDocumentMode(true);
        tabs_->setMovable(true);
        tabs_->setTabsClosable(true);
        workspaceLayout->addWidget(rail);
        workspaceLayout->addWidget(tabs_, 1);
        root->addWidget(browserWorkspace, 1);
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
        connect(privacy, &QToolButton::clicked, this, [this] { showPrivacyCenter(); });
        connect(fire, &QToolButton::clicked, this, [this] { fireButton(); });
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

    BrowserTab *createTab(const QUrl &url, bool privateMode, bool tubeMode,
                          const QString &containerId = QStringLiteral("personal"))
    {
        auto *tab = new BrowserTab(this, profileForContainer(containerId), privateMode, tubeMode, containerId);
        auto *page = tab->page();

        page->setPopupHandler([this, privateMode, tubeMode, containerId](QWebEnginePage::WebWindowType) {
            BrowserTab *popup = createTab(QUrl(), privateMode, tubeMode, containerId);
            return popup ? popup->page() : nullptr;
        });
        page->setVideoHandler([tab](const QUrl &videoUrl) { tab->playVideo(videoUrl); });

        connect(tab->view(), &QWebEngineView::titleChanged, this, [this, tab](const QString &title) {
            const int index = tabs_->indexOf(tab);
            if (index >= 0) {
                const QString tabTitle = title.isEmpty()
                    ? (tab->isTube() ? QStringLiteral("Tube") : QStringLiteral("Новая вкладка"))
                    : title.left(36);
                const QString contextPrefix = tab->containerId() == QStringLiteral("personal")
                    ? QString() : tab->containerId().toUpper() + QStringLiteral(" · ");
                tabs_->setTabText(index, contextPrefix
                    + (tab->isPrivate() ? QStringLiteral("◌ ") : QString()) + tabTitle);
            }
            if (currentTab() == tab) setWindowTitle((title.isEmpty() ? QStringLiteral("Glassinecracks") : title)
                + QStringLiteral(" · Glassinecracks"));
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
                    : QStringLiteral("Готово · Glassinecracks"), 3500);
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
        setWindowTitle(tab->isTube() ? QStringLiteral("Tube · Glassinecracks")
            : QStringLiteral("Glassinecracks"));
        for (auto it = spaceButtons_.begin(); it != spaceButtons_.end(); ++it)
            it.value()->setChecked(it.key() == tab->containerId());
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
        entry.insert(QStringLiteral("container"), tab->containerId());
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
            const QString containerId = item.value(QStringLiteral("container"),
                QStringLiteral("personal")).toString();
            if (!isWebUrl(url)) continue;
            QAction *action = menu.addAction(title.isEmpty() ? url.host() : title);
            connect(action, &QAction::triggered, this, [this, url, containerId] {
                createTab(url, false, false, containerId);
            });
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
        if (!history.isEmpty()) {
            const QVariantMap first = history.first().toMap();
            const QString firstContainer = first.value(QStringLiteral("container"),
                QStringLiteral("personal")).toString();
            if (first.value(QStringLiteral("url")).toString() == value
                && firstContainer == tab->containerId())
                return;
        }
        QVariantMap entry;
        entry.insert(QStringLiteral("title"), tab->view()->title().left(160));
        entry.insert(QStringLiteral("url"), value);
        entry.insert(QStringLiteral("container"), tab->containerId());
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
            const QString containerId = entry.value(QStringLiteral("container"),
                QStringLiteral("personal")).toString();
            const QString contextLabel = containerId == QStringLiteral("personal")
                ? QString() : QStringLiteral("  ·  %1").arg(containerId.toUpper());
            auto *item = new QListWidgetItem(label + contextLabel + QStringLiteral("\n") + url, list);
            item->setData(Qt::UserRole, url);
            item->setData(Qt::UserRole + 1, containerId);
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
            const QString containerId = item->data(Qt::UserRole + 1).toString();
            if (isWebUrl(url)) createTab(url, false, false,
                containerId.isEmpty() ? QStringLiteral("personal") : containerId);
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
    void installPrivacyProtectionForProfile(QWebEngineProfile *profile)
    {
        installPrivacyProtection(profile);
    }

    void showPrivacyCenter()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Glassinecracks · Privacy Center"));
        dialog.resize(620, 460);
        auto *layout = new QVBoxLayout(&dialog);
        auto *title = new QLabel(QStringLiteral("Privacy Center"), &dialog);
        title->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;color:#17191d;"));
        auto *description = new QLabel(
            QStringLiteral("Защита применяется на уровне сетевых запросов. Счётчик показывает запросы, заблокированные с момента запуска браузера."),
            &dialog);
        description->setWordWrap(true);
        auto *tracking = new QCheckBox(QStringLiteral("Блокировать известные сторонние трекеры"), &dialog);
        auto *gpc = new QCheckBox(QStringLiteral("Отправлять Global Privacy Control (Sec-GPC: 1)"), &dialog);
        QSettings settings;
        tracking->setChecked(settings.value(QStringLiteral("browser/privacy/tracking"), true).toBool());
        gpc->setChecked(settings.value(QStringLiteral("browser/privacy/gpc"), true).toBool());
        auto *counter = new QLabel(&dialog);
        const auto updateCounter = [this, counter] {
            int total = 0;
            for (const QPointer<GlassinePrivacyInterceptor> &interceptor : privacyInterceptors_) {
                if (interceptor)
                    total += interceptor->blockedRequestCount();
            }
            counter->setText(QStringLiteral("%1 запросов заблокировано в этом запуске").arg(total));
        };
        updateCounter();
        auto *note = new QLabel(
            QStringLiteral("Статус: активны фильтр ограниченного набора доменов, GPC и частичное ограничение WebRTC/Canvas. Это не является полной защитой от fingerprinting и не заменяет полноценный обновляемый privacy-фильтр."),
            &dialog);
        note->setWordWrap(true);
        auto *close = new QPushButton(QStringLiteral("Готово"), &dialog);
        layout->addWidget(title);
        layout->addWidget(description);
        layout->addSpacing(12);
        layout->addWidget(tracking);
        layout->addWidget(gpc);
        layout->addWidget(counter);
        layout->addWidget(note);
        layout->addStretch(1);
        layout->addWidget(close, 0, Qt::AlignRight);
        connect(tracking, &QCheckBox::toggled, &dialog, [this](bool enabled) {
            QSettings settings;
            settings.setValue(QStringLiteral("browser/privacy/tracking"), enabled);
            for (const QPointer<GlassinePrivacyInterceptor> &interceptor : privacyInterceptors_)
                if (interceptor) interceptor->setTrackingProtectionEnabled(enabled);
        });
        connect(gpc, &QCheckBox::toggled, &dialog, [this](bool enabled) {
            QSettings settings;
            settings.setValue(QStringLiteral("browser/privacy/gpc"), enabled);
            for (const QPointer<GlassinePrivacyInterceptor> &interceptor : privacyInterceptors_)
                if (interceptor) interceptor->setGlobalPrivacyControlEnabled(enabled);
        });
        connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
        auto *refresh = new QTimer(&dialog);
        connect(refresh, &QTimer::timeout, &dialog, updateCounter);
        refresh->start(800);
        dialog.exec();
    }

    void fireButton()
    {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Fire Button"),
            QStringLiteral("Очистить историю, cookies, HTTP-кэш и все открытые вкладки во всех Glass Spaces? Закладки и загруженные файлы останутся."),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes)
            return;

        if (profile_ != nullptr) {
            profile_->cookieStore()->deleteAllCookies();
            profile_->clearHttpCache();
            profile_->clearAllVisitedLinks();
        }
        for (auto it = containerProfiles_.cbegin(); it != containerProfiles_.cend(); ++it) {
            if (it.value() == nullptr) continue;
            it.value()->cookieStore()->deleteAllCookies();
            it.value()->clearHttpCache();
            it.value()->clearAllVisitedLinks();
        }

        QSettings settings;
        settings.remove(QStringLiteral("browser/history"));
        while (tabs_ != nullptr && tabs_->count() > 0) {
            const int lastIndex = tabs_->count() - 1;
            QWidget *tabWidget = tabs_->widget(lastIndex);
            tabs_->removeTab(lastIndex);
            tabWidget->deleteLater();
        }
        if (tabs_ != nullptr)
            createTab(QUrl(), false, false);
        statusBar()->showMessage(
            QStringLiteral("Fire complete · история, cookies, HTTP-кэш и вкладки очищены; закладки сохранены."),
            6000);
    }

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
                       bool privateMode, bool tubeMode, const QString &containerId)
    : QWidget(owner), owner_(owner), containerId_(containerId),
      privateMode_(privateMode), tubeMode_(tubeMode)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    if (tubeMode_) {
        auto *tubeBar = new QFrame(this);
        tubeBar->setStyleSheet(QStringLiteral("QFrame{background:#f5f2e9;border-bottom:1px solid %1;}").arg(kBorder));
        auto *tubeLayout = new QHBoxLayout(tubeBar);
        tubeLayout->setContentsMargins(14, 10, 14, 10);
        auto *brand = new QLabel(QStringLiteral("<b style='color:#9a7900'>▶ TUBE</b><span style='color:#888'>  /  GLASSINECRACKS</span>"), tubeBar);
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
            navigate(QUrl(QStringLiteral("https://www.youtube.com/")));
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
        rail->setStyleSheet(QStringLiteral("QFrame{background:#f1efe8;border-left:1px solid %1;}").arg(kBorder));
        auto *railLayout = new QVBoxLayout(rail);
        railLayout->setContentsMargins(14, 18, 14, 14);
        auto *kicker = new QLabel(QStringLiteral("ВАША ПОДБОРКА"), rail);
        kicker->setStyleSheet(QStringLiteral("color:#9a7900;font-size:10px;font-weight:800;letter-spacing:1px;"));
        auto *title = new QLabel(QStringLiteral("Смотреть позже"), rail);
        title->setStyleSheet(QStringLiteral("font-size:17px;font-weight:700;"));
        nowPlaying_ = new QLabel(QStringLiteral("ВЫБЕРИТЕ ВИДЕО"), rail);
        nowPlaying_->setWordWrap(true);
        nowPlaying_->setStyleSheet(QStringLiteral("color:#666b74;font-size:11px;"));
        saveVideo_ = new QPushButton(QStringLiteral("＋  Сохранить видео"), rail);
        saveVideo_->setEnabled(false);
        saveVideo_->setStyleSheet(QStringLiteral("QPushButton{background:#ffd400;color:#17191d;border:0;border-radius:10px;min-height:40px;font-weight:800;}"));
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
        note->setStyleSheet(QStringLiteral("color:#777d85;font-size:10px;"));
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
        owner_->installPrivacyProtectionForProfile(privateProfile_);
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
    settings->setAttribute(QWebEngineSettings::DnsPrefetchEnabled, false);
    settings->setAttribute(QWebEngineSettings::HyperlinkAuditingEnabled, false);
    settings->setAttribute(QWebEngineSettings::WebRTCPublicInterfacesOnly, true);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    settings->setAttribute(QWebEngineSettings::ReadingFromCanvasEnabled, false);
#endif
    page_->setBackgroundColor(QColor(QStringLiteral("#F7F5EF")));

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
    QCoreApplication::setApplicationName(QStringLiteral("Glassinecracks"));
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication app(argc, argv);
    app.setApplicationDisplayName(QStringLiteral("Glassinecracks"));

    BrowserWindow window;
    window.show();
    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        QTimer::singleShot(3000, &app, &QApplication::quit);
    }
    return app.exec();
}
