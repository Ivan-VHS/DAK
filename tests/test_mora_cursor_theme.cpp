#include "cursor_theme.h"
#include <QApplication>
#include <QPixmap>
#include <QStringList>
#include <QVector>
#include <cstdio>
int main(int argc,char* argv[]){
    QApplication app(argc,argv);
    const QStringList themes=dak::mora::cursorThemeNames();
    const QStringList roles{"arrow","text","busy","link","resize-diagonal","precision","forbidden","move","grab","grabbing","help","resize-horizontal","resize-vertical","progress"};
    if(themes.size()!=16||roles.size()!=14||themes.front()!="Nexus"||themes.back()!="DAK Gold"||dak::mora::hasCursorTheme("unknown")){
        std::fprintf(stderr,"cursor catalog contract failed\n");return 1;
    }
    for(const QString& theme:themes)for(const QString& role:roles){
        const QCursor cursor=dak::mora::cursorForRole(theme,role,32);const QPixmap pix=cursor.pixmap();
        if(pix.isNull()){std::fprintf(stderr,"empty cursor: %s / %s\n",theme.toUtf8().constData(),role.toUtf8().constData());return 1;}
        const QPoint hot=cursor.hotSpot();
        const QSize logical(qRound(pix.width()/pix.devicePixelRatio()),qRound(pix.height()/pix.devicePixelRatio()));
        if(hot.x()<0||hot.y()<0||hot.x()>=logical.width()||hot.y()>=logical.height()){std::fprintf(stderr,"hotspot outside canvas\n");return 1;}
    }
    const QVector<Qt::CursorShape> qtRoles{Qt::ArrowCursor,Qt::IBeamCursor,Qt::WaitCursor,Qt::PointingHandCursor,Qt::SizeBDiagCursor,Qt::CrossCursor,Qt::ForbiddenCursor,Qt::SizeAllCursor,Qt::OpenHandCursor,Qt::ClosedHandCursor,Qt::WhatsThisCursor,Qt::SizeHorCursor,Qt::SizeVerCursor,Qt::BusyCursor};
    for(const auto role:qtRoles)if(dak::mora::cursorForShape("Nexus",role,24).pixmap().isNull()){
        std::fprintf(stderr,"Qt cursor role mapping failed\n");return 1;
    }
    std::puts("DAK Nexus cursor tests passed: 16 presets x 14 visual roles.");
    return 0;
}
