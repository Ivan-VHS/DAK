// Potreby 0.4.0 — Ivan vs Mora, offline-first Duck fighting game.
// Recovered 0.2.0 presentation baseline, canonical two-fighter roster.
// C++20 / X11 host. The parallel Reaper source models the deterministic 60 Hz action engine.
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "offline_store.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <sys/types.h>
#include <unistd.h>

#ifndef POTREBY_VERSION
#define POTREBY_VERSION "0.4.0"
#endif

namespace potreby {
constexpr int SW=1280, SH=720;
using Clock=std::chrono::steady_clock;
struct Color{int r,g,b;};
enum class Passive{Ivan,Mora};
struct Fighter{
 const char* name; const char* alias; const char* archetype; const char* home;
 int hp,punch,kick,speed,guard; Color ink,accent; int sketch; Passive passive;
 const char* signature; const char* signatureName; int signatureDamage,signaturePriority; const char* mechanic; const char* desperation;
};
struct Arena{const char* name; const char* era; Color sky,ground,glow; const char* finisher;};
struct Move{
 std::string code,label; int damage,priority,kind;
 int inputCount=1; int spamPenalty=0; bool unblockable=false; bool fakeOut=false;
 bool lowAttack=false; bool evade=false;
};
struct Particle{float x,y,vx,vy,life; int kind;};
enum class Screen{Title,Select,Plan,Fight,Result,Training,Gallery};
enum class Mode{Arcade,Versus,Training};

// Canonical Potreby roster: exactly Ivan and Mora. Values are playtest
// baselines shared with the project manifest, not generated workbook rows.
const std::array<Fighter,2> FIGHTERS={{
 {"Ivan","THE YELLOW STANDARD","All-rounder / Counter boxer","Factory Yard",1000,68,82,7,100,{22,24,29},{255,230,0},0,Passive::Ivan,"PKP","YELLOW LINE",252,8,"Two-input links gain priority; clean rhythm routes reward timing","PGKPK"},
 {"Mora","THE VIOLET SHIFT","Trickster / Control specialist","Night Bridge",960,62,85,8,98,{34,28,52},{143,123,165},1,Passive::Mora,"KPGK","MORA SHIFT",268,9,"Signature evades low pressure; close guard reflects a measured counter","GPKKP"}
}};
const std::array<Arena,9> ARENAS={{
 {"FACTORY YARD","INDUSTRIAL / NIGHT",{18,22,28},{28,32,38},{255,230,0},"CRANE BREAK"},
 {"NIGHT BRIDGE","CITY / NIGHT",{18,24,40},{28,34,52},{143,123,165},"BRIDGE RUSH"},
 {"ARCADE HALL","CITY / INDOOR",{18,27,28},{31,43,43},{134,157,146},"ARCADE SHOCK"},
 {"HARBOR CRANE","HARBOR / DUSK",{30,38,46},{48,47,48},{255,185,92},"CARGO DROP"},
 {"UNDERGROUND RING","UNDERGROUND",{26,24,29},{40,36,42},{240,240,232},"RING OUT"},
 {"TOWER ROOFTOP","ROOFTOP / WIND",{27,32,48},{38,43,60},{255,230,0},"SKYLINE BREAK"},
 {"NEON DOCK","HARBOR / RAIN",{19,26,32},{31,40,45},{174,150,91},"DOCKSIDE IMPACT"},
 {"16-BIT ROOFTOP","ARCADE / NIGHT",{29,25,38},{43,38,52},{149,128,166},"PIXEL CRASH"},
 {"METRO DEPOT","METRO / LATE",{21,27,33},{34,40,46},{255,230,0},"LAST TRAIN"}
}};

class Game{
 Display* d=nullptr; Window w=0; GC gc=0; XFontStruct* font=nullptr; Atom wmDelete{};
 std::unordered_map<unsigned,unsigned long> colorCache;
 Screen screen=Screen::Title; Mode mode=Mode::Arcade;
 int p1=0,p2=1,arena=0; int round=1,cell=0,wins=0,losses=0,storyStage=0;
 int hp1=1000,hp2=960,roundStartHp1=1000,roundStartHp2=960; int roundStartP1X=360,roundStartP2X=920; bool p1Won=false,paused=false,player2Local=false;
 std::array<char,10> seq1{},seq2{}; int n1=0,n2=0;
 std::vector<Move> moves1,moves2; std::vector<Particle> particles; std::vector<std::string> log;
 bool burnNextP1=false,burnNextP2=false;
 int arenaDamageStage=0,p1X=360,p2X=920,cpuDifficulty=1;
 bool nightPreset=false;
 Clock::time_point last=Clock::now(),fightClock=Clock::now(),hitFreezeUntil{},slowMoUntil{};
 float anim=0,shake=0,hitFlash=0; std::string titleMessage; bool persistenceAvailable=true;
 std::filesystem::path savePath; offline::Profile profile{}; bool replayMode=false; offline::Replay activeReplay{}; unsigned seed=0x50545242u; std::mt19937 rng{seed};
 int W=SW,H=SH;
 unsigned long color(Color c){unsigned key=((unsigned)c.r<<16)|((unsigned)c.g<<8)|(unsigned)c.b;auto it=colorCache.find(key);if(it!=colorCache.end())return it->second;XColor xc;xc.red=(unsigned short)(c.r*257);xc.green=(unsigned short)(c.g*257);xc.blue=(unsigned short)(c.b*257);xc.flags=DoRed|DoGreen|DoBlue;XAllocColor(d,DefaultColormap(d,DefaultScreen(d)),&xc);colorCache.emplace(key,xc.pixel);return xc.pixel;}
 void set(Color c){XSetForeground(d,gc,color(c));}
 void rect(int x,int y,int ww,int hh,Color c,bool fill=true){set(c);if(fill)XFillRectangle(d,w,gc,x,y,ww,hh);else XDrawRectangle(d,w,gc,x,y,ww,hh);}
 void line(int x1,int y1,int x2,int y2,Color c,int width=2){set(c);XSetLineAttributes(d,gc,width,LineSolid,CapRound,JoinRound);XDrawLine(d,w,gc,x1,y1,x2,y2);}
 void circle(int x,int y,int r,Color c,bool fill=true){set(c);if(fill)XFillArc(d,w,gc,x-r,y-r,r*2,r*2,0,360*64);else XDrawArc(d,w,gc,x-r,y-r,r*2,r*2,0,360*64);}
 void poly(std::vector<XPoint> pts,Color c,bool fill=true){set(c);if(fill)XFillPolygon(d,w,gc,pts.data(),(int)pts.size(),Convex,CoordModeOrigin);else XDrawLines(d,w,gc,pts.data(),(int)pts.size(),CoordModeOrigin);}
 void text(int x,int y,const std::string&s,Color c,int size=14){if(c.r+c.g+c.b<360)c={235,238,242};set(c);(void)size;if(font)XSetFont(d,gc,font->fid);XDrawString(d,w,gc,x,y,s.c_str(),(int)s.size());}
 void center(int y,const std::string&s,Color c,int size=14){int width=(int)s.size()*8;text((W-width)/2,y,s,c,size);}
 void panel(int x,int y,int ww,int hh){rect(x+7,y+7,ww,hh,{3,4,6});rect(x,y,ww,hh,{19,22,27});rect(x,y,ww,hh,{255,230,0},false);}
 void label(int x,int y,const std::string&s){text(x,y,s,{255,230,0});}
 std::string hpBar(int hp){return std::to_string(std::max(0,hp));}
 std::filesystem::path dataPath(){
  const char* xdg=std::getenv("XDG_DATA_HOME");
  if(xdg&&*xdg)return std::filesystem::path(xdg)/"potreby";
  const char* home=std::getenv("HOME");
  return std::filesystem::path(home&&*home?home:".")/".local/share/potreby";
 }
 std::filesystem::path legacyProfilePath(){
  const char* xdg=std::getenv("XDG_DATA_HOME");
  const char* home=std::getenv("HOME");
  const std::filesystem::path homeDir(home&&*home?home:".");
  const std::filesystem::path candidates[]={
   (xdg&&*xdg?std::filesystem::path(xdg):homeDir/".local/share")/"potreby/profile.dat",
   homeDir/".local/share/potreby/profile.dat",
   homeDir/".potreby/profile.dat"
  };
  for(const auto& candidate:candidates){std::error_code ec;if(std::filesystem::is_regular_file(candidate,ec))return candidate;}
  return {};
 }
 void loadProfile(){
  const auto dir=dataPath();
  savePath=dir/"profile.dat";
  std::error_code createError;
  std::filesystem::create_directories(dir,createError);
  if(createError){
   persistenceAvailable=false;
   profile={};
   titleMessage="LOCAL SAVE UNAVAILABLE: "+createError.message();
   return;
  }
  std::error_code ec;
  if(!std::filesystem::exists(savePath,ec)){
   const auto legacy=legacyProfilePath();
   if(!legacy.empty()&&legacy!=savePath)std::filesystem::copy_file(legacy,savePath,std::filesystem::copy_options::none,ec);
  }
  try{
   profile=offline::load_profile(savePath);
  }catch(const std::exception& error){
   const auto damaged=savePath.string()+".corrupt";
   std::error_code quarantineError;
   if(std::filesystem::exists(savePath,quarantineError)){
    std::filesystem::rename(savePath,damaged,quarantineError);
   }
   profile={};
   titleMessage="PROFILE RESET: "+std::string(error.what());
   if(quarantineError)titleMessage+=" / QUARANTINE FAILED";
  }
  wins=static_cast<int>(profile.wins);
  losses=static_cast<int>(profile.losses);
 }
 void saveProfile(){
  if(!persistenceAvailable)return;
  profile.wins=static_cast<std::uint32_t>(std::max(0,wins));
  profile.losses=static_cast<std::uint32_t>(std::max(0,losses));
  profile.matches_played=profile.wins+profile.losses;
  try{offline::save_profile(savePath,profile);}
  catch(const std::exception& error){
   persistenceAvailable=false;
   titleMessage="LOCAL PROFILE SAVE FAILED: "+std::string(error.what());
  }
 }
 bool playLastReplay(){
  try{activeReplay=offline::load_replay(savePath.parent_path()/"last_match.rpl");}
  catch(const std::exception& error){titleMessage="NO VALID LOCAL REPLAY: "+std::string(error.what());return false;}
  p1=activeReplay.player_one;p2=activeReplay.player_two;arena=activeReplay.arena;
  cpuDifficulty=activeReplay.difficulty;
  mode=activeReplay.mode==1?Mode::Versus:(activeReplay.mode==2?Mode::Training:Mode::Arcade);
  player2Local=activeReplay.mode==1;
  hp1=activeReplay.round_start_player_one_hp;hp2=activeReplay.round_start_player_two_hp;
  roundStartHp1=hp1;roundStartHp2=hp2;
  p1X=activeReplay.round_start_player_one_x;p2X=activeReplay.round_start_player_two_x;
  roundStartP1X=p1X;roundStartP2X=p2X;arenaDamageStage=activeReplay.arena_damage_stage;
  seed=activeReplay.seed;rng.seed(seed);
  round=1;cell=0;n1=n2=10;
  seq1=activeReplay.player_one_inputs;seq2=activeReplay.player_two_inputs;
  moves1=resolve(seq1,p1,hp1);moves2=resolve(seq2,p2,hp2);
  particles.clear();log.clear();resetRoundMechanics();
  replayMode=true;paused=false;shake=0;hitFlash=0;
  hitFreezeUntil=Clock::time_point{};slowMoUntil=Clock::time_point{};
  screen=Screen::Fight;fightClock=Clock::now();last=fightClock;
  addLog("OFFLINE REPLAY — SAVED INPUTS");
  return true;
 }
 void addLog(const std::string&s){log.push_back(s);if(log.size()>6)log.erase(log.begin());}
 int maxHp(int who)const{return FIGHTERS[who].hp;}
 void makeParticles(float x,float y,int count,int kind){for(int i=0;i<count;i++){float a=(float)(rng()%628)/100.f;float speed=1.2f+static_cast<float>(rng()%50)/10.f;particles.push_back({x,y,std::cos(a)*speed,std::sin(a)*speed,0.55f+static_cast<float>(rng()%45)/100.f,kind});}}
 void resetRoundMechanics(){
  burnNextP1=burnNextP2=false;
 }
 void initFight(){replayMode=false;hp1=maxHp(p1);hp2=maxHp(p2);roundStartHp1=hp1;roundStartHp2=hp2;roundStartP1X=360;roundStartP2X=920;round=1;cell=0;n1=n2=0;seq1.fill(0);seq2.fill(0);moves1.clear();moves2.clear();particles.clear();log.clear();arenaDamageStage=0;p1X=360;p2X=920;slowMoUntil=Clock::time_point{};resetRoundMechanics();addLog("IVAN VS MORA — TEN INPUTS. EIGHT CELLS.");screen=Screen::Plan;fightClock=Clock::now();}
 static const std::array<const char*,2> DESPERATION_ROUTES;
 static bool isAttack(const Move&m){return m.kind!=0&&m.kind!=6&&m.kind!=7;}
 static bool isJustGuard(const Move&defender,const Move&attacker){return defender.kind==0&&isAttack(attacker)&&!attacker.unblockable&&attacker.inputCount==4;}
 std::vector<Move> resolve(const std::array<char,10>&s,int who,int currentHp){
  std::array<int,10> heat{};int streak=0;char previous=0;
  for(int k=0;k<10;k++){
   char c=s[k];if(c!='P'&&c!='K'&&c!='G'){streak=0;previous=0;continue;}
   if(c==previous)++streak;else{previous=c;streak=1;}
   heat[k]=std::max(0,streak-3);
  }
  std::vector<Move> out;int i=0;
  auto push=[&](std::string code,std::string label,int damage,int priority,int kind,int count,bool low=false,bool evade=false,bool fake=false,bool unblockable=false){
   Move m{std::move(code),std::move(label),damage,priority,kind};m.inputCount=count;m.lowAttack=low;m.evade=evade;m.fakeOut=fake;m.unblockable=unblockable;
   for(int j=i;j<std::min(10,i+count);j++)m.spamPenalty+=heat[j];
   if(m.spamPenalty>0){int rate=15;if(FIGHTERS[who].passive==Passive::Ivan&&m.code.find('P')!=std::string::npos)rate=10;m.damage=m.damage*std::max(0,100-rate*m.spamPenalty)/100;m.priority=std::max(1,m.priority-m.spamPenalty);m.label+=" / OVERHEAT";}
   out.push_back(std::move(m));i+=count;
  };
  bool desperation=currentHp*100<maxHp(who)*35;
  while(i<10){auto at=[&](int n){return i+n<10?s[i+n]:0;};
   const char*sig=FIGHTERS[who].signature;const int sigLen=(int)std::char_traits<char>::length(sig);
   if(desperation&&i+5<=10&&std::equal(DESPERATION_ROUTES[who],DESPERATION_ROUTES[who]+5,s.begin()+i))push(DESPERATION_ROUTES[who],"DESPERATION RHYTHM",280,8,5,5,false,false,false,true);
   else if(sigLen>0&&i+sigLen<=10&&std::equal(sig,sig+sigLen,s.begin()+i))push(sig,FIGHTERS[who].signatureName,FIGHTERS[who].signatureDamage,FIGHTERS[who].signaturePriority,(sigLen>=4?4:3),sigLen,sig[0]=='K');
   else if(at(0)=='P'&&at(1)=='K'&&at(2)=='P'&&at(3)=='K')push("PKPK","POLYSYLLABIC BARRAGE",340,9,4,4);
   else if(at(0)=='P'&&at(1)=='K'&&at(2)=='K')push("PKK","AERIAL DIVE",230,7,3,3);
   else if(at(0)=='K'&&at(1)=='P')push("KP","SWEEP & STRIKE",165,6,2,2,true);
   else if(at(0)=='P'&&at(1)=='P')push("PP","BOXER RHYTHM",145,5,2,2);
   else if(at(0)=='G'&&at(1)=='K')push("GK","ACROBATIC EVADE",110,8,2,2,false,true);
   else if(at(0)=='F')push("F","FAKE-OUT",0,1,6,1,false,false,true);
   else if(at(0)=='P')push("P","JAB",60,3,1,1);
   else if(at(0)=='K')push("K","LOW KICK",75,4,1,1,true);
   else if(at(0)=='G')push("G","ABSOLUTE GUARD",0,10,0,1);
   else {++i;}
  }
  // Preserve the one-shot Fake-Out and five-input comeback routes while
  // compressing only ordinary adjacent cells into the legacy 8-cell track.
  while(out.size()>8){
   std::size_t mergeAt=out.size();
   for(std::size_t j=out.size()-1;j>0;j--){if(!out[j].fakeOut&&!out[j-1].fakeOut&&out[j].kind!=5&&out[j-1].kind!=5){mergeAt=j-1;break;}}
   if(mergeAt==out.size())break;
   Move tail=out[mergeAt+1];Move&head=out[mergeAt];head.code+="+"+tail.code;head.label="RHYTHM LINK";head.damage=std::min(420,head.damage+tail.damage*3/4);head.priority=std::max(head.priority,tail.priority);head.inputCount+=tail.inputCount;head.spamPenalty+=tail.spamPenalty;head.lowAttack=false;head.evade=false;head.unblockable=head.unblockable||tail.unblockable;out.erase(out.begin()+static_cast<std::ptrdiff_t>(mergeAt+1));
  }
  while(out.size()<8)out.push_back({"G","GUARD",0,10,0,0});
  return out;
 }
 void cpuPlan(){
  std::array<char,10>s{};for(int i=0;i<10;i++){int r=(int)(rng()%100);s[i]=(r<43?'P':r<78?'K':'G');}
  if(cpuDifficulty>=1){int counts[3]={0,0,0};for(int i=0;i<n1;i++){if(seq1[i]=='P')counts[0]++;else if(seq1[i]=='K')counts[1]++;else if(seq1[i]=='G')counts[2]++;}int dominant=(int)(std::max_element(counts,counts+3)-counts);char most=dominant==0?'P':dominant==1?'K':'G';
   for(int i=0;i<10;i++){if(seq1[i]==most){if(most=='G')s[i]='F';else s[i]='G';}}
  }
  if(cpuDifficulty>=2){for(int i=0;i<10;i++){if(i<9&&seq1[i]=='G'&&seq1[i+1]=='G')s[i]='P';if(i<8&&seq1[i]=='P'&&seq1[i+1]=='K'&&seq1[i+2]=='P')s[i]='G';}}
  if((rng()%3)==0){s[0]='P';s[1]='K';s[2]='P';s[3]='K';}
  if((rng()%4)==0){s[4]='G';s[5]='K';}
  bool fakeUsed=false;for(char&action:s){if(action=='F'){if(fakeUsed)action='G';else fakeUsed=true;}}
  seq2=s;n2=10;moves2=resolve(seq2,p2,hp2);
 }
 void startResolution(){if(n1<10){while(n1<10)seq1[n1++]='G';}if(player2Local){if(n2<10)while(n2<10)seq2[n2++]='G';moves2=resolve(seq2,p2,hp2);}else cpuPlan();moves1=resolve(seq1,p1,hp1);cell=0;screen=Screen::Fight;fightClock=Clock::now();log.clear();addLog("ROUND " + std::to_string(round) + " — FIGHT!");}
 void recordMatch(){
  if(!persistenceAvailable)return;
  offline::Replay replay;
  replay.player_one=static_cast<std::uint8_t>(p1);replay.player_two=static_cast<std::uint8_t>(p2);
  replay.arena=static_cast<std::uint8_t>(arena);replay.difficulty=static_cast<std::uint8_t>(cpuDifficulty);
  replay.mode=static_cast<std::uint8_t>(mode==Mode::Versus?1:(mode==Mode::Training?2:0));
  replay.player_one_won=p1Won;
  replay.round_start_player_one_hp=static_cast<std::uint16_t>(std::clamp(roundStartHp1,0,1000));
  replay.round_start_player_two_hp=static_cast<std::uint16_t>(std::clamp(roundStartHp2,0,1000));
  replay.round_start_player_one_x=static_cast<std::uint16_t>(std::clamp(roundStartP1X,160,1120));
  replay.round_start_player_two_x=static_cast<std::uint16_t>(std::clamp(roundStartP2X,160,1120));
  replay.arena_damage_stage=static_cast<std::uint8_t>(std::clamp(arenaDamageStage,0,3));
  replay.player_one_hp=static_cast<std::uint16_t>(std::clamp(hp1,0,1000));
  replay.player_two_hp=static_cast<std::uint16_t>(std::clamp(hp2,0,1000));
  replay.seed=seed;replay.player_one_inputs=seq1;replay.player_two_inputs=seq2;
  std::ostringstream matchLog;
  matchLog<<"potreby.match.v5\n"<<FIGHTERS[p1].name<<" vs "<<FIGHTERS[p2].name<<"\n"<<ARENAS[arena].name<<"\n";
  for(int i=0;i<8;i++)matchLog<<i+1<<": "<<moves1[i].code<<" / "<<moves2[i].code<<"\n";
  matchLog<<"winner="<<(p1Won?FIGHTERS[p1].name:FIGHTERS[p2].name)<<"\n";
  matchLog<<"round_start_hp="<<roundStartHp1<<":"<<roundStartHp2<<"\n";
  matchLog<<"round_start_x="<<roundStartP1X<<":"<<roundStartP2X<<" / arena_damage="<<arenaDamageStage<<"\n";
  offline::atomic_write(savePath.parent_path()/"last_match.log",matchLog.str());
  offline::save_replay(savePath.parent_path()/"last_match.rpl",replay);
 }
 void finish(bool playerWin){
  p1Won=playerWin;screen=Screen::Result;
  if(replayMode){
   const bool verified=playerWin==activeReplay.player_one_won&&
    hp1==activeReplay.player_one_hp&&hp2==activeReplay.player_two_hp;
   titleMessage=verified?"REPLAY VERIFIED / IDENTICAL RESULT":"REPLAY MISMATCH / CHECK BUILD VERSION";
   return;
  }
  if(playerWin)wins++;else losses++;
  if(mode==Mode::Arcade&&playerWin){
   const int stage=std::clamp(storyStage,0,8);
   profile.completed_stages=static_cast<std::uint16_t>(profile.completed_stages|(1u<<stage));
   const auto unlocked=static_cast<std::uint8_t>(stage>=8?10:stage+2);
   profile.unlocked_stage=std::max(profile.unlocked_stage,unlocked);
  }
  saveProfile();
  try{recordMatch();}
  catch(const std::exception& error){
   titleMessage="LOCAL REPLAY SAVE FAILED: "+std::string(error.what());
  }
 }
 void successfulBlock(bool defenderLeft,const Move&incoming){
  int defender=defenderLeft?p1:p2;
  int defenderX=defenderLeft?p1X:p2X;
  int attackerX=defenderLeft?p2X:p1X;
  if(FIGHTERS[defender].passive==Passive::Mora&&std::abs(defenderX-attackerX)<=270){
   int&attackerHp=defenderLeft?hp2:hp1;
   attackerHp=std::max(0,attackerHp-18);
   addLog("MORA: VIOLET GUARD / 18 REFLECT");
   makeParticles(static_cast<float>(defenderLeft?defenderX+40:defenderX-40),430.0f,8,0);
  }
  (void)incoming;
 }
 void applyPassive(Move&m,int fighter,bool left,int currentHp){
  if(!isAttack(m))return;
  const Fighter&f=FIGHTERS[fighter];
  if(f.passive==Passive::Ivan&&m.inputCount==2){m.priority++;m.label+=" / IVAN RHYTHM";}
  if(f.passive==Passive::Ivan&&m.code==f.signature)m.damage=m.damage*108/100;
  if(f.passive==Passive::Mora&&m.evade)m.priority++;
  if(f.passive==Passive::Mora&&m.code==f.signature){m.evade=true;m.label+=" / PHASE SHIFT";}
  if(f.passive==Passive::Mora&&(cell==3||cell==7))m.priority=std::max(1,11-m.priority);
  if(f.passive==Passive::Ivan&&currentHp*100<maxHp(fighter)*35&&m.inputCount==5){m.damage=m.damage*115/100;m.unblockable=true;m.label+=" / LAST STAND";}
  (void)left;
 }
 void hit(bool left,Move m,const Move&defenderMove){
  if(!isAttack(m))return;
  int&target=left?hp2:hp1;
  int source=left?p1:p2;
  int victim=left?p2:p1;
  if(defenderMove.kind==0&&!m.unblockable){
   addLog("BLOCK! NO DAMAGE");
   makeParticles(left?860:420,425,9,1);
   successfulBlock(!left,m);
   return;
  }
  if(FIGHTERS[victim].passive==Passive::Mora&&(cell==1||cell==2)&&m.lowAttack){
   addLog("MORA: LOW-LINE PHASE EVADE");
   makeParticles(left?860:420,420,10,0);
   return;
  }
  int dmg=m.damage;
  if(m.code=="P")dmg=FIGHTERS[source].punch;
  else if(m.code=="K")dmg=FIGHTERS[source].kick;
  if(m.code=="PKPK"&&cell==7&&target<maxHp(victim)*15/100){
   dmg=420;
   addLog("FINISHER — "+std::string(ARENAS[arena].finisher));
   hitFlash=1.0f;
  }
  bool wallSplat=false;
  if(cell>=6){
   if(left&&p2X>=W-205){wallSplat=true;p2X=std::max(W-285,p2X-70);}
   else if(!left&&p1X<=205){wallSplat=true;p1X=std::min(285,p1X+70);}
  }
  if(wallSplat){dmg=dmg*125/100;shake=20;addLog("WALL-SPLAT +25% DAMAGE");}
  else {
   const int pushDistance=44+(m.code.find('K')!=std::string::npos?12:0);
   if(left)p2X=std::min(W-160,p2X+pushDistance);else p1X=std::max(160,p1X-pushDistance);
  }
  int guard=FIGHTERS[victim].guard;
  if(!m.unblockable)dmg=dmg*100/(100+std::max(0,guard-90)/4);
  target=std::max(0,target-std::max(1,dmg));
  shake=std::max(shake,12.0f);hitFlash=.8f;
  makeParticles(static_cast<float>(left?std::max(0,p2X-60):std::min(W,p1X+60)),420.0f,18,m.kind);
  const int freeze=(m.kind>=3?145:80);
  hitFreezeUntil=Clock::now()+std::chrono::milliseconds(freeze);
  addLog(std::string(left?FIGHTERS[p1].name:FIGHTERS[p2].name)+"  "+m.label+"  -"+std::to_string(std::max(1,dmg)));
 }
 void justGuard(bool defenderLeft){
  int&attackerHp=defenderLeft?hp2:hp1;
  const int defender=defenderLeft?p1:p2;
  const int counter=FIGHTERS[defender].passive==Passive::Ivan?145:120;
  attackerHp=std::max(0,attackerHp-counter);
  slowMoUntil=Clock::now()+std::chrono::milliseconds(900);
  hitFreezeUntil=Clock::now()+std::chrono::milliseconds(120);
  hitFlash=1.0f;shake=18;
  makeParticles(static_cast<float>(defenderLeft?p1X:p2X),410.0f,22,0);
  addLog("JUST GUARD — COUNTER "+std::to_string(counter));
 }
 void resolveCell(){
  if(cell>=8)return;
  Move a=moves1[cell],b=moves2[cell];
  if(burnNextP1){a={"—","INITIATIVE LOST",0,0,7,0};burnNextP1=false;addLog("P1 LOSES ONE INITIATIVE CELL");}
  if(burnNextP2){b={"—","INITIATIVE LOST",0,0,7,0};burnNextP2=false;addLog("P2 LOSES ONE INITIATIVE CELL");}
  applyPassive(a,p1,true,hp1);applyPassive(b,p2,false,hp2);
  if(a.fakeOut&&b.kind==0){burnNextP2=true;addLog("P1 FAKE-OUT: P2 INITIATIVE BURNED");}
  if(b.fakeOut&&a.kind==0){burnNextP1=true;addLog("P2 FAKE-OUT: P1 INITIATIVE BURNED");}
  if(isJustGuard(a,b)){successfulBlock(true,b);justGuard(true);}
  else if(isJustGuard(b,a)){successfulBlock(false,a);justGuard(false);}
  else if(isAttack(a)&&a.unblockable&&b.kind==0){hit(true,a,b);}
  else if(isAttack(b)&&b.unblockable&&a.kind==0){hit(false,b,a);}
  else if(a.kind==0&&isAttack(b)){successfulBlock(true,b);addLog("P1 GUARD / BLOCK");}
  else if(b.kind==0&&isAttack(a)){successfulBlock(false,a);addLog("P2 GUARD / BLOCK");}
  else if(a.evade&&isAttack(b)){hit(true,a,b);addLog("P1 EVADE / COUNTER");}
  else if(b.evade&&isAttack(a)){hit(false,b,a);addLog("P2 EVADE / COUNTER");}
  else if(a.kind==0&&b.kind==0){addLog("DOUBLE GUARD — STALEMATE");}
  else if(a.priority>b.priority){hit(true,a,b);}
  else if(b.priority>a.priority){hit(false,b,a);}
  else{hit(true,a,b);if(hp1>0&&hp2>0)hit(false,b,a);}
  if(hp1<=0||hp2<=0){if(hp1<=0&&hp2<=0)finish(false);else finish(hp1>0);return;}
  cell++;if(cell>=8){if(hp1==hp2){if(round%3==0&&arenaDamageStage<3)++arenaDamageStage;round++;addLog("DRAW — NEXT ROUND");initNextRound();}else finish(hp1>hp2);}
 }
 void initNextRound(){roundStartHp1=hp1;roundStartHp2=hp2;roundStartP1X=p1X;roundStartP2X=p2X;n1=n2=0;seq1.fill(0);seq2.fill(0);moves1.clear();moves2.clear();resetRoundMechanics();cell=0;screen=Screen::Plan;fightClock=Clock::now();}

 void drawPaper(){
  rect(0,0,W,H,{9,11,14});
  for(int y=34;y<H;y+=34)line(0,y,W,y,{19,22,27},1);
  for(int x=60;x<W;x+=240)line(x,0,x,H,{15,18,22},1);
  rect(0,0,W,6,{255,230,0});
 }
 void drawLogo(int y){
  center(y,"P O T R E B Y",{245,246,248});
  text(115,y+28,"IVAN  //  MORA     —     DUCK FIGHTING PROJECT",{255,230,0});
 }
 void drawHero(){rect(680,120,500,440,{17,20,26});rect(690,130,480,420,{9,12,18});drawScene(720,220,400,280,arena);drawFighterArt(830,450,0,true,1.8f);drawFighterArt(1030,450,1,false,1.7f);line(925,180,955,490,{255,230,0},2);}
 void drawTitle(){
  drawPaper();drawLogo(95);
  text(115,240,"TWO FIGHTERS. ONE ARENA.",{245,246,248});
  text(115,278,"IVAN VS MORA — WRITE THE LAST PANEL.",{255,230,0});
  text(115,333,"A TACTICAL MANGA FIGHTER BUILT AROUND THREE BUTTONS.",{176,182,191});
  text(115,362,"PLAN TEN INPUTS. WATCH THEM COLLIDE IN EIGHT CELLS.",{176,182,191});
  panel(115,405,480,225);
  text(142,443,"[1]  ARCADE / STORY RUN",{245,246,248});
  text(142,481,"[2]  LOCAL VERSUS",{245,246,248});
  text(142,519,"[3]  TRAINING DOJO",{245,246,248});
  text(142,557,"[4]  FIGHTER GALLERY",{245,246,248});
  text(142,595,"[5]  WATCH LAST LOCAL REPLAY",{245,246,248});
  text(142,620,"ENTER: START     ESC: QUIT",{255,230,0});
  drawHero();
  text(850,590,"WINS  "+std::to_string(wins)+"     LOSSES  "+std::to_string(losses),{245,246,248});
  text(850,620,"NEXT ARCADE STAGE  "+std::to_string(std::min<int>(9,profile.unlocked_stage)),{255,230,0});
  text(115,666,"ROSTER LOCKED: IVAN + MORA  //  OFFLINE PROFILE + REPLAY",{176,182,191});
  if(!persistenceAvailable)text(850,650,"SESSION ONLY / LOCAL STORAGE OFFLINE",{198,163,108});
  else if(!titleMessage.empty())text(850,650,titleMessage,{198,163,108});
 }
 void drawSelect(){
  drawPaper();label(54,52,"FIGHTER SELECT / 2 CANONICAL FIGHTERS");
  text(54,92,"A: IVAN / D: MORA     J: IVAN / L: MORA     W / S: ARENA     1-3: CPU     TAB: DAY / NIGHT     ENTER: LOCK IN",{190,196,205});
  panel(50,120,720,470);
  for(int i=0;i<2;i++){
   const int x=88+i*345;
   const Color bg=i==p1?Color{57,52,29}:i==p2?Color{53,43,70}:Color{24,27,32};
   rect(x,155,300,390,bg);rect(x,155,300,390,{255,230,0},false);
   drawFighterArt(x+150,420,i,true,1.65f);
   text(x+22,205,FIGHTERS[i].name,{245,246,248});
   text(x+22,235,FIGHTERS[i].alias,i==0?Color{255,230,0}:Color{143,123,165});
   text(x+22,520,FIGHTERS[i].archetype,{200,205,212});
   if(i==p1)text(x+22,555,"PLAYER ONE",{255,230,0});
   if(i==p2)text(x+165,555,mode==Mode::Versus?"PLAYER TWO":"CPU",{143,123,165});
  }
  text(810,165,"PLAYER ONE",{255,230,0});
  text(810,195,FIGHTERS[p1].name,{245,246,248});
  text(810,225,FIGHTERS[p1].archetype,{190,196,205});
  text(810,270,"HP "+std::to_string(FIGHTERS[p1].hp)+"  P "+std::to_string(FIGHTERS[p1].punch)+"  K "+std::to_string(FIGHTERS[p1].kick),{190,196,205});
  text(810,330,"PLAYER TWO / CPU",{143,123,165});
  text(810,360,FIGHTERS[p2].name,{245,246,248});
  text(810,390,FIGHTERS[p2].archetype,{190,196,205});
  text(810,435,"SIGNATURE",{255,230,0});
  text(810,465,FIGHTERS[p1].signatureName,{245,246,248});
  text(810,490,FIGHTERS[p1].signature,{190,196,205});
  panel(50,610,1165,70);
  text(68,640,"ARENA: "+std::string(ARENAS[arena].name),{245,246,248});
  text(760,640,"CPU: "+std::to_string(cpuDifficulty+1),{190,196,205});
  text(1020,640,nightPreset?"NIGHT PRESET":"DAY PRESET",{255,230,0});
 }
 void drawPlan(){drawPaper();label(52,48,"TACTICAL INPUT / 10 MOVES");text(52,79,"P = JAB     K = LOW KICK     G = GUARD     SPACE = ONE-SHOT FAKE-OUT     ENTER = RESOLVE",{60,58,50});text(52,128,(player2Local?"PLAYER ONE":"PLAYER")+std::string("  ")+FIGHTERS[p1].name+"     "+std::to_string(n1)+" / 10",{174,48,37});drawInput(52,150,seq1,n1,{238,195,174});if(player2Local){text(52,275,"PLAYER TWO  "+std::string(FIGHTERS[p2].name)+"     "+std::to_string(n2)+" / 10",{45,78,120});drawInput(52,300,seq2,n2,{185,204,222});}else{panel(52,280,520,94);text(76,317,"CPU TACTICS: ADAPTIVE RHYTHM",{33,33,33});text(76,346,"Opponent plan is hidden until the first impact.",{91,83,73});}
  panel(650,126,570,300);text(678,162,"MOVE RESOLVER / PRIORITY TABLE",{33,33,33});text(678,198,"P  JAB                 60 DMG     PRI 3",{125,47,40});text(678,226,"K  LOW KICK            75 DMG     PRI 4",{45,75,125});text(678,254,"G  ABSOLUTE GUARD       0 DMG     PRI 10",{59,102,58});text(678,282,"PP BOXER RHYTHM       145 DMG     PRI 5",{33,33,33});text(678,310,"KP SWEEP & STRIKE     165 DMG     PRI 6",{33,33,33});text(678,338,"GK EVADE              110 DMG     PRI 8",{33,33,33});text(678,366,"PKK AERIAL DIVE       230 DMG     PRI 7",{33,33,33});text(678,394,"PKPK BARRAGE          340 DMG     PRI 9",{33,33,33});text(678,420,"4-BEAT JUST GUARD: G COUNTERS PKPK FOR 120",{170,53,42});
  panel(650,454,570,150);text(678,490,"10 INPUTS ARE GREEDILY COMPOSED INTO 8 CELLS.",{33,33,33});text(678,521,"LAST CELLS AUTO-FILL WITH GUARD IF YOU STOP EARLY.",{85,77,65});text(678,556,"P1: Z / X / C / SPACE   P2: N / M / , / PERIOD",{174,48,37});text(678,584,"ESC: BACK TO SELECT",{85,77,65});}
 void drawInput(int x,int y,const std::array<char,10>&s,int n,Color bg){for(int i=0;i<10;i++){int xx=x+i*61;rect(xx,y,52,70,i<n?(s[i]=='P'?Color{239,195,175}:s[i]=='K'?Color{188,207,229}:s[i]=='F'?Color{221,184,225}:Color{202,219,186}):bg);rect(xx,y,52,70,{32,32,32},false);text(xx+19,y+43,i<n?std::string(1,s[i]):"-",{35,35,35});}text(x,y+92,"INPUT SEQUENCE",{96,86,72});}
 void drawArenaBackground(){drawScene(0,0,W,H,arena);if(arenaDamageStage>0){for(int i=0;i<arenaDamageStage*3;i++){int x=180+(i*137)%900;int y=515+(i*23)%145;line(x,y,x+18+(i%3)*8,y-9-(i%2)*8,{38,35,38},2);}if(arenaDamageStage>=2){for(int i=0;i<arenaDamageStage;i++)circle(260+i*370,535+i*11,12+i*4,{27,27,30},false);}}}
 void drawScene(int x,int y,int ww,int hh,int id){
  const Arena&a=ARENAS[id];Color sky=a.sky,ground=a.ground,glow=a.glow;
  if(nightPreset){
   sky={sky.r*58/100,sky.g*58/100,sky.b*72/100};
   ground={ground.r*62/100,ground.g*62/100,ground.b*72/100};
   glow={std::min(255,glow.r*112/100),std::min(255,glow.g*105/100),std::min(255,glow.b*125/100)};
  }
  rect(x,y,ww,hh,sky);
  for(int i=0;i<8;i++){int bx=x+i*ww/7;int h=hh*(25+(i*19)%52)/100;rect(bx,y+hh-h,ww/9,h,{sky.r/2,sky.g/2,sky.b/2});for(int j=0;j<3;j++)rect(bx+8+j*18,y+hh-h+12,8,8,glow);}
  circle(x+ww*4/5,y+hh/4,std::max(16,hh/12),glow,false);line(x,y+hh*3/4,x+ww,y+hh*3/4,{24,23,27},3);rect(x,y+hh*3/4,ww,hh/4,ground);
  for(int i=0;i<20;i++){int gx=x+i*ww/19;line(gx,y+hh*3/4,gx-20,y+hh,{ground.r/2,ground.g/2,ground.b/2},1);}
  if(id==1){for(int i=0;i<6;i++)circle(x+50+i*80,y+hh/2+(i%2)*15,4,{255,220,217});}
  if(id==6){for(int i=0;i<8;i++)line(x+i*ww/8,y+hh*3/4,x+i*ww/8+20,y+hh,{240,90,35},3);}
  if(id==7){for(int i=0;i<4;i++)circle(x+ww/5+i*ww/5,y+hh/2,22,{90,165,192},false);}
  if(id==8){for(int i=0;i<7;i++)line(x+i*ww/6,y+hh/3,x+ww/2,y+hh,{240,95,145},1);}
 }
 void drawFighterArt(int x,int y,int idx,bool faceRight,float scale){
  const Fighter&f=FIGHTERS[idx];
  const int dir=faceRight?1:-1;
  auto S=[&](int value){return std::max(1,static_cast<int>(static_cast<float>(value)*scale));};
  const Color outline={8,10,14}, skin={218,180,150}, cloth={32,37,47};
  const Color accent=idx==0?Color{255,230,0}:Color{143,123,165};
  circle(x,y-S(7),S(34),{0,0,0});
  // Legs and boots use fixed landmarks so both fighters stay on one pixel grid.
  poly({{static_cast<short>(x-S(21)),static_cast<short>(y-S(28))},{static_cast<short>(x-S(2)),static_cast<short>(y-S(28))},{static_cast<short>(x-S(9)),static_cast<short>(y+S(28))},{static_cast<short>(x-S(31)),static_cast<short>(y+S(28))}},cloth,true);
  poly({{static_cast<short>(x+S(3)),static_cast<short>(y-S(28))},{static_cast<short>(x+S(23)),static_cast<short>(y-S(28))},{static_cast<short>(x+S(31)),static_cast<short>(y+S(28))},{static_cast<short>(x+S(8)),static_cast<short>(y+S(28))}},cloth,true);
  rect(x-S(36),y+S(22),S(34),S(10),outline);rect(x+S(6),y+S(22),S(34),S(10),outline);
  rect(x-S(38),y+S(29),S(38),S(5),accent);rect(x+S(4),y+S(29),S(38),S(5),accent);
  // Torso and shoulders.
  poly({{static_cast<short>(x-S(31)),static_cast<short>(y-S(79))},{static_cast<short>(x+S(30)),static_cast<short>(y-S(79))},{static_cast<short>(x+S(37)),static_cast<short>(y-S(28))},{static_cast<short>(x-S(34)),static_cast<short>(y-S(28))}},cloth,true);
  poly({{static_cast<short>(x-S(31)),static_cast<short>(y-S(79))},{static_cast<short>(x-S(51)),static_cast<short>(y-S(59))},{static_cast<short>(x-S(38)),static_cast<short>(y-S(37))},{static_cast<short>(x-S(18)),static_cast<short>(y-S(50))}},outline,true);
  poly({{static_cast<short>(x+S(30)),static_cast<short>(y-S(79))},{static_cast<short>(x+S(50)),static_cast<short>(y-S(59))},{static_cast<short>(x+S(37)),static_cast<short>(y-S(37))},{static_cast<short>(x+S(17)),static_cast<short>(y-S(50))}},outline,true);
  rect(x-S(33),y-S(33),S(67),S(8),accent);
  // Arms and gloves.
  line(x-S(36),y-S(66),x-S(51),y-S(26),skin,S(12));
  line(x+S(35),y-S(66),x+S(48),y-S(26),skin,S(12));
  circle(x-S(52),y-S(24),S(10),accent);circle(x+S(49),y-S(24),S(10),accent);
  // Head, hair and graphic identity.
  circle(x,y-S(99),S(23),skin);
  rect(x-S(23),y-S(119),S(46),S(12),outline);
  rect(x-S(21),y-S(105),S(42),S(5),outline);
  line(x-S(10),y-S(96),x-S(3),y-S(96),outline,S(3));
  line(x+S(4),y-S(96),x+S(11),y-S(96),outline,S(3));
  if(idx==0){
   // Ivan: swept hair, yellow diagonal sash and a compact counter-boxer's stance.
   poly({{static_cast<short>(x-S(26)),static_cast<short>(y-S(111))},{static_cast<short>(x-S(17)),static_cast<short>(y-S(130))},{static_cast<short>(x+S(18)),static_cast<short>(y-S(128))},{static_cast<short>(x+S(26)),static_cast<short>(y-S(111))}},outline,true);
   line(x-S(24),y-S(57),x+S(21),y-S(31),accent,S(8));
   line(x-S(13),y-S(82),x+S(12),y-S(82),{240,243,247},S(3));
  }else{
   // Mora: violet hood/crest and a flowing side ribbon.
   poly({{static_cast<short>(x-S(29)),static_cast<short>(y-S(99))},{static_cast<short>(x-S(25)),static_cast<short>(y-S(133))},{static_cast<short>(x+S(25)),static_cast<short>(y-S(133))},{static_cast<short>(x+S(30)),static_cast<short>(y-S(99))}},accent,true);
   line(x+S(19)*dir,y-S(79),x+S(53)*dir,y-S(34),accent,S(5));
   line(x-S(20),y-S(77),x-S(33),y-S(32),{220,215,240},S(3));
  }
  rect(x-S(5),y-S(29),S(10),S(8),accent);
  (void)f;
 }

 void drawFight(){drawArenaBackground();if(shake>0){shake*=.84f;if(shake<.6f)shake=0;}
  drawFighterArt(p1X+(int)(shake*((cell%2)?1:-1)),505,p1,true,2.15f);drawFighterArt(p2X+(int)(shake*((cell%2)?-1:1)),505,p2,false,2.15f);
  if(hitFlash>0){rect(0,0,W,H,{255,246,224},false);hitFlash*=.78f;}
  float particleScale=Clock::now()<slowMoUntil?0.15f:1.0f;for(auto &p:particles){p.x+=p.vx*particleScale;p.y+=p.vy*particleScale;p.vy+=.18f*particleScale;p.life-=.025f*particleScale;circle((int)p.x,(int)p.y,2,p.kind==0?Color{255,234,180}:Color{235,83,47});}particles.erase(std::remove_if(particles.begin(),particles.end(),[](auto&p){return p.life<=0;}),particles.end());
  rect(30,22,550,62,{20,22,28});rect(700,22,550,62,{20,22,28});text(52,48,FIGHTERS[p1].name,{255,255,246});text(1080,48,FIGHTERS[p2].name,{255,255,246});bar(52,58,500,hp1,maxHp(p1),false);bar(728,58,500,hp2,maxHp(p2),true);
  text(585,55,replayMode?"REPLAY":"CELL",{245,246,248});text(615,80,std::to_string(cell+1)+" / 8",{255,230,0});if(cell>=6){rect(540,95,200,26,{184,47,39});text(560,114,"FINAL CELLS",{255,245,230});}if(Clock::now()<slowMoUntil){rect(440,130,400,36,{32,28,38});text(505,153,"JUST GUARD / 0.15x SLOW MOTION",{255,238,190});}panel(30,625,1220,62);for(int i=0;i<8;i++){int x=52+i*146;Color c=i==cell?Color{197,49,39}:i<cell?Color{172,195,149}:Color{224,213,192};rect(x,638,128,34,c);rect(x,638,128,34,{33,31,29},false);std::string leftCode=moves1[i].code;std::string rightCode=moves2[i].code;text(x+12,660,std::to_string(i+1)+"  "+leftCode+" / "+rightCode,i==cell?Color{255,255,245}:Color{34,33,31});}
  text(48,610,log.empty()?"RESOLVING...":log.back(),{255,255,255});if(paused){rect(400,270,480,145,{243,233,212});rect(400,270,480,145,{27,27,28},false);center(325,"PAUSED",{28,28,28});center(365,"ENTER OR ESC TO RESUME",{90,80,68});}}
 void bar(int x,int y,int ww,int hp,int max,bool reverse){rect(x,y,ww,14,{60,54,49});int n=ww*std::max(0,hp)/max;if(reverse)rect(x+ww-n,y,n,14,{223,72,52});else rect(x,y,n,14,{223,72,52});}
 void drawResult(){drawPaper();center(100,replayMode?"LOCAL REPLAY COMPLETE":"THE LAST PANEL",{33,32,32});center(150,p1Won?"PLAYER ONE WINS":"PLAYER TWO WINS",{181,47,39});center(205,FIGHTERS[p1Won?p1:p2].name,{30,30,30});panel(270,250,740,270);text(320,300,"FINAL SCORE",{32,32,32});text(320,355,FIGHTERS[p1].name+std::string("  ")+std::to_string(hp1),{35,35,35});text(320,400,FIGHTERS[p2].name+std::string("  ")+std::to_string(hp2),{35,35,35});text(320,465,"ARENA FINISHER: "+std::string(ARENAS[arena].finisher),{173,47,39});text(320,493,"WINS "+std::to_string(wins)+"    LOSSES "+std::to_string(losses),{75,68,59});text(320,520,mode==Mode::Arcade?"STORY STAGE "+std::to_string(storyStage+1)+" / 9":"LOCAL MATCH",{75,68,59});if(replayMode)text(320,550,titleMessage,{118,91,72});center(600,replayMode?"[ENTER] REPLAY AGAIN     [ESC] MAIN MENU":"[ENTER] CONTINUE / REMATCH     [ESC] MAIN MENU",{30,30,30});}
 void drawTraining(){
  drawPaper();label(52,54,"TRAINING DOJO / MOVE LAB");
  panel(50,100,1180,520);
  text(90,153,"IVAN AND MORA SHARE A THREE-BUTTON CORE.",{245,246,248});
  text(90,202,"P  ->  JAB / TWO-HIT RHYTHM",{255,230,0});
  text(90,245,"K  ->  LOW KICK / SWEEP & STRIKE",{143,123,165});
  text(90,288,"G  ->  GUARD / JUST-GUARD COUNTER",{245,246,248});
  text(90,354,"ROUTES",{255,230,0});
  text(90,392,"PKK    AERIAL DIVE          3 INPUTS / 230 BASE DAMAGE",{190,196,205});
  text(90,428,"PKPK   POLYSYLLABIC BARRAGE 4 INPUTS / 340 BASE DAMAGE",{190,196,205});
  text(90,488,"MORA: signature phase shift and close-range guard reflect.",{143,123,165});
  text(90,526,"IVAN: stronger two-input links and a low-health last stand.",{255,230,0});
  text(90,580,"ENTER: TEST MATCH    ESC: BACK",{245,246,248});
 }
 void drawGallery(){
  drawPaper();label(52,54,"CHARACTER ARCHIVE / IVAN + MORA");
  text(52,83,"THE CANONICAL ROSTER IS INTENTIONALLY LIMITED TO TWO FIGHTERS.",{190,196,205});
  for(int i=0;i<2;i++){
   const int x=70+i*590;
   panel(x,130,520,480);
   drawFighterArt(x+255,420,i,true,2.6f);
   text(x+28,190,FIGHTERS[i].name,{245,246,248});
   text(x+28,225,FIGHTERS[i].alias,i==0?Color{255,230,0}:Color{143,123,165});
   text(x+28,540,FIGHTERS[i].archetype,{190,196,205});
   text(x+28,570,FIGHTERS[i].signatureName,{245,246,248});
   text(x+28,595,FIGHTERS[i].signature,{255,230,0});
  }
  center(690,"ESC: BACK",{245,246,248});
 }
 void render(){switch(screen){case Screen::Title:drawTitle();break;case Screen::Select:drawSelect();break;case Screen::Plan:drawPlan();break;case Screen::Fight:drawFight();break;case Screen::Result:drawResult();break;case Screen::Training:drawTraining();break;case Screen::Gallery:drawGallery();break;}XFlush(d);}
 void selectKey(KeySym k){if(k==XK_a||k==XK_Left){p1=0;}else if(k==XK_d||k==XK_Right){p1=1;}else if(k==XK_j){p2=0;}else if(k==XK_l){p2=1;}else if(k==XK_w){arena=(arena+8)%9;}else if(k==XK_s){arena=(arena+1)%9;}else if(k==XK_1)cpuDifficulty=0;else if(k==XK_2)cpuDifficulty=1;else if(k==XK_3)cpuDifficulty=2;else if(k==XK_Tab)nightPreset=!nightPreset;else if(k==XK_Return){if(mode!=Mode::Versus)p2=1-p1;player2Local=mode==Mode::Versus;initFight();}}
 void addInput(int who,char c){auto&n=who==1?n1:n2;auto&s=who==1?seq1:seq2;if(n>=10)return;if(c=='F'&&std::find(s.begin(),s.begin()+n,'F')!=s.begin()+n)return;s[n++]=c;}
 void planKey(KeySym k){if(k==XK_Escape){screen=Screen::Select;return;}if(k==XK_BackSpace){if(n1>0)n1--;else if(player2Local&&n2>0)n2--;return;}if(k==XK_Return){if(n1>=1&&(!player2Local||n2>=1))startResolution();return;}
  if(k==XK_z||k==XK_Z)addInput(1,'P');else if(k==XK_x||k==XK_X)addInput(1,'K');else if(k==XK_c||k==XK_C)addInput(1,'G');else if(k==XK_space)addInput(1,'F');
  else if(player2Local&&(k==XK_n||k==XK_N))addInput(2,'P');else if(player2Local&&(k==XK_m||k==XK_M))addInput(2,'K');else if(player2Local&&(k==XK_comma||k==XK_less))addInput(2,'G');else if(player2Local&&k==XK_period)addInput(2,'F');}
 void handle(KeySym k){switch(screen){case Screen::Title:if(k==XK_1||k==XK_Return){mode=Mode::Arcade;storyStage=std::clamp<int>(profile.unlocked_stage-1,0,8);arena=storyStage;p2=1-p1;screen=Screen::Select;}else if(k==XK_2){mode=Mode::Versus;storyStage=0;screen=Screen::Select;}else if(k==XK_3)screen=Screen::Training;else if(k==XK_4)screen=Screen::Gallery;else if(k==XK_5){playLastReplay();}else if(k==XK_Escape)running=false;break;case Screen::Select:selectKey(k);break;case Screen::Plan:planKey(k);break;case Screen::Fight:if(k==XK_Escape)paused=!paused;else if(paused&&k==XK_Return)paused=false;break;case Screen::Result:if(k==XK_Return){if(replayMode){playLastReplay();}else if(mode==Mode::Arcade&&p1Won){if(storyStage<8){storyStage++;arena=storyStage;p2=1-p1;initFight();}else{screen=Screen::Title;titleMessage="STORY CLEARED — ENTER TO PLAY AGAIN";}}else initFight();}else if(k==XK_Escape){replayMode=false;screen=Screen::Title;}break;case Screen::Training:if(k==XK_Return){mode=Mode::Training;player2Local=false;screen=Screen::Select;}else if(k==XK_Escape)screen=Screen::Title;break;case Screen::Gallery:if(k==XK_Escape)screen=Screen::Title;break;}}
 bool running=true;
 void tick(){auto now=Clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;if(now<slowMoUntil)dt*=0.15f;anim+=dt;if(screen==Screen::Fight&&!paused&&now>=hitFreezeUntil&&std::chrono::duration<float>(now-fightClock).count()>(.78f)){resolveCell();fightClock=now;}if(screen==Screen::Fight&&paused){panel(420,285,440,120);text(575,330,"PAUSED",{30,30,30});text(485,365,"ENTER: RESUME  /  ESC: RESUME",{80,70,60});}}
 public:
  int selfTest(){
   if(FIGHTERS.size()!=2||ARENAS.size()!=9)return 1;
   if(std::string(FIGHTERS[0].name)!="Ivan"||std::string(FIGHTERS[1].name)!="Mora")return 2;
   const char* expectedArenas[]={"FACTORY YARD","NIGHT BRIDGE","ARCADE HALL","HARBOR CRANE","UNDERGROUND RING","TOWER ROOFTOP","NEON DOCK","16-BIT ROOFTOP","METRO DEPOT"};
   for(std::size_t i=0;i<ARENAS.size();++i)if(std::string(ARENAS[i].name)!=expectedArenas[i])return 3;
   std::array<char,10>s={'P','K','P','K','G','K','P','P','K','G'};
   auto moves=resolve(s,0,FIGHTERS[0].hp);
   if(moves.size()!=8||moves[0].code!="PKP"||moves[1].code!="K"||moves[2].code!="GK")return 4;
   std::array<char,10>g{};g.fill('G');
   auto guards=resolve(g,0,FIGHTERS[0].hp);
   for(const auto&m:guards)if(m.kind!=0)return 5;
   std::array<char,10>overflow={'P','K','G','P','K','G','P','K','G','P'};
   if(resolve(overflow,0,FIGHTERS[0].hp).size()!=8)return 6;
   std::array<char,10>spam={'P','P','P','P','K','G','P','K','G','P'};
   auto overheated=resolve(spam,0,FIGHTERS[0].hp);
   if(overheated.size()!=8||overheated[1].spamPenalty==0||overheated[1].damage>=overheated[0].damage)return 7;
   std::array<char,10>fake={'F','P','K','P','G','K','P','K','G','P'};
   auto feint=resolve(fake,0,FIGHTERS[0].hp);
   if(feint[0].kind!=6||!feint[0].fakeOut)return 8;
   for(int who=0;who<2;who++){
    std::array<char,10>signatureInput{};
    const int sigLen=static_cast<int>(std::char_traits<char>::length(FIGHTERS[who].signature));
    std::copy(FIGHTERS[who].signature,FIGHTERS[who].signature+sigLen,signatureInput.begin());
    std::fill(signatureInput.begin()+sigLen,signatureInput.end(),'G');
    auto signatureMove=resolve(signatureInput,who,maxHp(who));
    if(signatureMove.empty()||signatureMove[0].code!=FIGHTERS[who].signature||signatureMove[0].inputCount!=sigLen)return 9;
    std::array<char,10>comeback{};
    std::copy(DESPERATION_ROUTES[who],DESPERATION_ROUTES[who]+5,comeback.begin());
    std::fill(comeback.begin()+5,comeback.end(),'G');
    auto comebackMove=resolve(comeback,who,maxHp(who)*34/100);
    if(comebackMove.empty()||comebackMove[0].kind!=5||comebackMove[0].inputCount!=5)return 10;
   }
   Move guard{"G","GUARD",0,10,0};
   Move barrage{"PKPK","BARRAGE",340,9,4,4};
   if(!isJustGuard(guard,barrage)||isJustGuard(guard,Move{"PKK","THREE BEAT",230,7,3,3}))return 11;
   Move ivanRhythm{"PP","BOXER RHYTHM",145,5,2,2};
   Game passiveTest(true);
   passiveTest.applyPassive(ivanRhythm,0,true,FIGHTERS[0].hp);
   if(ivanRhythm.priority!=6)return 17;
   std::array<char,10>moraSequence={'K','P','G','K','G','G','G','G','G','G'};
   auto moraMoves=passiveTest.resolve(moraSequence,1,FIGHTERS[1].hp);
   if(moraMoves.empty())return 18;
   passiveTest.applyPassive(moraMoves[0],1,false,FIGHTERS[1].hp);
   if(!moraMoves[0].evade)return 19;
   Game phaseTest(true);phaseTest.p1=0;phaseTest.p2=1;phaseTest.hp1=FIGHTERS[0].hp;phaseTest.hp2=FIGHTERS[1].hp;phaseTest.cell=1;
   phaseTest.moves1.assign(8,Move{"K","LOW PRESSURE",75,4,1,1,0,false,false,true});
   phaseTest.moves2.assign(8,Move{"—","WAIT",0,0,7,0});
   phaseTest.resolveCell();
   if(phaseTest.hp2!=FIGHTERS[1].hp)return 20;
   Game hitTest(true);hitTest.p1=0;hitTest.p2=1;hitTest.hp1=FIGHTERS[0].hp;hitTest.hp2=FIGHTERS[1].hp;
   hitTest.moves1.assign(8,Move{"P","JAB",60,3,1,1});hitTest.moves2.assign(8,Move{"F","FAKE-OUT",0,1,6,1,false,false,true});
   hitTest.resolveCell();if(hitTest.hp2>=FIGHTERS[1].hp)return 12;
   Game blockTest(true);blockTest.p1=0;blockTest.p2=1;blockTest.hp1=FIGHTERS[0].hp;blockTest.hp2=FIGHTERS[1].hp;blockTest.p1X=600;blockTest.p2X=800;
   blockTest.moves1.assign(8,Move{"P","JAB",60,3,1,1});blockTest.moves2.assign(8,guard);
   blockTest.resolveCell();if(blockTest.hp1!=FIGHTERS[0].hp-18||blockTest.hp2!=FIGHTERS[1].hp)return 13;
   Game justTest(true);justTest.p1=0;justTest.p2=1;justTest.hp1=FIGHTERS[0].hp;justTest.hp2=FIGHTERS[1].hp;
   justTest.moves1.assign(8,guard);justTest.moves2.assign(8,barrage);justTest.resolveCell();
   if(justTest.hp2!=FIGHTERS[1].hp-145||justTest.slowMoUntil<=Clock::now())return 14;
   Game wallTest(true);wallTest.p1=0;wallTest.p2=1;wallTest.hp1=FIGHTERS[0].hp;wallTest.hp2=FIGHTERS[1].hp;
   wallTest.p1X=700;wallTest.p2X=wallTest.W-170;wallTest.cell=6;
   wallTest.moves1.assign(8,barrage);wallTest.moves2.assign(8,Move{"K","KICK",75,4,1,1,true});
   wallTest.resolveCell();
   if(wallTest.hp2>=FIGHTERS[1].hp||std::none_of(wallTest.log.begin(),wallTest.log.end(),[](const std::string&entry){return entry.find("WALL-SPLAT")!=std::string::npos;}))return 15;
   Game fakeTest(true);fakeTest.p1=0;fakeTest.p2=1;fakeTest.hp1=FIGHTERS[0].hp;fakeTest.hp2=FIGHTERS[1].hp;
   fakeTest.moves1.assign(8,guard);fakeTest.moves2.assign(8,guard);
   fakeTest.moves1[0]=Move{"F","FAKE-OUT",0,1,6,1,false,false,true};
   fakeTest.resolveCell();if(!fakeTest.burnNextP2)return 16;
   return 0;
  }
  explicit Game(bool self=false){loadProfile();if(!self){d=XOpenDisplay(nullptr);if(!d)throw std::runtime_error("Cannot open X display. Run from a graphical Linux desktop.");int sn=DefaultScreen(d);w=XCreateSimpleWindow(d,RootWindow(d,sn),30,30,SW,SH,2,BlackPixel(d,sn),WhitePixel(d,sn));XStoreName(d,w,"Potreby — Ivan vs Mora");XSelectInput(d,w,ExposureMask|KeyPressMask|StructureNotifyMask);wmDelete=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,w,&wmDelete,1);gc=XCreateGC(d,w,0,nullptr);font=XLoadQueryFont(d,"9x15bold");if(!font)font=XLoadQueryFont(d,"fixed");XMapWindow(d,w);XFlush(d);}}
  ~Game(){if(d){if(font)XFreeFont(d,font);XFreeGC(d,gc);XDestroyWindow(d,w);XCloseDisplay(d);}}
  int run(){while(running){while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==wmDelete)running=false;else if(e.type==KeyPress){KeySym k=XLookupKeysym(&e.xkey,0);handle(k);}}tick();render();usleep(16000);}return 0;}
};
const std::array<const char*,2> Game::DESPERATION_ROUTES={{
 "PGKPK","GPKKP"
}};
}
int main(int argc,char**argv){using namespace potreby;if(argc>1&&std::string(argv[1])=="--version"){std::cout<<"Potreby "<<POTREBY_VERSION<<"\n";return 0;}if(argc>1&&std::string(argv[1])=="--help"){std::cout<<"Potreby "<<POTREBY_VERSION<<"\n  --self-test  run deterministic gameplay tests\n  --version    print version\n  --help       print this help\n";return 0;}if(argc>1&&std::string(argv[1])=="--self-test"){
  Game dummy(true);auto check=dummy.selfTest();auto count=FIGHTERS.size();int totalHp=0;for(auto&f:FIGHTERS)totalHp+=f.hp;if(check){std::cerr<<"POTREBY SELF-TEST FAIL (case "<<check<<")\n";return 1;}
  std::cout<<"POTREBY SELF-TEST PASS\n"<<"fighters="<<count<<" arenas="<<ARENAS.size()<<" hp_checksum="<<totalHp<<"\n";
  std::cout<<"mechanics: two fighter signatures and comebacks, anti-spam, Ivan rhythm, Mora phase shift, reflected guard, Fake-Out, Just Guard and Wall-Splat tested\n";return 0;
 }
 try{Game game;return game.run();}catch(const std::exception&e){std::cerr<<"POTREBY: "<<e.what()<<"\n";return 2;}}
