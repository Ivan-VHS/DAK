#include "cursor_theme.h"
#include <QApplication>
#include <QPixmap>
#include <QVector>
#include <cstdio>
int main(int argc,char* argv[]){
    QApplication app(argc,argv);
    const QStringList themes=dak::mora::cursorThemeNames();
    if(themes.size()!=16||themes.front()!="Nexus"||themes.back()!="DAK Gold"||dak::mora::hasCursorTheme("unknown")){std::fprintf(stderr,"cursor catalog failed\n");return 1;}
    const QVector<Qt::CursorShape> roles{Qt::ArrowCursor,Qt::IBeamCursor,Qt::WaitCursor,Qt::PointingHandCursor,Qt::SizeBDiagCursor,Qt::CrossCursor,Qt::ForbiddenCursor,Qt::SizeAllCursor,Qt::OpenHandCursor,Qt::ClosedHandCursor,Qt::WhatsThisCursor,Qt::SizeHorCursor,Qt::SizeVerCursor,Qt::BusyCursor};
    for(const QString& theme:themes)for(const auto role:roles){
        const QCursor cursor=dak::mora::cursorForShape(theme,role,32);const QPixmap pix=cursor.pixmap();
        if(pix.isNull()){std::fprintf(stderr,"empty cursor: %s\n",theme.toUtf8().constData());return 1;}
        const QPoint hot=cursor.hotSpot();const QSize logical=pix.size()/pix.devicePixelRatio();
        if(hot.x()<0||hot.y()<0||hot.x()>=logical.width()||hot.y()>=logical.height()){std::fprintf(stderr,"hotspot outside canvas\n");return 1;}
    }
    std::puts("DAK Nexus cursor tests passed: 16 presets x 14 roles.");return 0;
}
