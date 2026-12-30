#include "cursor_theme.h"
#include <QAbstractButton>
#include <QApplication>
#include <QChildEvent>
#include <QColor>
#include <QComboBox>
#include <QEvent>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QVariant>
#include <QPixmap>
#include <QPointer>
#include <QScreen>
#include <QTimer>
#include <QWidget>
#include <algorithm>
#include <array>

namespace dak::mora {
namespace {
struct Palette { const char* id; QColor accent; QColor fill; QColor outline; };
const std::array<Palette,16>& palettes()
{
    static const std::array<Palette,16> values{{
        {"Nexus",QColor("#FFE600"),QColor("#FFFFFF"),QColor("#111111")},
        {"Noir",QColor("#E9EDF2"),QColor("#FFFFFF"),QColor("#101114")},
        {"VHS",QColor("#FFBD28"),QColor("#F7F0DA"),QColor("#17120B")},
        {"Dipset",QColor("#FFC928"),QColor("#FFFFFF"),QColor("#120D08")},
        {"Matrix",QColor("#61F36B"),QColor("#E8FFE8"),QColor("#071408")},
        {"Neon",QColor("#FF48D2"),QColor("#FFF0FF"),QColor("#18061A")},
        {"Philly",QColor("#B5F2FF"),QColor("#FFFFFF"),QColor("#0D1720")},
        {"Soviet",QColor("#EA3434"),QColor("#FFE3A0"),QColor("#1B0808")},
        {"Elbrus",QColor("#4EC5FF"),QColor("#E8F8FF"),QColor("#081521")},
        {"Minimal",QColor("#E7E7E7"),QColor("#FFFFFF"),QColor("#111111")},
        {"Cinema",QColor("#FFCB6B"),QColor("#FFF9E8"),QColor("#21170A")},
        {"Kung-Fu",QColor("#FF8A27"),QColor("#FFF0D8"),QColor("#1C0B05")},
        {"Grime",QColor("#C86BFF"),QColor("#FFF0FF"),QColor("#180B22")},
        {"Drill",QColor("#FF3D4D"),QColor("#FFF2F3"),QColor("#18080A")},
        {"Ukraine",QColor("#FFD83D"),QColor("#EAF4FF"),QColor("#0A1630")},
        {"DAK Gold",QColor("#F5C400"),QColor("#FCFCFC"),QColor("#111111")}
    }};
    return values;
}
const Palette& paletteFor(const QString& id)
{
    const auto& all=palettes();
    const auto found=std::find_if(all.begin(),all.end(),[&id](const Palette& p){return id==QLatin1String(p.id);});
    return found==all.end()?all.front():*found;
}
enum class Role { Arrow,Text,Busy,Link,Diagonal,Crosshair,Forbidden,Move,Grab,Grabbing,Help,Horizontal,Vertical,Progress,Native };
Role roleFor(Qt::CursorShape shape)
{
    switch(shape) {
    case Qt::ArrowCursor: case Qt::UpArrowCursor: return Role::Arrow;
    case Qt::IBeamCursor: return Role::Text;
    case Qt::WaitCursor: case Qt::BusyCursor: return Role::Busy;
    case Qt::PointingHandCursor: case Qt::DragLinkCursor: case Qt::DragCopyCursor: return Role::Link;
    case Qt::SizeBDiagCursor: case Qt::SizeFDiagCursor: return Role::Diagonal;
    case Qt::CrossCursor: return Role::Crosshair;
    case Qt::ForbiddenCursor: return Role::Forbidden;
    case Qt::SizeAllCursor: case Qt::DragMoveCursor: return Role::Move;
    case Qt::OpenHandCursor: return Role::Grab;
    case Qt::ClosedHandCursor: return Role::Grabbing;
    case Qt::WhatsThisCursor: return Role::Help;
    case Qt::SizeHorCursor: case Qt::SplitHCursor: return Role::Horizontal;
    case Qt::SizeVerCursor: case Qt::SplitVCursor: return Role::Vertical;
    default: return Role::Native;
    }
}
QPainterPath polygon(std::initializer_list<QPointF> points)
{
    QPainterPath path;
    if(points.size()==0U) return path;
    auto it=points.begin(); path.moveTo(*it++);
    for(;it!=points.end();++it) path.lineTo(*it);
    path.closeSubpath(); return path;
}
void outline(QPainter& p,const QPainterPath& path,const Palette& c)
{
    p.setBrush(c.fill); p.setPen(QPen(c.outline,3.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin)); p.drawPath(path);
    p.setBrush(Qt::NoBrush); p.setPen(QPen(c.accent,1.2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin)); p.drawPath(path);
}
void draw(QPainter& p,const Palette& c,Role role)
{
    switch(role) {
    case Role::Arrow: case Role::Help: case Role::Progress: {
        outline(p,polygon({{5,4},{5,40},{14,30},{22,45},{30,41},{22,27},{38,27}}),c);
        p.setPen(QPen(c.accent,2,Qt::SolidLine,Qt::RoundCap)); p.drawLine(7,8,7,28);
        p.setBrush(c.accent); p.setPen(Qt::NoPen); p.drawEllipse(QPointF(7,5),2.1,2.1);
        if(role==Role::Help) {
            p.setPen(QPen(c.outline,2)); p.setBrush(c.accent); p.drawEllipse(QRectF(29,2,17,17));
            p.setPen(QPen(c.outline,2,Qt::SolidLine,Qt::RoundCap)); p.drawArc(QRectF(34,5,8,8),20*16,250*16); p.drawLine(38,13,38,15);
        } else if(role==Role::Progress) {
            for(int i=0;i<8;++i) { p.save(); p.translate(36,35); p.rotate(i*45); p.setOpacity(.25+i*.1); p.setPen(QPen(c.accent,2,Qt::SolidLine,Qt::RoundCap)); p.drawLine(0,-3,0,-9); p.restore(); }
        }
        break;
    }
    case Role::Text:
        p.setPen(QPen(c.outline,5,Qt::SolidLine,Qt::RoundCap)); p.drawLine(24,5,24,43); p.drawLine(14,7,34,7); p.drawLine(14,41,34,41);
        p.setPen(QPen(c.fill,2,Qt::SolidLine,Qt::RoundCap)); p.drawLine(24,5,24,43); p.drawLine(14,7,34,7); p.drawLine(14,41,34,41);
        p.setPen(QPen(c.outline,1.4)); p.setBrush(c.accent); p.drawEllipse(QPointF(24,24),4,4); break;
    case Role::Busy:
        p.setBrush(Qt::NoBrush); p.setPen(QPen(c.outline,2)); p.drawEllipse(QRectF(5,5,38,38));
        for(int i=0;i<12;++i) { p.save(); p.translate(24,24); p.rotate(i*30); p.setOpacity(.25+i*.065); p.setPen(QPen(c.accent,4,Qt::SolidLine,Qt::RoundCap)); p.drawLine(0,-12,0,-19); p.restore(); }
        p.setPen(Qt::NoPen); p.setBrush(c.fill); p.drawEllipse(QPointF(24,24),2,2); break;
    case Role::Link: case Role::Grab: case Role::Grabbing: {
        const auto hand=role==Role::Grabbing
            ? polygon({{9,24},{14,16},{19,15},{24,19},{28,17},{34,21},{41,28},{41,36},{35,45},{17,44},{10,36}})
            : polygon({{12,25},{7,21},{4,24},{6,30},{16,44},{34,45},{42,39},{43,26},{40,22},{36,24},{35,18},{31,16},{28,19},{27,13},{23,11},{20,14},{20,6},{16,4},{13,7}});
        outline(p,hand,c); p.setPen(QPen(c.accent,2,Qt::SolidLine,Qt::RoundCap));
        if(role==Role::Grabbing){p.drawLine(16,28,23,24);p.drawLine(23,24,31,26);}
        else {p.drawLine(16,24,16,9);p.drawLine(24,23,24,16);p.drawLine(32,25,32,21);}
        break;
    }
    case Role::Diagonal:
        p.setPen(QPen(c.outline,6,Qt::SolidLine,Qt::RoundCap)); p.drawLine(10,38,38,10);
        p.setPen(QPen(c.fill,2.4,Qt::SolidLine,Qt::RoundCap)); p.drawLine(10,38,38,10);
        p.setPen(QPen(c.accent,2.2,Qt::SolidLine,Qt::RoundJoin)); p.drawPolyline(QPolygonF{{10,26},{10,38},{22,38}}); p.drawPolyline(QPolygonF{{26,10},{38,10},{38,22}});
        p.setBrush(c.accent); p.setPen(QPen(c.outline,1)); p.drawEllipse(QPointF(24,24),3,3); break;
    case Role::Crosshair:
        p.setPen(QPen(c.outline,5));p.drawLine(24,2,24,46);p.drawLine(2,24,46,24);
        p.setPen(QPen(c.fill,2));p.drawLine(24,2,24,46);p.drawLine(2,24,46,24);
        p.setBrush(Qt::NoBrush);p.setPen(QPen(c.fill,2.5));p.drawEllipse(QRectF(10,10,28,28));p.setPen(QPen(c.accent,2));p.drawEllipse(QRectF(10,10,28,28));
        p.setPen(Qt::NoPen);p.setBrush(c.accent);p.drawEllipse(QPointF(24,24),4,4);break;
    case Role::Forbidden:
        p.setBrush(Qt::NoBrush);p.setPen(QPen(c.outline,6));p.drawEllipse(QRectF(4,4,40,40));p.setPen(QPen(c.accent,3.2));p.drawEllipse(QRectF(4,4,40,40));
        p.setPen(QPen(c.outline,7,Qt::SolidLine,Qt::RoundCap));p.drawLine(12,12,36,36);p.setPen(QPen(c.fill,2.5,Qt::SolidLine,Qt::RoundCap));p.drawLine(12,12,36,36);break;
    case Role::Move:
        p.setPen(QPen(c.outline,5,Qt::SolidLine,Qt::RoundCap));p.drawLine(24,8,24,40);p.drawLine(8,24,40,24);
        p.setPen(QPen(c.fill,2,Qt::SolidLine,Qt::RoundCap));p.drawLine(24,8,24,40);p.drawLine(8,24,40,24);
        for(const auto& path:{polygon({{24,3},{18,12},{30,12}}),polygon({{24,45},{18,36},{30,36}}),polygon({{3,24},{12,18},{12,30}}),polygon({{45,24},{36,18},{36,30}})}){p.setPen(QPen(c.outline,1.2));p.setBrush(c.accent);p.drawPath(path);}
        p.setPen(QPen(c.outline,1));p.setBrush(c.fill);p.drawEllipse(QPointF(24,24),4,4);break;
    case Role::Horizontal: case Role::Vertical: {
        const bool h=role==Role::Horizontal; p.setPen(QPen(c.outline,5,Qt::SolidLine,Qt::RoundCap));
        if(h)p.drawLine(6,24,42,24);else p.drawLine(24,6,24,42);
        p.setPen(QPen(c.fill,2,Qt::SolidLine,Qt::RoundCap));if(h)p.drawLine(6,24,42,24);else p.drawLine(24,6,24,42);
        outline(p,h?polygon({{3,24},{12,17},{12,31}}):polygon({{24,3},{17,12},{31,12}}),c);
        outline(p,h?polygon({{45,24},{36,17},{36,31}}):polygon({{24,45},{17,36},{31,36}}),c);break;
    }
    case Role::Native: break;
    }
}
QPoint hotspot(Role role){if(role==Role::Arrow||role==Role::Help||role==Role::Progress)return {5,4};if(role==Role::Link)return {16,8};return {24,24};}
Role roleForId(const QString& id)
{
    if(id=="arrow")return Role::Arrow;
    if(id=="text")return Role::Text;
    if(id=="busy")return Role::Busy;
    if(id=="link")return Role::Link;
    if(id=="resize-diagonal")return Role::Diagonal;
    if(id=="precision")return Role::Crosshair;
    if(id=="forbidden")return Role::Forbidden;
    if(id=="move")return Role::Move;
    if(id=="grab")return Role::Grab;
    if(id=="grabbing")return Role::Grabbing;
    if(id=="help")return Role::Help;
    if(id=="resize-horizontal")return Role::Horizontal;
    if(id=="resize-vertical")return Role::Vertical;
    if(id=="progress")return Role::Progress;
    return Role::Native;
}
QCursor render(const Palette& c,Role role,int size)
{
    const qreal dpr=QGuiApplication::primaryScreen()?QGuiApplication::primaryScreen()->devicePixelRatio():1.0;
    QPixmap pix(qMax(1,qRound(size*dpr)),qMax(1,qRound(size*dpr)));pix.setDevicePixelRatio(dpr);pix.fill(Qt::transparent);
    QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing,true);p.scale(static_cast<qreal>(size)/48.0,static_cast<qreal>(size)/48.0);draw(p,c,role);p.end();
    const QPoint h=hotspot(role);return QCursor(pix,qRound(h.x()*static_cast<qreal>(size)/48.0),qRound(h.y()*static_cast<qreal>(size)/48.0));
}
class CursorFilter final:public QObject{
public:
    explicit CursorFilter(QObject* parent):QObject(parent){}
    void apply(const QString& id,int size){theme_=hasCursorTheme(id)?id:QStringLiteral("Nexus");size_=std::clamp(size,16,64);for(QWidget* w:QApplication::allWidgets())applyWidget(w);}
protected:
    bool eventFilter(QObject* watched,QEvent* event) override{
        auto* w=qobject_cast<QWidget*>(watched);
        if(event->type()==QEvent::ChildAdded&&w){auto* child=qobject_cast<QWidget*>(static_cast<QChildEvent*>(event)->child());if(child){QPointer<QWidget> safe(child);QTimer::singleShot(0,this,[this,safe]{if(safe)applyWidget(safe);});}}
        if(w&&!applying_){
            if(event->type()==QEvent::CursorChange){const auto shape=w->cursor().shape();if(shape!=Qt::BitmapCursor)w->setProperty("dak.cursor.originalShape",static_cast<int>(shape));applyWidget(w);}
            else if(event->type()==QEvent::Show||event->type()==QEvent::Polish||event->type()==QEvent::EnabledChange)applyWidget(w);
        }
        return QObject::eventFilter(watched,event);
    }
private:
    void applyWidget(QWidget* w){
        if(!w)return;QVariant original=w->property("dak.cursor.originalShape");
        if(!original.isValid()){auto shape=w->cursor().shape();if(shape==Qt::BitmapCursor)shape=Qt::ArrowCursor;original=static_cast<int>(shape);w->setProperty("dak.cursor.originalShape",original);}
        auto shape=static_cast<Qt::CursorShape>(original.toInt());
        if(auto* button=qobject_cast<QAbstractButton*>(w))shape=button->isEnabled()?Qt::PointingHandCursor:Qt::ForbiddenCursor;
        else if(qobject_cast<QComboBox*>(w))shape=w->isEnabled()?Qt::PointingHandCursor:Qt::ForbiddenCursor;
        const Role role=roleFor(shape);if(role==Role::Native)return;
        applying_=true;w->setCursor(cursorForShape(theme_,shape,size_));applying_=false;
    }
    QString theme_=QStringLiteral("Nexus");int size_=24;bool applying_=false;
};
QPointer<CursorFilter> activeFilter;
}
QStringList cursorThemeNames(){QStringList names;for(const auto& p:palettes())names.append(QString::fromLatin1(p.id));return names;}
bool hasCursorTheme(const QString& id){for(const auto& p:palettes())if(id==QLatin1String(p.id))return true;return false;}
QCursor cursorForShape(const QString& id,Qt::CursorShape shape,int size){const Role role=roleFor(shape);if(role==Role::Native)return QCursor(shape);return render(paletteFor(id),role,std::clamp(size,16,64));}
QCursor cursorForRole(const QString& id,const QString& roleId,int size){const Role role=roleForId(roleId);if(role==Role::Native)return QCursor(Qt::ArrowCursor);return render(paletteFor(id),role,std::clamp(size,16,64));}
void applyCursorTheme(const QString& id,int size){if(!qApp)return;if(!activeFilter){activeFilter=new CursorFilter(qApp);qApp->installEventFilter(activeFilter);}activeFilter->apply(id,size);}
}
