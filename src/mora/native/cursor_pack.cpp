#include "cursor_pack.h"

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QFont>
#include <QLineEdit>
#include <QList>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>
#include <QPolygonF>
#include <QRect>
#include <QScrollBar>
#include <QSlider>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QTimer>
#include <QVariant>
#include <QWidget>
#include <algorithm>
#include <cmath>

namespace DakCursorPack {
namespace {
const QColor ink("#0D0D0D"), white("#FFFFFF"), yellow("#FFD600");

void stroke(QPainter& p, QPointF a, QPointF b, QColor color = white, qreal width = 2.2)
{
    p.setPen(QPen(ink, width + 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(a, b);
    p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(a, b);
}
void ring(QPainter& p, QRectF rect, QColor color = white, qreal width = 2.2)
{
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, width + 3.0, Qt::SolidLine, Qt::RoundCap));
    p.drawEllipse(rect);
    p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap));
    p.drawEllipse(rect);
}
void arrow(QPainter& p)
{
    QPolygonF shape;
    shape << QPointF(4,3) << QPointF(4,25) << QPointF(10,19)
          << QPointF(15,29) << QPointF(19,27) << QPointF(14,17) << QPointF(24,17);
    p.save(); p.translate(1,1); p.setPen(Qt::NoPen); p.setBrush(ink);
    p.drawPolygon(shape); p.restore();
    p.setPen(QPen(ink,1.7)); p.setBrush(white); p.drawPolygon(shape);
    p.setPen(Qt::NoPen); p.setBrush(yellow); p.drawEllipse(QPointF(6.5,6.5),2,2);
}
void arrowLine(QPainter& p, QPointF a, QPointF b, QColor accent = yellow)
{
    stroke(p,a,b);
    const QPointF d = b-a;
    const qreal length = std::hypot(d.x(),d.y());
    if (length < 1) return;
    const QPointF u(d.x()/length,d.y()/length), n(-u.y(),u.x());
    stroke(p,b,b-u*5+n*4,accent,2.0);
    stroke(p,b,b-u*5-n*4,white,2.0);
}
void spinner(QPainter& p, int frame, bool progress)
{
    for (int i=0;i<12;++i) {
        const qreal angle=(i*30.0+frame*30.0-90.0)*3.14159265358979323846/180.0;
        const QPointF a(16+std::cos(angle)*6.5,16+std::sin(angle)*6.5);
        const QPointF b(16+std::cos(angle)*12,16+std::sin(angle)*12);
        const int distance=(i-frame%12+12)%12;
        QColor tone=progress?white:yellow;
        tone.setAlpha(std::max(55,255-distance*17));
        stroke(p,a,b,tone,2.1);
    }
    ring(p,QRectF(13.8,13.8,4.4,4.4),yellow,1.2);
}
void draw(Kind kind, QPainter& p, int frame)
{
    switch(kind) {
    case Kind::Arrow: arrow(p); break;
    case Kind::Text:
        stroke(p,{16,4},{16,28},white,3);
        stroke(p,{7,4},{25,4},white,3);
        stroke(p,{7,28},{25,28},white,3);
        ring(p,QRectF(13.2,13.2,5.6,5.6),yellow,1.4); break;
    case Kind::Busy: spinner(p,frame,false); break;
    case Kind::Wait: {
        stroke(p,{8,4},{24,4}); stroke(p,{8,28},{24,28});
        stroke(p,{10,5},{22,15}); stroke(p,{22,15},{10,27});
        QPolygonF sand; sand<<QPointF(13,10)<<QPointF(19,10)<<QPointF(16,14);
        p.setPen(Qt::NoPen); p.setBrush(yellow); p.drawPolygon(sand);
        QPolygonF base; base<<QPointF(11,24)<<QPointF(21,24)<<QPointF(16,18);
        p.setBrush(white); p.drawPolygon(base); break;
    }
    case Kind::ResizeHorizontal:
        arrowLine(p,{4,16},{28,16}); stroke(p,{4,16},{10,10},yellow);
        stroke(p,{4,16},{10,22},white); break;
    case Kind::ResizeVertical:
        arrowLine(p,{16,4},{16,28}); stroke(p,{16,4},{10,10},yellow);
        stroke(p,{16,4},{22,10},white); break;
    case Kind::ResizeDiagonalNWSE:
        arrowLine(p,{4,4},{28,28}); arrowLine(p,{28,28},{4,4},white); break;
    case Kind::ResizeDiagonalNESW:
        arrowLine(p,{4,28},{28,4}); arrowLine(p,{28,4},{4,28},white); break;
    case Kind::Move:
        arrowLine(p,{16,16},{16,3}); arrowLine(p,{16,16},{16,29});
        arrowLine(p,{16,16},{3,16}); arrowLine(p,{16,16},{29,16}); break;
    case Kind::Grab: {
        QPainterPath hand; hand.moveTo(8,28); hand.lineTo(7,19);
        hand.cubicTo(6.5,15,11,14,13,18); hand.lineTo(13,8);
        hand.cubicTo(13,4,19,4,19,8); hand.lineTo(19,16); hand.lineTo(21,13);
        hand.cubicTo(23,10,27,12,26,16); hand.lineTo(27,17);
        hand.cubicTo(29,14,32,16,30,20); hand.lineTo(27,27);
        hand.cubicTo(26,30,23,31,20,31); hand.lineTo(13,31); hand.closeSubpath();
        p.setPen(QPen(ink,3.5,Qt::SolidLine,Qt::RoundJoin)); p.setBrush(white); p.drawPath(hand);
        stroke(p,{14,22},{14,27},yellow,1.8); break;
    }
    case Kind::Precision:
        stroke(p,{16,2},{16,30}); stroke(p,{2,16},{30,16});
        ring(p,QRectF(7,7,18,18)); ring(p,QRectF(12.5,12.5,7,7),yellow,1.8);
        p.setPen(Qt::NoPen); p.setBrush(yellow); p.drawEllipse(QPointF(16,16),1.8,1.8); break;
    case Kind::Forbidden:
        ring(p,QRectF(4,4,24,24),yellow,3.2);
        stroke(p,{8.5,8.5},{23.5,23.5},white,3);
        stroke(p,{8.5,8.5},{23.5,23.5},yellow,1.25); break;
    case Kind::Link:
        p.save(); p.translate(16,16); p.rotate(-42);
        ring(p,QRectF(-11,-5,13,10)); ring(p,QRectF(-1,-5,13,10),yellow);
        stroke(p,{-3,0},{3,0},white,2.4); p.restore(); break;
    case Kind::Help:
        arrow(p); ring(p,QRectF(17,16,12,12),yellow,1.8);
        p.setPen(QPen(ink,1.2)); p.setFont(QFont("Sans Serif",7,QFont::Bold));
        p.drawText(QRectF(18,16.2,10,11),Qt::AlignCenter,"?"); break;
    case Kind::Select:
        p.setPen(QPen(ink,3.5,Qt::DashLine,Qt::SquareCap)); p.drawRect(QRectF(5,5,22,22));
        p.setPen(QPen(white,1.5,Qt::DashLine,Qt::SquareCap)); p.drawRect(QRectF(5,5,22,22));
        p.setPen(Qt::NoPen); p.setBrush(yellow);
        for(const QPointF& pt : {QPointF(5,5),QPointF(27,5),QPointF(5,27),QPointF(27,27)})
            p.drawRect(QRectF(pt.x()-1.5,pt.y()-1.5,3,3));
        break;
    case Kind::Progress:
        p.setBrush(Qt::NoBrush); p.setPen(QPen(ink,5,Qt::SolidLine,Qt::RoundCap));
        p.drawArc(QRectF(4.5,4.5,23,23),35*16,285*16);
        p.setPen(QPen(white,2.2,Qt::SolidLine,Qt::RoundCap));
        p.drawArc(QRectF(4.5,4.5,23,23),35*16,285*16);
        p.setPen(QPen(yellow,3,Qt::SolidLine,Qt::RoundCap));
        p.drawArc(QRectF(4.5,4.5,23,23),(35+(frame%12)*30)*16,90*16);
        ring(p,QRectF(13.2,13.2,5.6,5.6),yellow,1.3); break;
    case Kind::Count: arrow(p); break;
    }
}
QPoint hotSpot(Kind kind) {
    return (kind==Kind::Arrow || kind==Kind::Help) ? QPoint(4,3) : QPoint(16,16);
}
Kind fromShape(Qt::CursorShape shape)
{
    switch(shape) {
    case Qt::IBeamCursor: return Kind::Text;
    case Qt::BusyCursor: return Kind::Busy;
    case Qt::WaitCursor: return Kind::Wait;
    case Qt::SizeHorCursor: case Qt::SplitHCursor: return Kind::ResizeHorizontal;
    case Qt::SizeVerCursor: case Qt::SplitVCursor: return Kind::ResizeVertical;
    case Qt::SizeFDiagCursor: return Kind::ResizeDiagonalNWSE;
    case Qt::SizeBDiagCursor: return Kind::ResizeDiagonalNESW;
    case Qt::SizeAllCursor: return Kind::Move;
    case Qt::OpenHandCursor: case Qt::ClosedHandCursor: return Kind::Grab;
    case Qt::CrossCursor: return Kind::Precision;
    case Qt::ForbiddenCursor: return Kind::Forbidden;
    case Qt::PointingHandCursor: return Kind::Link;
    case Qt::WhatsThisCursor: return Kind::Help;
    case Qt::DragMoveCursor: case Qt::DragCopyCursor: return Kind::Select;
    default: return Kind::Arrow;
    }
}
QTimer* animationTimer()
{
    static QPointer<QTimer> timer;
    if(!timer) {
        auto* app=qobject_cast<QApplication*>(QCoreApplication::instance());
        if(!app) return nullptr;
        timer=new QTimer(app); timer->setInterval(120);
        QObject::connect(timer,&QTimer::timeout,app,[](){
            static int frame=0; frame=(frame+1)%12;
            for(QWidget* widget : QApplication::allWidgets()) {
                if(!widget || !widget->property("dakCursorAnimated").toBool()) continue;
                const int raw=widget->property("dakCursorKind").toInt();
                const int size=widget->property("dakCursorSize").toInt();
                if(raw>=0 && raw<static_cast<int>(Kind::Count))
                    widget->setCursor(createCursor(static_cast<Kind>(raw),size,frame));
            }
        });
    }
    return timer;
}
}

QCursor createCursor(Kind kind,int size,int frame)
{
    const int px=std::max(24,std::min(64,size));
    const qreal scale=static_cast<qreal>(px)/32.0;
    QPixmap pixmap(px,px); pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap); painter.setRenderHint(QPainter::Antialiasing,true);
    painter.setRenderHint(QPainter::TextAntialiasing,true); painter.scale(scale,scale);
    draw(kind,painter,frame); painter.end();
    const QPoint spot=hotSpot(kind);
    return QCursor(pixmap,std::max(0,std::min(px-1,qRound(spot.x()*scale))),
                   std::max(0,std::min(px-1,qRound(spot.y()*scale))));
}

Kind kindForWidget(const QWidget* widget)
{
    if(!widget) return Kind::Arrow;
    if(qobject_cast<const QAbstractButton*>(widget) || qobject_cast<const QComboBox*>(widget))
        return widget->isEnabled() ? Kind::Link : Kind::Forbidden;
    const QVariant retained=widget->property("dakCursorKind");
    if(retained.isValid()) {
        const int raw=retained.toInt();
        if(raw>=0 && raw<static_cast<int>(Kind::Count)) return static_cast<Kind>(raw);
    }
    if(qobject_cast<const QLineEdit*>(widget) || qobject_cast<const QTextEdit*>(widget)
       || qobject_cast<const QPlainTextEdit*>(widget)) return Kind::Text;
    if(qobject_cast<const QSlider*>(widget)) return Kind::ResizeHorizontal;
    if(qobject_cast<const QScrollBar*>(widget)) return Kind::ResizeVertical;
    return fromShape(widget->cursor().shape());
}

void setCursor(QWidget* widget,Kind kind,int size,bool animated)
{
    if(!widget) return;
    const int px=std::max(24,std::min(64,size));
    widget->setProperty("dakCursorKind",static_cast<int>(kind));
    widget->setProperty("dakCursorSize",px);
    widget->setProperty("dakCursorAnimated",animated && (kind==Kind::Busy || kind==Kind::Progress));
    widget->setCursor(createCursor(kind,px,0));
    QTimer* timer=animationTimer();
    if(timer && animated && (kind==Kind::Busy || kind==Kind::Progress)) timer->start();
}

void applyToWidget(QWidget* root,int size,bool enabled,bool animationsEnabled)
{
    if(!root) return;
    QList<QWidget*> widgets; widgets.append(root); widgets.append(root->findChildren<QWidget*>());
    bool hasAnimatedCursor = false;
    for(QWidget* widget : widgets) {
        if(!widget) continue;
        if(!enabled) {
            widget->setProperty("dakCursorAnimated",false);
            widget->setProperty("dakCursorKind",QVariant());
            widget->unsetCursor();
        } else {
            const Kind kind=kindForWidget(widget);
            const bool animate = animationsEnabled
                && (kind == Kind::Busy || kind == Kind::Progress);
            hasAnimatedCursor = hasAnimatedCursor || animate;
            setCursor(widget,kind,size,animate);
        }
    }
    QTimer* timer=animationTimer();
    if(timer) {
        if(enabled && hasAnimatedCursor) timer->start();
        else timer->stop();
    }
}

void applyToApplication(QApplication* app,int size,bool enabled,bool animationsEnabled)
{
    if(!app) return;
    const auto windows=app->topLevelWidgets();
    for(QWidget* window : windows) applyToWidget(window,size,enabled,animationsEnabled);
}

bool selfTest(QString* failure)
{
    auto fail=[failure](const QString& reason){ if(failure) *failure=reason; return false; };
    if(supportedCursorCount()!=16) return fail(QStringLiteral("Expected exactly 16 cursor states."));
    for(int i=0;i<supportedCursorCount();++i) {
        const QCursor cursor=createCursor(static_cast<Kind>(i),32,i%12);
        const QPixmap pixmap=cursor.pixmap();
        if(pixmap.isNull() || pixmap.width()!=32 || pixmap.height()!=32)
            return fail(QStringLiteral("A cursor did not render as a 32x32 pixmap."));
        if(!QRect(0,0,32,32).contains(cursor.hotSpot()))
            return fail(QStringLiteral("A cursor hotspot is outside its pixmap."));
    }
    return true;
}
int supportedCursorCount() { return static_cast<int>(Kind::Count); }
}
