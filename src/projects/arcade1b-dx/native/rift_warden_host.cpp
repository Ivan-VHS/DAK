#include "dak/rift_warden/rift_warden.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QFocusEvent>
#include <QFont>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <cstring>
namespace {
constexpr qint64 TickNs=1000000000LL/DAK_RIFT_WARDEN_TICK_HZ;
QString stageText(uint32_t s){switch(s){case DAK_RIFT_WARDEN_GATEKEEPER:return "THE GATEKEEPER";case DAK_RIFT_WARDEN_ASHEN_KNIGHT:return "THE ASHEN KNIGHT";default:return "THE RIFTBOUND";}}
QString attackText(uint32_t a){switch(a){case DAK_RIFT_WARDEN_ATTACK_SLASH:return "CROSS SLASH";case DAK_RIFT_WARDEN_ATTACK_OVERHEAD:return "OVERHEAD CLEAVE";case DAK_RIFT_WARDEN_ATTACK_THRUST:return "LANCE THRUST";case DAK_RIFT_WARDEN_ATTACK_SWEEP:return "IRON SWEEP";default:return "WATCH THE WARDEN";}}
class WardenWindow final:public QWidget{
public:
 WardenWindow(){setWindowTitle("RIFT WARDEN — The Old Stone Arena");setMinimumSize(960,640);resize(1280,800);setFocusPolicy(Qt::StrongFocus);resetGame();timer_.setTimerType(Qt::PreciseTimer);connect(&timer_,&QTimer::timeout,this,[this]{advance();});clock_.start();timer_.start(8);}
protected:
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),QColor(15,19,18));
  const QRectF bounds=QRectF(rect()).adjusted(18,18,-18,-18);drawBackground(p,bounds);
  const QRectF top(bounds.left(),bounds.top(),bounds.width(),116),arena(bounds.left(),bounds.top()+132,bounds.width(),bounds.height()-264),foot(bounds.left(),bounds.bottom()-104,bounds.width(),84);
  drawHud(p,top);drawArena(p,arena);drawFooter(p,foot);
  if(paused_)overlay(p,arena,"THE BELL IS SILENT","P TO RETURN TO THE DUEL  ·  R TO BEGIN AGAIN");
  else if(state_.outcome==DAK_RIFT_WARDEN_WON)overlay(p,arena,"THE WARDEN HAS FALLEN","THE OLD GATE OPENS  ·  R TO FIGHT AGAIN");
  else if(state_.outcome==DAK_RIFT_WARDEN_LOST)overlay(p,arena,"THE ARENA CLAIMS ANOTHER","R TO RISE AND TRY AGAIN");
 }
 void keyPressEvent(QKeyEvent*e)override{
  if(e->isAutoRepeat()){e->accept();return;}
  switch(e->key()){
   case Qt::Key_W:up_=true;break;case Qt::Key_S:down_=true;break;case Qt::Key_A:left_=true;break;case Qt::Key_D:right_=true;break;
   case Qt::Key_L:block_=true;break;case Qt::Key_J:pressed_|=DAK_RIFT_WARDEN_LIGHT_ATTACK;break;case Qt::Key_K:pressed_|=DAK_RIFT_WARDEN_HEAVY_ATTACK;break;
   case Qt::Key_I:pressed_|=DAK_RIFT_WARDEN_PARRY;break;case Qt::Key_Space:pressed_|=DAK_RIFT_WARDEN_DODGE;break;
   case Qt::Key_1:weapon(DAK_RIFT_WARDEN_SWORD);break;case Qt::Key_2:weapon(DAK_RIFT_WARDEN_AXE);break;
   case Qt::Key_3:weapon(DAK_RIFT_WARDEN_MACE);break;case Qt::Key_4:weapon(DAK_RIFT_WARDEN_SPEAR);break;
   case Qt::Key_P:paused_=!paused_;pressed_=0U;update();break;case Qt::Key_R:resetGame();break;
   default:QWidget::keyPressEvent(e);return;
  }e->accept();
 }
 void keyReleaseEvent(QKeyEvent*e)override{
  if(!e->isAutoRepeat()){switch(e->key()){case Qt::Key_W:up_=false;break;case Qt::Key_S:down_=false;break;case Qt::Key_A:left_=false;break;case Qt::Key_D:right_=false;break;case Qt::Key_L:block_=false;break;default:QWidget::keyReleaseEvent(e);return;}e->accept();return;}QWidget::keyReleaseEvent(e);
 }
 void focusOutEvent(QFocusEvent*e)override{up_=down_=left_=right_=block_=false;pressed_=0U;QWidget::focusOutEvent(e);}
private:
 void resetGame(){(void)dak_rift_warden_state_init(&state_,DAK_RIFT_WARDEN_SWORD,UINT64_C(0xD4A71C5EED));accumulator_=0;pressed_=0;paused_=false;up_=down_=left_=right_=block_=false;setFocus();update();}
 void weapon(DakRiftWardenWeapon w){(void)dak_rift_warden_set_weapon(&state_,w);update();}
 void advance(){qint64 dt=clock_.nsecsElapsed();clock_.restart();if(paused_||state_.outcome!=DAK_RIFT_WARDEN_RUNNING){accumulator_=0;update();return;}accumulator_+=std::min<qint64>(dt,250000000);unsigned n=0;while(accumulator_>=TickNs&&n<12U){DakRiftWardenInput in{};in.pressed=pressed_;in.held=block_?DAK_RIFT_WARDEN_BLOCK:0U;in.move_x=(int16_t)((right_?1000:0)-(left_?1000:0));in.move_y=(int16_t)((down_?1000:0)-(up_?1000:0));in.dt_ticks=1;pressed_=0;(void)dak_rift_warden_step(&state_,&in);accumulator_-=TickNs;++n;}if(n==12U&&accumulator_>TickNs*4)accumulator_=0;update();}
 void drawBackground(QPainter&p,const QRectF&r){p.fillRect(r,QColor(24,31,28));p.setPen(QPen(QColor(129,116,87,40),2));for(int x=(int)r.left();x<r.right();x+=44)p.drawLine(x,(int)r.top(),x,(int)r.bottom());for(int y=(int)r.top();y<r.bottom();y+=44)p.drawLine((int)r.left(),y,(int)r.right(),y);p.setPen(Qt::NoPen);p.setBrush(QColor(116,64,37,40));p.drawEllipse(r.center(),r.width()*.42,r.height()*.65);}
 void bar(QPainter&p,QRectF r,double f,QColor c,const QString&label){p.setPen(Qt::NoPen);p.setBrush(QColor(6,9,9));p.drawRoundedRect(r,4,4);r.adjust(2,2,-2,-2);r.setWidth(r.width()*std::clamp(f,0.0,1.0));p.setBrush(c);p.drawRoundedRect(r,3,3);p.setPen(QColor(219,204,174));p.setFont(QFont("Georgia",8,QFont::Bold));p.drawText(r.left(),r.top()-5,label);}
 void drawHud(QPainter&p,const QRectF&r){
  p.setPen(QColor(237,222,189));p.setFont(QFont("Georgia",24,QFont::Bold));p.drawText(r.left()+20,r.top()+34,"RIFT WARDEN");
  p.setPen(QColor(170,150,116));p.setFont(QFont("Georgia",9));p.drawText(r.left()+23,r.top()+58,"THE OLD STONE ARENA  ·  IRON, OATHS AND BAD OMENS");
  bar(p,QRectF(r.left()+24,r.top()+91,235,12),(double)state_.player_hp/1000.0,QColor(166,62,49),"VIGOUR");
  bar(p,QRectF(r.left()+279,r.top()+91,195,12),(double)state_.player_stamina/1000.0,QColor(189,153,76),"STAMINA");
  QRectF boss(r.right()-375,r.top()+17,350,82);p.setPen(QColor(224,205,166));p.setFont(QFont("Georgia",12,QFont::Bold));p.drawText(boss,Qt::AlignRight|Qt::AlignTop,stageText(state_.boss_stage));
  bar(p,QRectF(boss.left()+40,boss.top()+38,boss.width()-40,14),(double)state_.boss_hp/1200.0,QColor(135,44,39),"WARDEN");
  p.setPen(QColor(186,161,119));p.setFont(QFont("Georgia",8));p.drawText(boss.left(),boss.top()+77,QString("POSTURE  %1 / 1000").arg(state_.boss_posture));
 }
 void drawArena(QPainter&p,const QRectF&r){
  QPointF c=r.center();double rad=std::min(r.width()*.38,r.height()*.44),scale=rad/58.0;
  p.setPen(QPen(QColor(148,129,94,190),5));p.setBrush(QColor(58,61,52));p.drawEllipse(c,rad,rad);
  p.setPen(QPen(QColor(176,153,111,100),2,Qt::DashLine));p.setBrush(Qt::NoBrush);p.drawEllipse(c,rad*.78,rad*.78);
  for(int i=0;i<12;++i){double a=i*6.283185307179586/12.0;QPointF o(c.x()+std::cos(a)*rad*.95,c.y()+std::sin(a)*rad*.95),n(c.x()+std::cos(a)*rad*.72,c.y()+std::sin(a)*rad*.72);p.setPen(QPen(QColor(20,24,22,180),3));p.drawLine(n,o);}
  QPointF b(c.x()+state_.boss_x_q16*scale/65536.0,c.y()+state_.boss_y_q16*scale/65536.0);
  QPointF u(c.x()+state_.player_x_q16*scale/65536.0,c.y()+state_.player_y_q16*scale/65536.0);
  if(state_.boss_telegraph_ticks){QPointF f(state_.boss_facing_x_q16/65536.0,state_.boss_facing_y_q16/65536.0);p.setPen(QPen(QColor(208,57,45,230),5,Qt::DashLine));p.drawLine(b,b+f*rad*.55);p.setPen(QColor(234,150,115));p.setFont(QFont("Georgia",11,QFont::Bold));p.drawText(QRectF(c.x()-180,r.top()+8,360,25),Qt::AlignCenter,attackText(state_.boss_attack_kind)+QString("  ·  %1").arg(state_.boss_telegraph_ticks));}
  if(state_.boss_attack_active_ticks){p.setPen(QPen(QColor(237,65,43,220),4));p.drawEllipse(b,rad*.26,rad*.26);p.setPen(QColor(244,174,128));p.setFont(QFont("Georgia",10,QFont::Bold));p.drawText(QRectF(c.x()-100,r.top()+36,200,22),Qt::AlignCenter,"PARRY OR ROLL");}
  if(state_.boss_vulnerable_ticks){p.setPen(QPen(QColor(232,190,104,220),4));p.drawEllipse(b,32,32);p.setPen(QColor(235,212,157));p.setFont(QFont("Georgia",9,QFont::Bold));p.drawText(QRectF(b.x()-95,b.y()-51,190,18),Qt::AlignCenter,"WARDEN EXPOSED");}
  drawKnight(p,b,true);drawKnight(p,u,false);
  p.setPen(QColor(184,166,132));p.setFont(QFont("Georgia",8));p.drawText(r.left()+18,r.bottom()-12,"THE IRON CIRCLE  ·  NO WAY OUT");
 }
 void drawKnight(QPainter&p,QPointF c,bool boss){
  p.save();QColor armor=boss?QColor(83,82,72):QColor(111,116,96),trim=boss?QColor(167,126,79):QColor(198,174,123);
  QPainterPath body;body.moveTo(c.x()-15,c.y()-12);body.lineTo(c.x()-11,c.y()-29);body.lineTo(c.x()+11,c.y()-29);body.lineTo(c.x()+16,c.y()-10);body.lineTo(c.x()+12,c.y()+17);body.lineTo(c.x()-12,c.y()+17);body.closeSubpath();
  p.setPen(QPen(QColor(15,18,16),3));p.setBrush(armor);p.drawPath(body);p.setBrush(QColor(42,43,37));p.drawEllipse(QPointF(c.x(),c.y()-34),10,11);
  p.setPen(QPen(trim,3));p.drawLine(QPointF(c.x()-8,c.y()-15),QPointF(c.x()+8,c.y()-15));
  p.setPen(QPen(QColor(24,25,22),5));p.drawLine(QPointF(c.x()+13,c.y()-7),QPointF(c.x()+28,c.y()+16));
  p.setPen(QPen(trim,boss?5:3));p.drawLine(QPointF(c.x()+28,c.y()+16),QPointF(c.x()+38,c.y()+38));
  if(!boss&&state_.dodge_ticks){p.setPen(QPen(QColor(222,210,174,150),2,Qt::DashLine));p.setBrush(Qt::NoBrush);p.drawEllipse(c,24,24);}
  p.restore();
 }
 void drawFooter(QPainter&p,const QRectF&r){p.setPen(QPen(QColor(145,121,82,140),1));p.setBrush(QColor(17,22,20));p.drawRoundedRect(r,12,12);p.setPen(QColor(225,210,178));p.setFont(QFont("Georgia",9,QFont::Bold));p.drawText(r.adjusted(10,7,-10,-r.height()/2),Qt::AlignCenter,"WASD MOVE   J LIGHT   K HEAVY   L GUARD   I PARRY   SPACE DODGE");p.setPen(QColor(168,148,113));p.setFont(QFont("Georgia",8));p.drawText(r.adjusted(10,r.height()/2,-10,-7),Qt::AlignCenter,"1 SWORD   2 AXE   3 MACE   4 SPEAR       P PAUSE   R RESTART");}
 void overlay(QPainter&p,const QRectF&r,const QString&title,const QString&detail){p.fillRect(r,QColor(4,6,6,190));QRectF card(r.center().x()-250,r.center().y()-70,500,140);p.setPen(QPen(QColor(168,133,83,210),2));p.setBrush(QColor(23,27,24));p.drawRoundedRect(card,15,15);p.setPen(QColor(237,218,179));p.setFont(QFont("Georgia",21,QFont::Bold));p.drawText(card.adjusted(14,20,-14,-62),Qt::AlignCenter,title);p.setPen(QColor(187,163,124));p.setFont(QFont("Georgia",9));p.drawText(card.adjusted(14,78,-14,-20),Qt::AlignCenter,detail);}
 DakRiftWardenState state_{};QTimer timer_;QElapsedTimer clock_;qint64 accumulator_=0;uint32_t pressed_=0;bool paused_=false,up_=false,down_=false,left_=false,right_=false,block_=false;
};
int selfTest(){DakRiftWardenState s{};DakRiftWardenInput in{};uint64_t digest=0;if(dak_rift_warden_state_init(&s,DAK_RIFT_WARDEN_SWORD,0xD4A71C5EEDULL)!=DAK_RIFT_WARDEN_OK)return 1;for(uint32_t t=0;t<1800U;++t){in.pressed=0;in.held=0;in.move_x=t%180U<90U?550:-550;in.move_y=t%240U<120U?-250:250;if(t%54U==0U)in.pressed|=DAK_RIFT_WARDEN_LIGHT_ATTACK;if(t%180U==0U)in.pressed|=DAK_RIFT_WARDEN_DODGE;if(t%121U<18U)in.held|=DAK_RIFT_WARDEN_BLOCK;if(t%97U==0U)in.pressed|=DAK_RIFT_WARDEN_PARRY;in.dt_ticks=1;if(s.outcome!=DAK_RIFT_WARDEN_RUNNING&&dak_rift_warden_state_init(&s,DAK_RIFT_WARDEN_SWORD,0xD4A71C5EEDULL+t)!=DAK_RIFT_WARDEN_OK)return 2;if(dak_rift_warden_step(&s,&in)!=DAK_RIFT_WARDEN_OK)return 3;}return dak_rift_warden_state_digest(&s,&digest)==DAK_RIFT_WARDEN_OK&&digest!=0U?0:4;}
}
int main(int argc,char**argv){if(argc>1&&std::strcmp(argv[1],"--self-test")==0)return selfTest();QApplication app(argc,argv);WardenWindow w;w.show();return app.exec();}
