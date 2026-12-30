// Potreby 0.7.0 — live tactical fighting runtime with eight 3-choice action cells.
// C++20 / X11 host with a shared pixel portrait atlas; Reaper remains the deterministic 60 Hz action target.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <png.h>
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
#include <system_error>
#include <sys/types.h>
#include <unistd.h>

#ifndef POTREBY_VERSION
#define POTREBY_VERSION "0.7.0"
#endif

namespace potreby {
constexpr int SW=1280, SH=720;
using Clock=std::chrono::steady_clock;
struct Color{int r,g,b;};
class Pcg32{
 std::uint64_t state_=0,increment_=0xDA3E39CB94B95BDBULL;
public:
 explicit Pcg32(std::uint64_t seed=0x50545242ULL){state_=0;(*this)();state_+=seed;(*this)();}
 std::uint32_t operator()(){const std::uint64_t old=state_;state_=old*6364136223846793005ULL+(increment_|1ULL);const std::uint32_t x=static_cast<std::uint32_t>(((old>>18u)^old)>>27u);const std::uint32_t rot=static_cast<std::uint32_t>(old>>59u);return (x>>rot)|(x<<((-rot)&31u));}
};
enum class Passive{Ivan,Mora,Shcherbaty,Generic,Kairo,Suri,Riff,Brakka,MasterRo,Vesper,Riot,Quill,Renji,Titan,Zuri,Voss,Pip,Sefu,Raze};
struct Fighter{
 const char* name; const char* alias; const char* archetype; const char* home;
 int hp,punch,kick,speed,guard; Color ink,accent; int sketch; Passive passive;
 const char* signature; const char* signatureName; int signatureDamage,signaturePriority; const char* mechanic; const char* desperation;
};
struct Arena{const char* name; const char* era; Color sky,ground,glow; const char* finisher;};
struct Move{
 std::string code,label; int damage,priority,kind;
 int inputCount=1; int spamPenalty=0; bool unblockable=false; bool fakeOut=false;
 bool lowAttack=false; bool evade=false; int range=180;
};
struct Particle{float x,y,vx,vy,life; int kind;};
enum class Screen{Title,Select,Plan,Fight,Result,Training,Gallery};
enum class Mode{Arcade,Versus,Training};

// Stable fighter IDs 1..30 are sourced from the canonical versioned fighter data table.
// The full-body sprite atlases are optional at load time; procedural fallback remains available.
const std::array<Fighter,30> FIGHTERS={{
 {"Ivan","THE YELLOW STANDARD","All-rounder / Counter boxer","Factory Yard",1000,68,82,7,100,{22,24,29},{255,230,0},0,Passive::Ivan,"PKP","YELLOW LINE",252,8,"Two-input links gain priority; clean rhythm routes reward timing","PGKPK"},
 {"Mora","THE VIOLET SHIFT","Trickster / Control specialist","Night Bridge",960,62,85,8,98,{34,28,52},{177,145,255},1,Passive::Mora,"KPGK","MORA SHIFT",268,9,"Signature evades low pressure; close guard reflects a measured counter","GPKKP"},
 {"Kurt","THE GLASS CANNON","Technical / Feint specialist","Arcade Hall",940,74,67,7,92,{30,44,62},{94,165,230},2,Passive::Generic,"PPKK","GLASS BREAK",242,8,"Feints chain into a high-priority punish; guard stability is deliberately low","KPGPP"},
 {"Vita","THE BLUE GUARD","Armored / Counter defender","Tower Rooftop",980,66,78,8,95,{26,44,63},{80,170,255},3,Passive::Generic,"KKPG","BLUE SENTINEL",250,8,"Stable guard absorbs pressure; heavy attacks recover more slowly","GPGKP"},
 {"R-01","THE IRON PROTOCOL","Heavy / Mechanical zoner","Factory Yard",1080,78,70,4,110,{45,50,56},{255,220,44},4,Passive::Generic,"PGGKP","IRON PULSE",278,9,"High guard and heavy impact; slow movement and costly evasions","KGPKG"},
 {"Blop","THE GOLDEN GRIN","Power / Brawler grappler","Harbor Crane",1030,75,72,5,102,{49,31,26},{255,181,64},5,Passive::Generic,"KKK","GOLD RUSH",260,8,"Heavy contact adds knockback; vulnerable to evasive control","PKKGP"},
 {"Shadow","THE BLACK VEIL","Evasive / Ambush specialist","Underground Ring",930,70,83,8,86,{20,18,34},{177,145,255},6,Passive::Generic,"GGPK","VOID STEP",246,9,"Guard-to-strike transitions gain priority; low health and guard","KPPGK"},
 {"Skech","THE NIGHT SKETCH","Trick / Range disruption","Night Bridge",1010,80,62,5,108,{25,29,38},{210,220,248},7,Passive::Generic,"GPK","INK TRAP",244,8,"Short-range traps interrupt predictable pressure; weak chase speed","PKPGG"},
 {"Vera","THE CLEAN ANSWER","Counter / Just-Guard expert","Metro Depot",970,73,79,7,105,{38,31,31},{255,211,75},8,Passive::Generic,"PKGK","CLEAN ANSWER",258,9,"Perfect guard opens a stronger counter window; rewards timing","GPKPG"},
 {"Leia","THE SIDEWIND","Agile / Angle-breaker","Neon Dock",945,60,82,9,88,{56,45,35},{221,194,136},9,Passive::Generic,"KPK","SIDEWIND",236,8,"High movement speed and evasive low routes; weaker raw power","PGKKP"},
 {"Marta","THE RED CIRCUIT","Pressure / Combo technician","Arcade Hall",950,78,68,7,92,{38,32,43},{245,129,79},10,Passive::Generic,"PKKG","RED CIRCUIT",254,8,"Multi-hit pressure builds meter faster; vulnerable to heavy attacks","GPPKG"},
 {"Nika","THE SILENT EDGE","Mid-range / Whiff punisher","Night Bridge",980,71,84,8,94,{28,27,33},{187,180,205},11,Passive::Generic,"KGP","SILENT EDGE",250,9,"Clean sidesteps open a longer counter window; standard guard","PKGKP"},
 {"Boris","THE LAST SIP","Heavy / Endurance bruiser","Factory Yard",1080,82,66,4,108,{235,238,240},{255,230,0},12,Passive::Generic,"PPGK","LAST SIP",270,8,"High endurance and punish damage; slow startup and movement","GKKPG"},
 {"Max","THE PINK MIRAGE","Rushdown / Stylish mix-up","Neon Dock",930,76,78,9,88,{37,26,45},{244,80,188},13,Passive::Generic,"KKPGK","PINK MIRAGE",265,9,"Fast mix-ups and stronger chase; vulnerable when blocked","PPPKG"},
 {"Shcherbaty","GAPJACK / THE MISSING TOOTH","Counter thief / Setup trap","Factory Yard",980,70,78,8,94,{31,31,35},{218,142,61},14,Passive::Shcherbaty,"KPGPK","LOST FRUIT",286,9,"Row Ledger steals a repeated adjacent action cell; close guard reflects 12; signature breaks guard","GPKPG"},
 {"Кайро","THE QUIET CURRENT","technical / stance-switch counter","Night Bridge",980,70,82,8,96,{27,30,38},{83,188,208},15,Passive::Kairo,"PGPK","FLOW BREAK",246,8,"Flow Break: three-or-more-beat routes gain one priority; the signature gets a bounded damage bonus.","GKKPK"},
 {"Сури","THE OPEN PALM","parry / redirection defender","Tower Rooftop",970,64,88,8,109,{27,30,38},{119,183,140},16,Passive::Suri,"GPKG","OPEN HORIZON",250,9,"Open Palm: the signature slips past low-line pressure; successful close blocks return a small fixed counter.","PKGKG"},
 {"Рифф","THE STATIC KID","rushdown / tempo chain","Arcade Hall",940,78,76,10,86,{27,30,38},{242,215,70},17,Passive::Riff,"GPKK","OFFBEAT OVERDRIVE",260,9,"Offbeat: four-beat and longer attacks gain a small damage and priority lift; low guard stays exposed.","GGPKK"},
 {"Бракка","THE RED WILDFIRE","berserker / close-range grappler","Underground Ring",1060,82,74,5,92,{27,30,38},{184,72,62},18,Passive::Brakka,"KKKPG","EMBER LOCK",280,8,"Ember Lock: at critical health, the signature gets a bounded damage increase; it is never unblockable.","GPKKG"},
 {"Мастер Ро","THE STILL MOUNTAIN","traditional / disciplined counter","16-Bit Rooftop",1000,71,81,6,112,{27,30,38},{211,179,122},19,Passive::MasterRo,"GPKGK","STILL WATER",252,8,"Still Water: early-cell mobile guard improves meter gain and trims incoming pressure; it rewards timing, not passive camping.","KKGPG"},
 {"Веспер","THE DARK TIDE","evasive / shadow counter","Night Bridge",935,68,86,9,88,{27,30,38},{87,98,121},20,Passive::Vesper,"KPGPG","DARK TIDE",256,9,"Dark Tide: the signature is an evasive strike with a short reposition; meter and recovery still apply.","PGPPK"},
 {"Райот","THE COLOUR RIOT","mix-up / feint rushdown","Neon Dock",950,79,75,9,89,{27,30,38},{194,107,219},21,Passive::Riot,"PPGKK","STATIC RIOT",260,9,"Static Riot: a successful maneuver feint gets a modest priority edge on the next legal strike; started actions are never cancelled.","KGGPP"},
 {"Квилл","THE SILENT CALCULUS","trap / tactical range control","Metro Depot",990,72,70,6,108,{27,30,38},{154,175,195},22,Passive::Quill,"PGKGP","INK VECTOR",242,9,"Ink Vector: low attacks gain a small range extension and the signature gains priority against predictable advances.","GPGPK"},
 {"Рэндзи","THE LAST FORM","traditional / multi-hit striker","Arcade Hall",990,80,83,7,99,{27,30,38},{224,93,63},23,Passive::Renji,"PPKGK","FIVE CUTS",268,8,"Five Cuts: long legal strings gain a small damage lift; the benefit does not reduce recovery.","KPPPG"},
 {"Титан","THE IRON MONOLITH","armoured / heavy anchor","Factory Yard",1100,82,76,4,115,{27,30,38},{124,148,164},24,Passive::Titan,"PGKKP","LOAD BEARING",280,8,"Load Bearing: incoming damage is slightly reduced while guarding; heavy attacks remain slow and vulnerable to repositioning.","PGGKK"},
 {"Зури","THE DANCING EDGE","agile / evasive angle-breaker","Neon Dock",950,66,89,10,87,{27,30,38},{84,168,139},25,Passive::Zuri,"KPKGP","CROSSWIND",246,9,"Crosswind: maneuver counter-windows receive an extra priority point, but only after a successful evade.","KGPGP"},
 {"Восс","THE GLASS CAPTAIN","precision / tempo-control tactician","Metro Depot",970,78,72,7,102,{27,30,38},{101,117,141},26,Passive::Voss,"GPPKK","COLD READ",254,9,"Cold Read: from the middle cells onward, the signature gains one priority point after the opponent commits to an attack.","GKKPP"},
 {"Пип","THE SMALL GIANT","low-profile / whiff punisher","Arcade Hall",920,72,74,10,84,{27,30,38},{191,154,124},27,Passive::Pip,"KPGG","BUTTON BREAK",242,9,"Button Break: low attacks gain extra range and the signature slips one low-line threat; Pip remains fragile when caught.","PGPKK"},
 {"Сефу","THE QUIET TEMPLE","focus / meter-economy defender","Tower Rooftop",1020,69,82,6,106,{27,30,38},{194,167,107},28,Passive::Sefu,"GGKPP","CALM BREATH",250,8,"Calm Breath: successful mobile guards grant extra meter; repeating the same guard line does not earn the bonus.","PKGPG"},
 {"Рейз","THE CHAIN BREAKER","anti-guard / pressure disruptor","Harbor Crane",990,80,83,8,93,{27,30,38},{197,76,76},29,Passive::Raze,"KPKPG","LOCK CRACK",270,9,"Lock Crack: signature strikes pressure mobile guard for a bounded meter and guard tax; they never become unblockable.","GPGGK"}
}};
const std::array<Arena,22> ARENAS={{
 {"FACTORY YARD","INDUSTRIAL / NIGHT",{18,22,28},{28,32,38},{255,230,0},"CRANE BREAK"},
 {"NIGHT BRIDGE","CITY / NIGHT",{18,24,40},{28,34,52},{177,145,255},"NEON RUSH"},
 {"ARCADE HALL","CITY / INDOOR",{12,28,32},{22,42,46},{65,225,224},"ARCADE SHOCK"},
 {"HARBOR CRANE","HARBOR / DUSK",{30,38,46},{48,47,48},{255,185,92},"CARGO DROP"},
 {"UNDERGROUND RING","UNDERGROUND",{26,24,29},{40,36,42},{240,240,232},"RING OUT"},
 {"TOWER ROOFTOP","ROOFTOP / WIND",{27,32,48},{38,43,60},{255,230,0},"SKYLINE BREAK"},
 {"NEON DOCK","HARBOR / RAIN",{15,25,36},{27,39,54},{90,170,255},"DOCKSIDE IMPACT"},
 {"16-BIT ROOFTOP","ARCADE / NIGHT",{26,21,43},{42,33,63},{177,145,255},"PIXEL CRASH"},
 {"METRO DEPOT","METRO / LATE",{21,27,33},{34,40,46},{255,230,0},"LAST TRAIN"},
 {"POTREBY - SUBURB ZERO","FINAL RAY / DUSK",{45,24,43},{40,38,49},{255,154,112},"PLAYGROUND COLLAPSE"},
 {"MARKET DISTRICT","FINAL RAY / MARKET",{43,25,38},{51,36,42},{255,183,83},"STALL BREAK"},
 {"FACTORY HALT","FINAL RAY / INDUSTRIAL",{34,24,37},{43,35,42},{255,92,62},"FURNACE DROP"},
 {"RAILWAY END","FINAL RAY / RAIL",{26,35,57},{38,42,55},{137,177,255},"LAST DEPARTURE"},
 {"RIVER FREEZE","FINAL RAY / WINTER",{35,45,77},{48,62,83},{166,218,255},"ICE FRACTURE"},
 {"MUSEUM OF TIME","FINAL RAY / MUSEUM",{47,35,61},{56,48,59},{255,194,99},"HOURGLASS BREAK"},
 {"TV TOWER","FINAL RAY / BROADCAST",{41,28,72},{42,39,72},{223,132,255},"SIGNAL CRASH"},
 {"ARCHIVE 404","FINAL RAY / ARCHIVE",{19,41,46},{29,47,51},{120,241,203},"INDEX FAILURE"},
 {"SLEEPING CITY","FINAL RAY / SNOW",{26,39,63},{37,48,62},{255,205,132},"SILENT RUN"},
 {"MIRROR ZONE","FINAL RAY / REFLECTION",{45,28,76},{46,38,73},{133,224,255},"DOUBLE IMAGE"},
 {"MEMORY PLANT","FINAL RAY / MEMORY",{15,48,49},{26,58,59},{96,255,203},"CORE RELEASE"},
 {"THE FINAL BLOCK","FINAL RAY / RUINS",{74,29,37},{55,35,41},{255,111,80},"BLOCK FALL"},
 {"THE LAST RAY","FINAL RAY / ECLIPSE",{87,28,43},{48,32,43},{255,85,65},"THE LAST LIGHT"}
}};

class Game{
 Display* d=nullptr; Window w=0; GC gc=0; XFontStruct* font=nullptr; XImage* portraitAtlas=nullptr;
  std::array<XImage*,2> fighterAtlases{};
  std::array<XImage*,2> fighterAtlasesFlipped{};
  std::array<Pixmap,2> fighterMasks{};
  std::array<Pixmap,2> fighterMasksFlipped{};
  Atom wmDelete{};
 std::unordered_map<unsigned,unsigned long> colorCache;
 Screen screen=Screen::Title; Mode mode=Mode::Arcade;
 int p1=0,p2=1,arena=0; int round=1,cell=0,wins=0,losses=0,storyStage=0;
 int hp1=1000,hp2=1000; bool p1Won=false,paused=false,player2Local=false;
 std::array<char,10> seq1{},seq2{}; int n1=0,n2=0; // retained by the legacy resolver regression fixtures
 std::array<char,8> choices1{},choices2{}; int focus1=0,focus2=0;
 std::vector<Move> moves1,moves2; std::vector<Particle> particles; std::vector<std::string> log;
 int p1Meter=0,p2Meter=0,counterReadyP1=0,counterReadyP2=0,lastCpuAdaptedCell=-1;
 float p1Lane=0.0f,p2Lane=0.0f,p1MoveRemainder=0.0f,p2MoveRemainder=0.0f,footstepClock=0.0f;
 std::string planHint="CHOOSE ATTACK / MANEUVER / GUARD IN ALL 8 CELLS";
 bool burnNextP1=false,burnNextP2=false;
 std::string lastActionP1,lastActionP2;
 int arenaDamageStage=0,p1X=360,p2X=920,cpuDifficulty=1;
 bool nightPreset=false;
 Clock::time_point last=Clock::now(),fightClock=Clock::now(),hitFreezeUntil{},slowMoUntil{};
 float anim=0,shake=0,hitFlash=0; std::string titleMessage="PRESS ENTER";
 std::filesystem::path savePath; unsigned seed=0x50545242u; Pcg32 rng{seed};
 int W=SW,H=SH;
 unsigned long color(Color c){unsigned key=((unsigned)c.r<<16)|((unsigned)c.g<<8)|(unsigned)c.b;auto it=colorCache.find(key);if(it!=colorCache.end())return it->second;XColor xc;xc.red=(unsigned short)(c.r*257);xc.green=(unsigned short)(c.g*257);xc.blue=(unsigned short)(c.b*257);xc.flags=DoRed|DoGreen|DoBlue;XAllocColor(d,DefaultColormap(d,DefaultScreen(d)),&xc);colorCache.emplace(key,xc.pixel);return xc.pixel;}
 void set(Color c){XSetForeground(d,gc,color(c));}
 void rect(int x,int y,int ww,int hh,Color c,bool fill=true){set(c);if(fill)XFillRectangle(d,w,gc,x,y,ww,hh);else XDrawRectangle(d,w,gc,x,y,ww,hh);}
 void line(int x1,int y1,int x2,int y2,Color c,int width=2){set(c);XSetLineAttributes(d,gc,width,LineSolid,CapRound,JoinRound);XDrawLine(d,w,gc,x1,y1,x2,y2);}
 void circle(int x,int y,int r,Color c,bool fill=true){set(c);if(fill)XFillArc(d,w,gc,x-r,y-r,r*2,r*2,0,360*64);else XDrawArc(d,w,gc,x-r,y-r,r*2,r*2,0,360*64);}
 void poly(std::vector<XPoint> pts,Color c,bool fill=true){set(c);if(fill)XFillPolygon(d,w,gc,pts.data(),(int)pts.size(),Convex,CoordModeOrigin);else XDrawLines(d,w,gc,pts.data(),(int)pts.size(),CoordModeOrigin);}
 void text(int x,int y,const std::string&s,Color c,int size=14){if(c.r+c.g+c.b<360)c={235,238,242};set(c);(void)size;if(font)XSetFont(d,gc,font->fid);XDrawString(d,w,gc,x,y,s.c_str(),(int)s.size());}
 void center(int y,const std::string&s,Color c,int size=14){int width=(int)s.size()*8;text((W-width)/2,y,s,c,size);}
 void panel(int x,int y,int ww,int hh){
  rect(x+8,y+9,ww,hh,{3,5,9});
  rect(x,y,ww,hh,{17,22,31});
  rect(x+2,y+2,ww-4,2,{43,51,65});
  rect(x,y,ww,hh,{57,67,84},false);
  rect(x+12,y+7,std::min(74,ww-24),3,{255,230,0});
  line(x+ww-24,y+7,x+ww-10,y+7,{177,145,255},2);
 }
 void label(int x,int y,const std::string&s){text(x,y,s,{255,230,0});}
 std::filesystem::path findFighterAsset(const char* filename) const{
  if(filename==nullptr||*filename=='\0')return {};
  std::vector<std::filesystem::path> roots;
  if(const char* configured=std::getenv("POTREBY_ASSET_DIR");configured&&*configured)
   roots.emplace_back(configured);
  std::error_code error;
  const auto executable=std::filesystem::read_symlink("/proc/self/exe",error);
  if(!error){
   const auto directory=executable.parent_path();
   roots.push_back(directory/"../share/potreby/fighters");
   roots.push_back(directory/"../../assets/fighters");
  }
#ifdef POTREBY_ASSET_DIR
  roots.emplace_back(POTREBY_ASSET_DIR);
#endif
  roots.emplace_back("assets/fighters");
  for(const auto& root:roots){
   error.clear();
   const auto candidate=root/filename;
   if(std::filesystem::is_regular_file(candidate,error)&&!error)return candidate;
  }
  return {};
 }
 void loadPortraitAtlas(){
  std::filesystem::path path;
  if(const char* explicitPath=std::getenv("POTREBY_FIGHTER_ATLAS");explicitPath&&*explicitPath)path=explicitPath;
  if(path.empty())path=findFighterAsset("fighters_atlas.png");
  if(path.empty())return;
  png_image image{};image.version=PNG_IMAGE_VERSION;
  if(!png_image_begin_read_from_file(&image,path.string().c_str()))return;
  image.format=PNG_FORMAT_RGB;
  if(image.width!=256||image.height!=256){png_image_free(&image);return;}
  std::vector<png_byte> pixels(PNG_IMAGE_SIZE(image));
  if(!png_image_finish_read(&image,nullptr,pixels.data(),0,nullptr)){png_image_free(&image);return;}
  const int width=(int)image.width,height=(int)image.height;
  const int depth=DefaultDepth(d,DefaultScreen(d));
  char* storage=(char*)std::calloc((size_t)width*(size_t)height,4u);
  if(!storage){png_image_free(&image);return;}
  portraitAtlas=XCreateImage(d,DefaultVisual(d,DefaultScreen(d)),(unsigned)depth,ZPixmap,0,storage,(unsigned)width,(unsigned)height,32,0);
  if(!portraitAtlas){std::free(storage);png_image_free(&image);return;}
  for(int y=0;y<height;y++)for(int x=0;x<width;x++){
   const std::size_t offset=((std::size_t)y*(std::size_t)width+(std::size_t)x)*3u;
   XPutPixel(portraitAtlas,x,y,color({pixels[offset],pixels[offset+1],pixels[offset+2]}));
  }
  png_image_free(&image);
 }
 
 void loadFighterAtlases(){
  const std::array<const char*,2> names={"fighter-sprite-atlas-1.png","fighter-sprite-atlas-2.png"};
  const int screen=DefaultScreen(d),depth=DefaultDepth(d,screen);
  auto buildMask=[&](const std::vector<png_byte>& rgba,int width,int height,bool flip)->Pixmap{
   char* memory=static_cast<char*>(std::calloc(static_cast<std::size_t>(width)*static_cast<std::size_t>(height),1u));
   if(!memory)return 0;
   XImage* bits=XCreateImage(d,DefaultVisual(d,screen),1,XYBitmap,0,memory,static_cast<unsigned>(width),static_cast<unsigned>(height),8,0);
   if(!bits){std::free(memory);return 0;}
   for(int yy=0;yy<height;++yy)for(int xx=0;xx<width;++xx){
    const int sx=flip?((xx/256)*256+(255-(xx%256))):xx;
    const std::size_t alphaOffset=(static_cast<std::size_t>(yy)*static_cast<std::size_t>(width)+static_cast<std::size_t>(sx))*4u;
    XPutPixel(bits,xx,yy,rgba[alphaOffset+3u]>=128u?1UL:0UL);
   }
   Pixmap mask=XCreatePixmap(d,w,static_cast<unsigned>(width),static_cast<unsigned>(height),1);
   if(mask){
    GC maskGc=XCreateGC(d,mask,0,nullptr);
    XSetForeground(d,maskGc,0);XFillRectangle(d,mask,maskGc,0,0,static_cast<unsigned>(width),static_cast<unsigned>(height));
    XSetForeground(d,maskGc,1);XPutImage(d,mask,maskGc,bits,0,0,0,0,static_cast<unsigned>(width),static_cast<unsigned>(height));
    XFreeGC(d,maskGc);
   }
   XDestroyImage(bits);
   return mask;
  };
  for(std::size_t index=0;index<names.size();++index){
   const std::filesystem::path path=findFighterAsset(names[index]);
   if(path.empty())continue;
   png_image image{};image.version=PNG_IMAGE_VERSION;
   if(!png_image_begin_read_from_file(&image,path.string().c_str()))continue;
   image.format=PNG_FORMAT_RGBA;
   if(image.width!=1280||image.height!=864){png_image_free(&image);continue;}
   std::vector<png_byte> rgba(PNG_IMAGE_SIZE(image));
   if(!png_image_finish_read(&image,nullptr,rgba.data(),0,nullptr)){png_image_free(&image);continue;}
   const int width=static_cast<int>(image.width),height=static_cast<int>(image.height);
   char* memory=static_cast<char*>(std::calloc(static_cast<std::size_t>(width)*static_cast<std::size_t>(height),4u));
   if(!memory){png_image_free(&image);continue;}
   XImage* atlas=XCreateImage(d,DefaultVisual(d,screen),static_cast<unsigned>(depth),ZPixmap,0,memory,static_cast<unsigned>(width),static_cast<unsigned>(height),32,0);
   if(!atlas){std::free(memory);png_image_free(&image);continue;}
   char* flippedMemory=static_cast<char*>(std::calloc(static_cast<std::size_t>(width)*static_cast<std::size_t>(height),4u));
   if(!flippedMemory){XDestroyImage(atlas);png_image_free(&image);continue;}
   XImage* flipped=XCreateImage(d,DefaultVisual(d,screen),static_cast<unsigned>(depth),ZPixmap,0,flippedMemory,static_cast<unsigned>(width),static_cast<unsigned>(height),32,0);
   if(!flipped){std::free(flippedMemory);XDestroyImage(atlas);png_image_free(&image);continue;}
   for(int yy=0;yy<height;++yy)for(int xx=0;xx<width;++xx){
    const std::size_t offset=(static_cast<std::size_t>(yy)*static_cast<std::size_t>(width)+static_cast<std::size_t>(xx))*4u;
    const unsigned alpha=rgba[offset+3u];
    const unsigned long pixel=alpha<8u?0UL:color({rgba[offset],rgba[offset+1u],rgba[offset+2u]});
    XPutPixel(atlas,xx,yy,pixel);
    XPutPixel(flipped,width-1-xx,yy,pixel);
   }
   png_image_free(&image);
   Pixmap mask=buildMask(rgba,width,height,false);
   Pixmap flippedMask=buildMask(rgba,width,height,true);
   if(!mask||!flippedMask){
    if(mask)XFreePixmap(d,mask);if(flippedMask)XFreePixmap(d,flippedMask);
    XDestroyImage(atlas);XDestroyImage(flipped);continue;
   }
   fighterAtlases[index]=atlas;fighterAtlasesFlipped[index]=flipped;
   fighterMasks[index]=mask;fighterMasksFlipped[index]=flippedMask;
  }
 }
 
 void drawPortrait(int x,int y,int fighter){
  if(fighter==14){
   rect(x,y,64,64,{19,21,26});rect(x,y,64,64,{218,142,61},false);
   poly({{(short)(x+12),(short)(y+11)},{(short)(x+50),(short)(y+8)},{(short)(x+56),(short)(y+37)},{(short)(x+44),(short)(y+54)},{(short)(x+19),(short)(y+51)},{(short)(x+8),(short)(y+30)}},{47,46,49},true);
   line(x+19,y+34,x+45,y+34,{218,142,61},4);rect(x+23,y+30,7,8,{242,207,153});
   for(int i=0;i<3;i++)line(x+14+i*6,y+14,x+18+i*6,y+23,{218,142,61},2);
   rect(x+43,y+39,12,12,{105,111,118});rect(x+46,y+42,7,6,{218,142,61});return;
  }
  if(fighter>=15&&fighter<30&&fighterAtlases[1]&&fighterMasks[1]){
   const int cell=fighter-15,sx=(cell%5)*256,sy=(cell/5)*288;
   XSetClipMask(d,gc,fighterMasks[1]);XSetClipOrigin(d,gc,x-(sx+92),y-(sy+18));
   XPutImage(d,w,gc,fighterAtlases[1],sx+92,sy+18,x,y,64,64);
   XSetClipMask(d,gc,None);XSetClipOrigin(d,gc,0,0);return;
  }
  if(!portraitAtlas||fighter<0||fighter>=14)return;
  const int sx=(fighter%4)*64,sy=(fighter/4)*64;
  XPutImage(d,w,gc,portraitAtlas,sx,sy,x,y,64,64);
 }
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
  std::filesystem::create_directories(dir);
  savePath=dir/"profile.dat";
  std::error_code ec;
  if(!std::filesystem::exists(savePath,ec)){
   const auto legacy=legacyProfilePath();
   if(!legacy.empty())std::filesystem::copy_file(legacy,savePath,std::filesystem::copy_options::none,ec);
  }
  std::ifstream f(savePath);
  int loadedWins=0,loadedLosses=0;
  if(f&&(f>>loadedWins>>loadedLosses)&&loadedWins>=0&&loadedLosses>=0){wins=loadedWins;losses=loadedLosses;}
 }
 void saveProfile(){std::filesystem::create_directories(savePath.parent_path());auto tmp=savePath;tmp+=".tmp";{std::ofstream f(tmp);f<<wins<<" "<<losses<<"\n";}std::filesystem::rename(tmp,savePath);}
 void addLog(const std::string&s){log.push_back(s);if(log.size()>6)log.erase(log.begin());}
 int maxHp(int who)const{return FIGHTERS[who].hp;}
 void makeParticles(float x,float y,int count,int kind){for(int i=0;i<count;i++){float a=(float)(rng()%628)/100.f;float speed=1.2f+static_cast<float>(rng()%50)/10.f;particles.push_back({x,y,std::cos(a)*speed,std::sin(a)*speed,0.55f+static_cast<float>(rng()%45)/100.f,kind});}if(particles.size()>320)particles.erase(particles.begin(),particles.begin()+static_cast<std::ptrdiff_t>(particles.size()-320));}
 void resetRoundMechanics(){
  burnNextP1=burnNextP2=false;lastActionP1.clear();lastActionP2.clear();
 }
 void initFight(){hp1=maxHp(p1);hp2=maxHp(p2);round=1;cell=0;n1=n2=0;seq1.fill(0);seq2.fill(0);choices1.fill(0);choices2.fill(0);focus1=focus2=0;moves1.clear();moves2.clear();particles.clear();log.clear();arenaDamageStage=0;p1X=360;p2X=920;p1Meter=p2Meter=0;counterReadyP1=counterReadyP2=0;lastCpuAdaptedCell=-1;p1Lane=p2Lane=0.0f;p1MoveRemainder=p2MoveRemainder=footstepClock=0.0f;slowMoUntil=Clock::time_point{};resetRoundMechanics();planHint="CHOOSE ATTACK / MANEUVER / GUARD IN ALL 8 CELLS";addLog(FIGHTERS[p1].name+std::string(" VS ")+FIGHTERS[p2].name+" — EIGHT TACTICAL CELLS.");screen=Screen::Plan;fightClock=Clock::now();}
 static bool isAttack(const Move&m){return m.kind!=0&&m.kind!=6&&m.kind!=7&&m.kind!=8;}
 static bool isJustGuard(const Move&defender,const Move&attacker){return defender.kind==0&&isAttack(attacker)&&!attacker.unblockable&&attacker.priority>=9;}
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
   if(desperation&&i+5<=10&&std::equal(FIGHTERS[who].desperation,FIGHTERS[who].desperation+5,s.begin()+i))push(FIGHTERS[who].desperation,"DESPERATION RHYTHM",280,8,5,5,false,false,false,true);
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
 bool validChoice(char choice)const{return choice=='A'||choice=='M'||choice=='G';}
 int signatureCost(int who)const{static constexpr std::array<int,30> costs={42,46,48,45,56,50,52,49,45,50,44,46,54,47,48,46,47,48,55,49,50,48,50,50,56,48,48,46,52,51};return costs[static_cast<std::size_t>(std::clamp(who,0,29))];}
 Move makeChoiceMove(char choice,int who,int slot,int currentHp,int&meter){
  const Fighter&fighter=FIGHTERS[who];
  if(choice=='M'){
   Move move{"M","ANGLE BREAK / REPOSITION",0,8,7};
   move.evade=true;move.fakeOut=true;move.range=270;return move;
  }
  if(choice=='G'){
   Move move{"G","MOBILE GUARD / FOOTWORK",0,10,0};
   move.inputCount=1;move.range=0;return move;
  }
  const int cost=signatureCost(who);
  const bool signatureReady=meter>=cost&&(slot%4==3||currentHp*100<maxHp(who)*55);
  if(signatureReady){
   meter-=cost;
   Move move{fighter.signature,fighter.signatureName,fighter.signatureDamage,fighter.signaturePriority,4};
   move.inputCount=static_cast<int>(std::char_traits<char>::length(fighter.signature));
   move.unblockable=who==14;move.range=250;move.evade=(who==20||who==27);
   return move;
  }
  const bool low=(slot%2)==1;
  Move move{low?"K":"P",low?"LOW KICK":"JAB",low?fighter.kick:fighter.punch,low?4:5,1};
  move.inputCount=1;move.lowAttack=low;move.range=low?218:188;if(who==22&&low)move.range+=18;if(who==27&&low)move.range+=28;
  return move;
 }
 std::vector<Move> buildMoves(const std::array<char,8>&choices,int who,int currentHp,int&meter,int&counterReady){
  std::vector<Move> result;result.reserve(8);
  for(int slot=0;slot<8;slot++){
   Move move=makeChoiceMove(choices[static_cast<std::size_t>(slot)],who,slot,currentHp,meter);
   if(counterReady>0&&isAttack(move)){
    move.priority=std::min(11,move.priority+2);move.damage=move.damage*110/100;
    move.label+=" / COUNTER WINDOW";counterReady=0;
   }
   result.push_back(std::move(move));
  }
  return result;
 }
 void cpuPlan(){
  choices2.fill('G');
  int playerAttackRun=0,playerGuardRun=0;
  const int initialDistance=std::abs(p2X-p1X);
  for(int slot=0;slot<8;slot++){
   const char human=choices1[static_cast<std::size_t>(slot)];
   const int roll=static_cast<int>(rng()%100);
   char choice=roll<48?'A':roll<73?'M':'G';
   if(cpuDifficulty>=1){
    if(human=='A'&&initialDistance<300)choice=(cpuDifficulty>=2&&roll<72)?'M':'G';
    else if(human=='G')choice=initialDistance>220?'M':(roll<72?'A':'M');
    else if(human=='M')choice=initialDistance<255?'A':'M';
    if(hp2*100<maxHp(p2)*38&&initialDistance<260)choice='G';
   }
   if(cpuDifficulty>=2){
    if(playerAttackRun>=2)choice='M';
    if(playerGuardRun>=2)choice='M';
    if(human=='M'&&initialDistance>170)choice='A';
    if(FIGHTERS[p2].speed>=8&&human=='A'&&roll<88)choice='M';
    if(FIGHTERS[p2].speed<=5&&initialDistance>235)choice='M';
   }
   if(initialDistance>370&&choice=='A')choice='M';
   choices2[static_cast<std::size_t>(slot)]=choice;
   playerAttackRun=human=='A'?playerAttackRun+1:0;
   playerGuardRun=human=='G'?playerGuardRun+1:0;
  }
  int meter=p2Meter;
  moves2=buildMoves(choices2,p2,hp2,meter,counterReadyP2);
  p2Meter=meter;
 }
 void startResolution(){
  const bool playerOneReady=std::all_of(choices1.begin(),choices1.end(),[&](char value){return validChoice(value);});
  const bool playerTwoReady=!player2Local||std::all_of(choices2.begin(),choices2.end(),[&](char value){return validChoice(value);});
  if(!playerOneReady||!playerTwoReady){planHint="COMPLETE ALL 8 CELLS BEFORE STARTING THE ROUND";return;}
  int meter=p1Meter;
  moves1=buildMoves(choices1,p1,hp1,meter,counterReadyP1);
  p1Meter=meter;
  if(player2Local){
   meter=p2Meter;moves2=buildMoves(choices2,p2,hp2,meter,counterReadyP2);p2Meter=meter;
  }else cpuPlan();
  cell=0;lastCpuAdaptedCell=-1;screen=Screen::Fight;fightClock=Clock::now();log.clear();
  addLog("ROUND "+std::to_string(round)+" — LIVE TACTICAL FIGHT!");
 }
 void adaptCpuCell(){
  if(player2Local||moves1.size()!=8||moves2.size()!=8||cell>=8||cell==lastCpuAdaptedCell)return;
  lastCpuAdaptedCell=cell;
  const std::size_t index=static_cast<std::size_t>(cell);
  const Move&human=moves1[index];
  const Move&planned=moves2[index];
  if(planned.code==FIGHTERS[p2].signature)return;
  const int distance=std::abs(p1X-p2X);
  char choice=choices2[index];
  if(cpuDifficulty>=1){
   if(hp2*100<maxHp(p2)*35&&distance<260)choice='G';
   else if(isAttack(human)&&distance<=human.range+45)choice=cpuDifficulty>=2?'M':'G';
   else if(human.kind==0&&distance<=270)choice='M';
   else if(human.kind==7&&distance>200)choice='A';
  }
  if(cpuDifficulty>=2){
   if(human.kind==0&&distance<=270)choice='M';
   else if(isAttack(human)&&distance<=260)choice='M';
   else if(human.kind==7&&distance<=220)choice='A';
  }
  if(choice==choices2[index])return;
  int meter=p2Meter;
  Move response=makeChoiceMove(choice,p2,cell,hp2,meter);
  moves2[index]=std::move(response);
  choices2[index]=choice;
  p2Meter=meter;
  const std::string actionLabel=choice=='A'?"ATTACK":choice=='M'?"MANEUVER / FEINT":"MOBILE GUARD";
  addLog("CPU READS POSITION — "+actionLabel);
 }
 void updateCombatMovement(float dt){
  if(moves1.size()!=8||moves2.size()!=8||dt<=0.0f)return;
  adaptCpuCell();
  const Move&a=moves1[static_cast<std::size_t>(std::min(cell,7))];
  const Move&b=moves2[static_cast<std::size_t>(std::min(cell,7))];
  const float distance=static_cast<float>(std::abs(p2X-p1X));
  auto drive=[&](const Move&self,const Move&opponent,bool left,float speed,float phase){
   const float toward=left?1.0f:-1.0f;
   float intent=0.0f;
   if(self.kind==7){
    if(isAttack(opponent)&&distance<300.0f)intent=-toward*0.95f;
    else if(distance>235.0f)intent=toward*0.95f;
    else intent=(cell%2==0?-toward:toward)*0.62f;
   }else if(isAttack(self)){
    if(distance>static_cast<float>(self.range-14))intent=toward;
    else if(distance<112.0f)intent=-toward*0.24f;
    else intent=toward*0.14f;
   }else if(self.kind==0){
    if(isAttack(opponent)&&distance<270.0f)intent=-toward*0.58f;
    else if(distance>235.0f)intent=toward*0.68f;
    else intent=toward*0.12f;
   }
   const float footwork=std::sin(anim*4.2f+phase)*0.24f;
   return (intent+footwork)*speed;
  };
  const float p1Speed=static_cast<float>(FIGHTERS[p1].speed)*19.0f;
  const float p2Speed=static_cast<float>(FIGHTERS[p2].speed)*19.0f;
  p1MoveRemainder+=drive(a,b,true,p1Speed,0.7f)*dt;
  p2MoveRemainder+=drive(b,a,false,p2Speed,2.1f)*dt;
  const int p1Step=static_cast<int>(p1MoveRemainder);
  const int p2Step=static_cast<int>(p2MoveRemainder);
  p1MoveRemainder-=static_cast<float>(p1Step);
  p2MoveRemainder-=static_cast<float>(p2Step);
  p1X=std::clamp(p1X+p1Step,150,W-170);
  p2X=std::clamp(p2X+p2Step,150,W-170);
  if(p2X-p1X<104){
   const int mid=(p1X+p2X)/2;
   p1X=std::max(150,mid-52);p2X=std::min(W-170,mid+52);
  }
  p1Lane=std::sin(anim*4.0f+0.4f)*(a.kind==7?18.0f:7.0f);
  p2Lane=std::sin(anim*4.0f+2.2f)*(b.kind==7?18.0f:7.0f);
  footstepClock+=dt;
  if(footstepClock>=0.28f){
   footstepClock=0.0f;
   if(a.kind==7||isAttack(a))makeParticles(static_cast<float>(p1X),498.0f,2,1);
   if(b.kind==7||isAttack(b))makeParticles(static_cast<float>(p2X),498.0f,2,1);
  }
 }
 void recordMatch(){std::filesystem::create_directories(savePath.parent_path());std::ofstream f(savePath.parent_path()/"last_match.log");f<<"potreby.match.v4\nseed="<<seed<<"\n"<<FIGHTERS[p1].name<<" vs "<<FIGHTERS[p2].name<<"\n"<<ARENAS[arena].name<<"\n";for(int i=0;i<8;i++)f<<i+1<<": "<<moves1[i].code<<" / "<<moves2[i].code<<"\n";f<<"winner="<<(p1Won?FIGHTERS[p1].name:FIGHTERS[p2].name)<<"\n";}
 void finish(bool playerWin){p1Won=playerWin;screen=Screen::Result;if(playerWin)wins++;else losses++;saveProfile();recordMatch();}
 void successfulBlock(bool defenderLeft,const Move&incoming){
  int defender=defenderLeft?p1:p2;
  int attacker=defenderLeft?p2:p1;
  int defenderX=defenderLeft?p1X:p2X;
  int attackerX=defenderLeft?p2X:p1X;
  int&attackerHp=defenderLeft?hp2:hp1;
  int&defenderMeter=defenderLeft?p1Meter:p2Meter;
  if((FIGHTERS[defender].passive==Passive::Mora)&&std::abs(defenderX-attackerX)<=270){
   attackerHp=std::max(0,attackerHp-18);
   addLog("MORA: VIOLET GUARD / 18 REFLECT");
   makeParticles(static_cast<float>(defenderLeft?defenderX+40:defenderX-40),430.0f,8,0);
  }else if((FIGHTERS[defender].passive==Passive::Shcherbaty)&&std::abs(defenderX-attackerX)<=270){
   attackerHp=std::max(0,attackerHp-12);
   addLog("SHCHERBATY: PICKPOCKET GUARD / 12 REFLECT");
   makeParticles(static_cast<float>(defenderLeft?defenderX+40:defenderX-40),430.0f,8,0);
  }else if(FIGHTERS[defender].passive==Passive::Suri&&std::abs(defenderX-attackerX)<=210){
   attackerHp=std::max(0,attackerHp-8);
   addLog("SURI: OPEN PALM / 8 REDIRECT");
  }
  defenderMeter=std::min(100,defenderMeter+4);
  if(FIGHTERS[defender].passive==Passive::MasterRo)defenderMeter=std::min(100,defenderMeter+2);
  if(FIGHTERS[defender].passive==Passive::Titan)defenderMeter=std::min(100,defenderMeter+2);
  if(FIGHTERS[defender].passive==Passive::Sefu&&std::abs(defenderX-attackerX)>120)defenderMeter=std::min(100,defenderMeter+3);
  if(FIGHTERS[defender].passive==Passive::Raze&&attacker==29&&incoming.code==FIGHTERS[attacker].signature){
   defenderMeter=std::max(0,defenderMeter-7);
   addLog("RAZE: LOCK CRACK / 7 METER TAX");
  }
  (void)incoming;
 }
 void applyPassive(Move&m,int fighter,bool left,int currentHp){
  if(!isAttack(m))return;
  const Fighter&f=FIGHTERS[fighter];
  const Move* opponentMove=nullptr;
  if(left&&moves2.size()==8)opponentMove=&moves2[static_cast<std::size_t>(std::min(cell,7))];
  else if(!left&&moves1.size()==8)opponentMove=&moves1[static_cast<std::size_t>(std::min(cell,7))];
  if(f.passive==Passive::Ivan&&m.inputCount==2){m.priority++;m.label+=" / IVAN RHYTHM";}
  if(f.passive==Passive::Ivan&&m.code==f.signature)m.damage=m.damage*108/100;
  if(f.passive==Passive::Mora&&m.evade)m.priority++;
  if(f.passive==Passive::Mora&&m.code==f.signature){m.evade=true;m.label+=" / PHASE SHIFT";}
  if(f.passive==Passive::Mora&&(cell==3||cell==7))m.priority=std::max(1,11-m.priority);
  if(f.passive==Passive::Ivan&&currentHp*100<maxHp(fighter)*35&&m.inputCount==5){m.damage=m.damage*115/100;m.unblockable=true;m.label+=" / LAST STAND";}
  if(f.passive==Passive::Shcherbaty&&m.code==f.signature){m.damage=m.damage*112/100;m.unblockable=true;m.label+=" / GUARD BREAK";}
  if(f.passive==Passive::Kairo&&m.inputCount>=4){m.priority=std::min(11,m.priority+1);m.label+=" / FLOW READ";}
  if(f.passive==Passive::Riff&&m.code==f.signature&&m.inputCount>=4){m.priority=std::min(11,m.priority+1);m.damage=m.damage*105/100;m.label+=" / OFFBEAT";}
  if(f.passive==Passive::Brakka&&m.code==f.signature&&currentHp*100<maxHp(fighter)*30){m.damage=m.damage*108/100;m.label+=" / WILDFIRE";}
  if(f.passive==Passive::Suri&&m.code==f.signature){m.evade=true;m.lowAttack=false;m.label+=" / OPEN PALM";}
  if(f.passive==Passive::Vesper&&m.code==f.signature){m.evade=true;m.label+=" / DARK TIDE";}
  if(f.passive==Passive::Pip&&m.code==f.signature){m.evade=true;m.label+=" / BUTTON BREAK";}
  if(f.passive==Passive::Renji&&m.inputCount>=4){m.damage=m.damage*106/100;m.label+=" / FIVE CUTS";}
  if(f.passive==Passive::Voss&&m.code==f.signature&&cell>=3&&opponentMove&&isAttack(*opponentMove)){m.priority=std::min(11,m.priority+1);m.label+=" / COLD READ";}
  if(f.passive==Passive::Quill&&m.lowAttack)m.range+=18;
  if(f.passive==Passive::Riot&&m.code=="M")m.fakeOut=true;
  (void)left;
 }
 void hit(bool left,Move m,const Move&defenderMove){
  if(!isAttack(m))return;
  int&target=left?hp2:hp1;
  int source=left?p1:p2;
  int victim=left?p2:p1;
  const int attackerX=left?p1X:p2X;
  const int defenderX=left?p2X:p1X;
  if(std::abs(attackerX-defenderX)>m.range){
   addLog(std::string(FIGHTERS[source].name)+"  "+m.label+"  WHIFF");
   makeParticles(static_cast<float>(attackerX),450.0f,4,1);return;
  }
  if(defenderMove.kind==0&&!m.unblockable){
   addLog("BLOCK! NO DAMAGE");
   makeParticles(left?860:420,425,9,1);
   successfulBlock(!left,m);
   return;
  }
  if((FIGHTERS[victim].passive==Passive::Mora||FIGHTERS[victim].passive==Passive::Suri)&&(cell==1||cell==2)&&m.lowAttack){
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
  if(FIGHTERS[victim].passive==Passive::Titan)dmg=dmg*94/100;
  if(!m.unblockable)dmg=dmg*100/(100+std::max(0,guard-90)/4);
  target=std::max(0,target-std::max(1,dmg));
  if(left){p1Meter=std::min(100,p1Meter+8);p2Meter=std::min(100,p2Meter+2);}
  else{p2Meter=std::min(100,p2Meter+8);p1Meter=std::min(100,p1Meter+2);}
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
  if(burnNextP1){a={"—","INITIATIVE LOST",0,0,8,0};burnNextP1=false;addLog("P1 LOSES ONE INITIATIVE CELL");}
  if(burnNextP2){b={"—","INITIATIVE LOST",0,0,8,0};burnNextP2=false;addLog("P2 LOSES ONE INITIATIVE CELL");}
  applyPassive(a,p1,true,hp1);applyPassive(b,p2,false,hp2);
  const int spacing=std::abs(p1X-p2X);
  if(a.fakeOut&&b.kind==0&&spacing<=a.range){burnNextP2=true;addLog("P1 MANEUVER FEINT: P2 NEXT CELL DISRUPTED");if(p1==21&&cell<7&&isAttack(moves1[static_cast<std::size_t>(cell+1)])){moves1[static_cast<std::size_t>(cell+1)].priority=std::min(11,moves1[static_cast<std::size_t>(cell+1)].priority+2);addLog("RIOT: FEINT-TO-STRIKE WINDOW");}}
  if(b.fakeOut&&a.kind==0&&spacing<=b.range){burnNextP1=true;addLog("P2 MANEUVER FEINT: P1 NEXT CELL DISRUPTED");if(p2==21&&cell<7&&isAttack(moves2[static_cast<std::size_t>(cell+1)])){moves2[static_cast<std::size_t>(cell+1)].priority=std::min(11,moves2[static_cast<std::size_t>(cell+1)].priority+2);addLog("RIOT: FEINT-TO-STRIKE WINDOW");}}
  const bool p1CanEvade=a.kind==7||(a.evade&&((p1==16&&b.lowAttack)||(p1==20)||(p1==27&&b.lowAttack)));
  const bool p2CanEvade=b.kind==7||(b.evade&&((p2==16&&a.lowAttack)||(p2==20)||(p2==27&&a.lowAttack)));
  const bool p1Dodge=p1CanEvade&&isAttack(b)&&b.priority<9&&spacing<=b.range;
  const bool p2Dodge=p2CanEvade&&isAttack(a)&&a.priority<9&&spacing<=a.range;
  if(p1Dodge){
   counterReadyP1=1;p1Meter=std::min(100,p1Meter+5);if(p1==25&&cell<7&&isAttack(moves1[static_cast<std::size_t>(cell+1)]))moves1[static_cast<std::size_t>(cell+1)].priority=std::min(11,moves1[static_cast<std::size_t>(cell+1)].priority+1);makeParticles(static_cast<float>(p1X),420.0f,12,0);
   addLog("P1 ANGLE BREAK — ATTACK EVADED / COUNTER WINDOW");
  }else if(p2Dodge){
   counterReadyP2=1;p2Meter=std::min(100,p2Meter+5);if(p2==25&&cell<7&&isAttack(moves2[static_cast<std::size_t>(cell+1)]))moves2[static_cast<std::size_t>(cell+1)].priority=std::min(11,moves2[static_cast<std::size_t>(cell+1)].priority+1);makeParticles(static_cast<float>(p2X),420.0f,12,0);
   addLog("P2 ANGLE BREAK — ATTACK EVADED / COUNTER WINDOW");
  }else if(a.kind==7&&b.kind==7){
   p1Meter=std::min(100,p1Meter+2);p2Meter=std::min(100,p2Meter+2);addLog("DOUBLE REPOSITION — BOTH FIGHTERS RESET THE ANGLE");
  }else if(a.kind==7&&isAttack(b)){hit(false,b,a);}
  else if(b.kind==7&&isAttack(a)){hit(true,a,b);}
  else if(a.kind==7||b.kind==7){
   if(a.kind==7)p1Meter=std::min(100,p1Meter+3);
   if(b.kind==7)p2Meter=std::min(100,p2Meter+3);
   addLog("FOOTWORK — DISTANCE AND ANGLE CHANGED");
  }else if(isJustGuard(a,b)&&spacing<=b.range){successfulBlock(true,b);justGuard(true);}
  else if(isJustGuard(b,a)&&spacing<=a.range){successfulBlock(false,a);justGuard(false);}
  else if(isAttack(a)&&a.unblockable&&b.kind==0){hit(true,a,b);}
  else if(isAttack(b)&&b.unblockable&&a.kind==0){hit(false,b,a);}
  else if(a.kind==0&&isAttack(b)&&spacing<=b.range){successfulBlock(true,b);addLog("P1 MOBILE GUARD / BLOCK");}
  else if(b.kind==0&&isAttack(a)&&spacing<=a.range){successfulBlock(false,a);addLog("P2 MOBILE GUARD / BLOCK");}
  else if(a.kind==0&&b.kind==0){p1Meter=std::min(100,p1Meter+2);p2Meter=std::min(100,p2Meter+2);addLog("DOUBLE GUARD — CONSTANT FOOTWORK, NO STALEMATE");}
  else if(a.priority>b.priority){hit(true,a,b);}
  else if(b.priority>a.priority){hit(false,b,a);}
  else{hit(true,a,b);if(hp1>0&&hp2>0)hit(false,b,a);}
  if(FIGHTERS[p1].passive==Passive::Shcherbaty&&isAttack(b)&&!lastActionP2.empty()&&b.code==lastActionP2){burnNextP2=true;addLog("ROW LEDGER: P2 REPEATED ACTION / NEXT CELL STOLEN");}
  if(FIGHTERS[p2].passive==Passive::Shcherbaty&&isAttack(a)&&!lastActionP1.empty()&&a.code==lastActionP1){burnNextP1=true;addLog("ROW LEDGER: P1 REPEATED ACTION / NEXT CELL STOLEN");}
  if(a.kind==0)p1Meter=std::min(100,p1Meter+1);
  if(b.kind==0)p2Meter=std::min(100,p2Meter+1);
  lastActionP1=isAttack(a)?a.code:std::string{};
  lastActionP2=isAttack(b)?b.code:std::string{};
  if(hp1<=0||hp2<=0){if(hp1<=0&&hp2<=0)finish(false);else finish(hp1>0);return;}
  cell++;if(cell>=8){if(hp1==hp2){if(round%3==0&&arenaDamageStage<3)++arenaDamageStage;round++;addLog("DRAW — NEXT ROUND");initNextRound();}else finish(hp1>hp2);}
 }
 void initNextRound(){n1=n2=0;seq1.fill(0);seq2.fill(0);choices1.fill(0);choices2.fill(0);focus1=focus2=0;moves1.clear();moves2.clear();counterReadyP1=counterReadyP2=0;lastCpuAdaptedCell=-1;resetRoundMechanics();cell=0;planHint="CHOOSE ATTACK / MANEUVER / GUARD IN ALL 8 CELLS";screen=Screen::Plan;fightClock=Clock::now();}

 void drawPaper(){
  rect(0,0,W,H,{7,10,16});
  const Color low={16,21,31};
  for(int band=0;band<24;++band){
   const int y0=band*30;
   const Color shade={
    (9*(23-band)+low.r*band)/23,
    (12*(23-band)+low.g*band)/23,
    (19*(23-band)+low.b*band)/23
   };
   rect(0,y0,W,31,shade);
  }
  for(int y=28;y<H;y+=40)line(0,y,W,y,{20,27,39},1);
  for(int x=48;x<W;x+=160)line(x,0,x,H,{17,24,35},1);
  circle(1040,270,215,{28,38,56},false);
  circle(1040,270,170,{25,34,49},false);
  line(0,530,W,390,{25,34,49},1);
  line(0,600,W,458,{20,29,42},1);
  rect(0,0,W,4,{255,230,0});
  rect(0,H-4,W,4,{23,31,44});
 }
 void drawLogo(int y){
  center(y,"P O T R E B Y",{245,246,248});
  text(115,y+28,"30 FIGHTERS     —     DAK FIGHTING PROJECT",{255,230,0});
 }
 void drawTitle(){
  drawPaper();drawLogo(95);
  text(115,240,"15 ACTIVE FIGHTERS. 15 CONCEPT ENTRIES. 22 ARENAS.",{245,246,248});
  text(115,278,"CHOOSE YOUR FIGHTER. WRITE THE LAST PANEL.",{255,230,0});
  text(115,333,"ATTACK. MANEUVER. MOBILE GUARD.",{176,182,191});
  text(115,362,"EIGHT CELLS. THREE CHOICES. A LIVE FIGHT.",{176,182,191});
  panel(115,415,480,205);
  text(142,455,"[1]  ARCADE / STORY RUN",{245,246,248});
  text(142,493,"[2]  LOCAL VERSUS",{245,246,248});
  text(142,531,"[3]  TRAINING DOJO",{245,246,248});
  text(142,569,"[4]  FIGHTER GALLERY",{245,246,248});
  text(142,600,"ENTER: START     ESC: QUIT",{255,230,0});
  drawHero();
  text(850,590,"WINS  "+std::to_string(wins)+"     LOSSES  "+std::to_string(losses),{245,246,248});
  text(115,666,"ROSTER: 30 PLAYABLE FIGHTERS / 14 PORTRAITS / PROCEDURAL FULL-BODY FALLBACK",{176,182,191});
 }
 void drawSelect(){
  drawPaper();label(24,38,"FIGHTER SELECT / 15 ACTIVE + 15 LIBRARY CONCEPTS");
  text(24,65,"P1: ARROWS OR A/D   P2: I/J/K/L   UP/DOWN: ROW   [ ]: ARENA   1-3: CPU   ENTER: LOCK IN",{190,196,205});
  text(24,91,"P1  "+std::string(FIGHTERS[p1].name),{255,230,0});
  text(230,91,"P2 / CPU  "+std::string(FIGHTERS[p2].name),{177,145,255});
  for(int i=0;i<static_cast<int>(FIGHTERS.size());++i){
   const int col=i%6,row=i/6,x=24+col*205,y=108+row*90;
   const Fighter&f=FIGHTERS[static_cast<std::size_t>(i)];
   const bool selectedP1=i==p1,selectedP2=i==p2;
   rect(x+4,y+5,197,82,{3,5,9});
   rect(x,y,197,82,selectedP1?Color{35,34,22}:selectedP2?Color{34,29,47}:Color{15,20,29});
   rect(x,y,197,82,selectedP1?Color{255,230,0}:selectedP2?Color{177,145,255}:Color{55,65,81},false);
   rect(x,y,4,82,selectedP1?Color{255,230,0}:selectedP2?Color{177,145,255}:Color{40,49,64});
   drawPortrait(x+8,y+9,i);
   text(x+80,y+20,f.name,{245,246,248});
   text(x+80,y+40,std::string(f.alias).substr(0,17),f.accent);
   text(x+80,y+60,std::string(f.archetype).substr(0,18),{178,188,204});
   text(x+9,y+78,"#"+std::to_string(i+1),{145,157,175});
   if(selectedP1)text(x+151,y+78,"P1",{255,230,0});
   else if(selectedP2)text(x+151,y+78,"P2",{177,145,255});
  }
  panel(24,565,1232,122);
  text(45,591,"ARENA: "+std::string(ARENAS[arena].name),{245,246,248});
  text(410,591,"CPU: "+std::to_string(cpuDifficulty+1),{190,196,205});
  text(600,591,nightPreset?"NIGHT PRESET":"DAY PRESET",{255,230,0});
  text(45,620,"P1 "+std::string(FIGHTERS[p1].signatureName)+"  ["+FIGHTERS[p1].signature+"]",FIGHTERS[p1].accent);
  text(650,620,"P2 "+std::string(FIGHTERS[p2].signatureName)+"  ["+FIGHTERS[p2].signature+"]",FIGHTERS[p2].accent);
  text(45,650,"15 ACTIVE + 15 CONCEPTS  /  22 ARENAS  /  13 FINAL RAY STAGES",{183,183,183});
  text(45,675,"UP/DOWN MOVE BY SIX. LEFT/RIGHT MOVE ONE. P2 USE I/J/K/L.",{183,183,183});
 }
 void drawChoiceBoard(int x,int y,const std::array<char,8>&choices,int focus,Color tint){
  for(int i=0;i<8;++i){
   const int bx=x+i*68;
   const char value=choices[static_cast<std::size_t>(i)];
   const bool active=i==focus;
   Color fill=value=='A'?Color{62,51,18}:value=='M'?Color{42,39,66}:value=='G'?Color{28,54,43}:Color{22,29,41};
   Color ink=value=='A'?Color{255,230,0}:value=='M'?Color{191,174,255}:value=='G'?Color{135,220,174}:Color{131,145,166};
   rect(bx,y,60,68,fill);
   rect(bx,y,60,68,active?tint:Color{62,73,92},false);
   rect(bx,y,60,3,active?tint:Color{45,55,73});
   text(bx+8,y+18,"CELL",{156,168,187});
   text(bx+24,y+48,value=='A'?"A":value=='M'?"M":value=='G'?"G":"-",ink,18);
   if(active)rect(bx+3,y+59,54,3,tint);
  }
 }
 void drawPlan(){
  drawPaper();
  label(42,42,"ROUND SETUP  /  EIGHT TACTICAL CELLS");
  text(42,72,"BUILD YOUR RHYTHM. THE ROUND PLAYS LIVE.",{190,201,218});
  text(42,106,(player2Local?"PLAYER ONE  ":"PLAYER  ")+std::string(FIGHTERS[p1].name)+"  —  "+std::to_string(std::count_if(choices1.begin(),choices1.end(),[&](char c){return validChoice(c);}))+"/8",{255,230,0});
  drawChoiceBoard(42,124,choices1,focus1,FIGHTERS[p1].accent);
  if(player2Local){
   text(42,246,"PLAYER TWO  "+std::string(FIGHTERS[p2].name)+"  —  "+std::to_string(std::count_if(choices2.begin(),choices2.end(),[&](char c){return validChoice(c);}))+"/8",{177,145,255});
   drawChoiceBoard(42,264,choices2,focus2,FIGHTERS[p2].accent);
  }else{
   panel(42,246,560,88);
   text(66,282,"CPU  /  CONTEXT-AWARE TACTICS",{245,246,248});
   text(66,311,"Reads pressure, spacing, repeated choices and health.",{171,183,202});
  }
  panel(640,116,590,360);
  text(670,151,"THE THREE COMBAT LANGUAGES",{245,246,248},16);
  rect(670,178,5,44,{255,230,0});text(690,195,"01  ATTACK",{255,230,0});
  text(690,217,"Strike, chase, or spend meter on a signature.",{180,191,208});
  rect(670,238,5,44,{177,145,255});text(690,255,"02  MANEUVER",{194,180,255});
  text(690,277,"Close distance, angle-break, evade and counter.",{180,191,208});
  rect(670,298,5,44,{123,211,160});text(690,315,"03  MOBILE GUARD",{143,225,181});
  text(690,337,"Protect, retreat under pressure, build meter.",{180,191,208});
  line(670,365,1198,365,{54,65,83},1);
  text(670,397,"LIVE ROUND  /  0.78s TACTICAL BEATS",{255,230,0});
  text(670,425,"Footwork and CPU adaptation continue between beats.",{180,191,208});
  panel(42,482,1188,150);
  text(66,518,planHint,{255,230,0});
  text(66,550,"P1  LEFT/RIGHT OR A/D  SELECT CELL     1/2/3 OR Z/X/C  CHOOSE",{235,239,246});
  text(66,581,"P2  J/L  SELECT CELL     N/M/,  CHOOSE     BACKSPACE / DELETE  CLEAR",{177,187,203});
  text(66,611,"ENTER  START ROUND     /     ESC  BACK",{177,145,255});
 }
 void drawInput(int x,int y,const std::array<char,10>&s,int n,Color bg){for(int i=0;i<10;i++){int xx=x+i*61;rect(xx,y,52,70,i<n?(s[i]=='P'?Color{239,195,175}:s[i]=='K'?Color{188,207,229}:s[i]=='F'?Color{221,184,225}:Color{202,219,186}):bg);rect(xx,y,52,70,{32,32,32},false);text(xx+19,y+43,i<n?std::string(1,s[i]):"-",{35,35,35});}text(x,y+92,"INPUT SEQUENCE",{96,86,72});}
 void drawArenaBackground(){drawScene(0,0,W,H,arena);if(arenaDamageStage>0){for(int i=0;i<arenaDamageStage*3;i++){int x=180+(i*137)%900;int y=515+(i*23)%145;line(x,y,x+18+(i%3)*8,y-9-(i%2)*8,{38,35,38},2);}if(arenaDamageStage>=2){for(int i=0;i<arenaDamageStage;i++)circle(260+i*370,535+i*11,12+i*4,{27,27,30},false);}}}
 void drawScene(int x,int y,int ww,int hh,int id){
  const Arena&a=ARENAS[static_cast<std::size_t>(std::clamp(id,0,8))];
  Color sky=a.sky,ground=a.ground,glow=a.glow;
  if(nightPreset){
   sky={sky.r*58/100,sky.g*58/100,sky.b*72/100};
   ground={ground.r*62/100,ground.g*62/100,ground.b*72/100};
   glow={std::min(255,glow.r*118/100),std::min(255,glow.g*112/100),std::min(255,glow.b*128/100)};
  }
  const Color deep={std::max(4,sky.r/3),std::max(6,sky.g/3),std::max(12,sky.b/3)};
  for(int band=0;band<18;++band){
   const Color shade={
    (sky.r*(17-band)+deep.r*band)/17,
    (sky.g*(17-band)+deep.g*band)/17,
    (sky.b*(17-band)+deep.b*band)/17
   };
   rect(x,y+band*hh/18,ww,hh/18+1,shade);
  }
  const int horizon=y+hh*3/4;
  circle(x+ww*4/5,y+hh/4,std::max(16,hh/11),glow,false);
  circle(x+ww*4/5,y+hh/4,std::max(9,hh/16),glow,true);
  for(int i=0;i<13;++i){
   const int bx=x+i*ww/12;
   const int buildingHeight=hh*(24+(i*17)%48)/100;
   const int by=horizon-buildingHeight;
   const Color silhouette={sky.r/3,sky.g/3,sky.b/3};
   rect(bx,by,std::max(3,ww/15),buildingHeight,silhouette);
   rect(bx+3,by+5,std::max(2,ww/90),buildingHeight-7,{std::min(255,glow.r/3),std::min(255,glow.g/3),std::min(255,glow.b/3)});
   for(int j=0;j<3;++j){
    const int wx=bx+7+j*std::max(7,ww/65);
    if(wx<x+ww-4)rect(wx,by+12+(j%2)*12,3,4,glow);
   }
  }
  line(x,y+hh/3,x+ww,y+hh/3,{std::min(255,glow.r/2),std::min(255,glow.g/2),std::min(255,glow.b/2)},1);
  rect(x,horizon,ww,hh/4,ground);
  for(int i=0;i<=14;++i){
   const int gx=x+i*ww/14;
   line(gx,horizon,gx-ww/5,y+hh,{ground.r/2,ground.g/2,ground.b/2},1);
  }
  for(int i=1;i<=5;++i){
   const int gy=horizon+i*(hh/4)/6;
   line(x,gy,x+ww,gy,{ground.r/2+3,ground.g/2+3,ground.b/2+3},1);
  }
  rect(x,horizon,ww,2,glow);
  if(id==0){
   for(int i=0;i<3;++i){const int cx=x+ww/5+i*ww/3;line(cx,y+hh/12,cx,horizon,glow,3);line(cx,y+hh/12,cx+ww/7,y+hh/12,glow,2);}
  }else if(id==1){
   for(int i=0;i<6;++i)line(x+i*ww/5,y+hh/8,x+ww/2,horizon,{210,190,235},1);
   for(int i=0;i<7;++i)circle(x+50+i*std::max(1,ww/8),y+hh/2+(i%2)*12,3,{255,220,217});
  }else if(id==2){
   for(int i=0;i<8;++i)rect(x+ww/10+i*ww/10,y+hh/3,ww/28,hh/8,glow);
  }else if(id==3){
   line(x+ww/4,y+hh/10,x+ww/4,horizon,glow,4);line(x+ww/4,y+hh/10,x+ww*3/4,y+hh/10,glow,3);
   line(x+ww*3/4,y+hh/10,x+ww*3/4,y+hh/3,glow,2);
  }else if(id==4){
   for(int i=1;i<=3;++i)line(x+ww/12,y+hh/2+i*12,x+ww*11/12,y+hh/2+i*12,glow,2);
  }else if(id==5){
   for(int i=0;i<7;++i)line(x+i*ww/6,y+hh/8,x+ww/2,horizon,{200,205,220},1);
  }else if(id==6){
   for(int i=0;i<8;++i)line(x+i*ww/8,horizon,x+i*ww/8+20,y+hh,{240,90,35},3);
   for(int i=0;i<6;++i)line(x+i*ww/6,y+hh/4,x+i*ww/6+40,y+hh/3,glow,2);
  }else if(id==7){
   for(int i=0;i<5;++i)circle(x+ww/5+i*ww/5,y+hh/2,18+i*2,glow,false);
  }else if(id==8){
   for(int i=0;i<7;++i)line(x+i*ww/6,y+hh/3,x+ww/2,y+hh,{240,95,145},1);
   for(int i=0;i<5;++i)rect(x+ww/8+i*ww/6,y+hh/2,ww/24,hh/12,glow);
  }
  rect(x,y,ww,hh,sky);
  for(int i=0;i<8;i++){int bx=x+i*ww/7;int h=hh*(25+(i*19)%52)/100;rect(bx,y+hh-h,ww/9,h,{sky.r/2,sky.g/2,sky.b/2});for(int j=0;j<3;j++)rect(bx+8+j*18,y+hh-h+12,8,8,glow);}
  circle(x+ww*4/5,y+hh/4,std::max(16,hh/12),glow,false);line(x,y+hh*3/4,x+ww,y+hh*3/4,{24,23,27},3);rect(x,y+hh*3/4,ww,hh/4,ground);
  for(int i=0;i<20;i++){int gx=x+i*ww/19;line(gx,y+hh*3/4,gx-20,y+hh,{ground.r/2,ground.g/2,ground.b/2},1);}
  if(id==1){for(int i=0;i<6;i++)circle(x+50+i*80,y+hh/2+(i%2)*15,4,{255,220,217});}
  if(id==6){for(int i=0;i<8;i++)line(x+i*ww/8,y+hh*3/4,x+i*ww/8+20,y+hh,{240,90,35},3);}
  if(id==7){for(int i=0;i<4;i++)circle(x+ww/5+i*ww/5,y+hh/2,22,{90,165,192},false);}
  if(id==8){for(int i=0;i<7;i++)line(x+i*ww/6,y+hh/3,x+ww/2,y+hh,{240,95,145},1);}
  if(id>=9){
   auto px=[&](int p){return x+(ww*p)/100;};
   auto py=[&](int p){return y+(hh*p)/100;};
   auto block=[&](int xp,int yp,int wp,int hp,Color c){rect(px(xp),py(yp),std::max(1,(ww*wp)/100),std::max(1,(hh*hp)/100),c);};
   auto beam=[&](int x1,int y1,int x2,int y2,Color c,int width){line(px(x1),py(y1),px(x2),py(y2),c,width);};
   auto pillar=[&](int xp,int yp,int hp,Color c){block(xp,yp,4,hp,c);block(xp-2,yp,8,2,c);block(xp-2,yp+hp-2,8,2,c);};
   switch(id-9){
    case 0: // Suburb Zero — apartment slab and abandoned playground.
     for(int i=0;i<3;i++){block(4+i*31,13+(i%2)*8,24,58,{25,27,40});for(int r=0;r<4;r++)for(int c=0;c<3;c++)block(8+i*31+c*7,20+(i%2)*8+r*10,3,4,{255,163,118});}
     beam(12,61,12,76,glow,3);beam(12,61,24,61,glow,3);beam(24,61,24,76,glow,3);beam(18,61,18,76,glow,2);beam(12,65,24,65,glow,2);
     break;
    case 1: // Market District — striped awnings and stacked produce crates.
     for(int i=0;i<4;i++){block(5+i*24,47,20,18,{36,28,35});block(4+i*24,42,22,5,i%2?Color{218,73,67}:Color{255,191,93});beam(4+i*24,42,26+i*24,47,{255,220,157},2);for(int k=0;k<3;k++)block(7+i*24+k*5,55,4,6,{203,138,77});}
     beam(4,39,96,39,glow,2);block(42,30,17,7,{25,22,29});break;
    case 2: // Factory Halt — chimneys, furnace mouth and pipework.
     for(int i=0;i<4;i++){block(8+i*23,16+(i%2)*8,11,54,{28,29,39});block(10+i*23,8+(i%2)*8,7,9,{48,43,52});circle(px(13+i*23),py(7+(i%2)*8),std::max(2,hh/45),{138,107,118},false);}
     block(42,53,18,18,{22,23,30});block(47,59,8,12,{255,108,63});beam(5,48,95,48,glow,2);break;
    case 3: // Railway End — stopped tram and converging rails.
     block(8,43,47,20,{31,40,61});block(11,35,40,10,{47,62,83});for(int i=0;i<4;i++)block(14+i*9,38,6,7,{164,198,238});block(7,61,49,3,{13,17,25});beam(0,78,100,78,glow,2);beam(0,88,100,88,glow,2);for(int i=0;i<8;i++)beam(i*13,76,i*13+5,90,{98,110,134},2);break;
    case 4: // River Freeze — frozen span and cracked ice.
     beam(0,48,100,48,{130,177,221},3);beam(0,53,100,53,{79,125,181},2);for(int i=0;i<5;i++){beam(i*22,58,i*22+14,67,{194,229,255},2);beam(i*22+15,68,i*22+24,74,{194,229,255},2);}for(int i=0;i<6;i++)pillar(5+i*18,24,26,{55,72,104});break;
    case 5: // Museum of Time — stone colonnade and hourglass.
     for(int i=0;i<6;i++)pillar(7+i*17,22,51,{92,77,80});beam(0,20,100,20,{169,135,107},4);beam(43,32,57,32,glow,3);beam(43,32,50,48,glow,2);beam(57,32,50,48,glow,2);beam(50,48,43,64,glow,2);beam(50,48,57,64,glow,2);beam(43,64,57,64,glow,3);break;
    case 6: // TV Tower — antenna spine and stacked monitor walls.
     beam(50,8,50,78,glow,3);beam(50,15,24,48,glow,2);beam(50,15,76,48,glow,2);beam(24,48,76,48,glow,2);beam(33,31,67,31,glow,2);
     for(int i=0;i<4;i++){block(5+i*24,50,19,20,{18,26,47});block(7+i*24,52,15,13,{81,107,168});block(9+i*24,55,10,2,{205,189,255});}break;
    case 7: // Archive 404 — shelving, drawers and error sign.
     for(int i=0;i<5;i++){block(4+i*19,15,15,62,{23,34,39});for(int r=0;r<4;r++)block(5+i*19,22+r*13,13,2,{91,125,119});}
     block(72,26,22,18,{52,22,30});beam(74,28,92,42,{255,87,84},3);beam(92,28,74,42,{255,87,84},3);break;
    case 8: // Sleeping City — snow, stopped bus and sodium lamps.
     block(8,52,36,17,{39,48,61});block(11,47,29,8,{65,76,88});for(int i=0;i<4;i++)block(12+i*7,50,5,5,{255,199,120});for(int i=0;i<3;i++){beam(58+i*18,18,58+i*18,71,{103,116,142},2);circle(px(58+i*18),py(18),std::max(3,hh/35),{255,203,133});}
     for(int i=0;i<18;i++)circle(px((i*37)%100),py((i*17)%67),std::max(1,hh/160),{220,235,255});break;
    case 9: // Mirror Zone — repeating glass monoliths and fractured reflections.
     for(int i=0;i<5;i++){block(5+i*19,12+(i%2)*9,12,65,{20,34,59});block(7+i*19,15+(i%2)*9,8,58,{91,125,173});beam(7+i*19,17,15+i*19,66,{190,223,255},2);}
     beam(0,78,100,78,{142,133,214},2);beam(8,80,26,95,{104,124,198},2);beam(92,80,74,95,{104,124,198},2);break;
    case 10: // Memory Plant — glass memory pods and luminous tubes.
     beam(0,28,100,28,{38,102,97},3);beam(0,70,100,70,{38,102,97},3);
     for(int i=0;i<4;i++){block(8+i*23,21,15,48,{20,59,58});rect(px(10+i*23),py(25),std::max(3,ww*11/100),std::max(4,hh*39/100),{40,136,122},false);circle(px(15+i*23),py(39),std::max(4,hh/24),{92,255,205},false);}
     break;
    case 11: // The Final Block — broken housing and a red sun.
     circle(px(72),py(30),std::max(14,hh/7),{238,79,63});circle(px(72),py(30),std::max(10,hh/9),{255,151,84},false);
     for(int i=0;i<5;i++){block(4+i*20,25+(i%3)*7,18,48,{31,26,37});for(int r=0;r<3;r++)block(7+i*20,31+(i%3)*7+r*10,4,4,{255,111,80});}
     beam(0,75,100,75,{234,101,80},3);break;
    case 12: // The Last Ray — eclipse, flooded ruins and broken columns.
     circle(px(50),py(27),std::max(22,hh/4),{202,40,42});circle(px(50),py(27),std::max(17,hh/5),{105,25,40});
     for(int i=0;i<6;i++){int lean=(i%2)?-5:5;beam(4+i*18,20,4+i*18+lean,74,{69,50,55},7);beam(1+i*18,20,7+i*18,20,{109,66,66},3);}
     beam(0,76,100,76,{255,121,83},2);beam(0,85,100,85,{104,76,91},2);for(int i=0;i<15;i++)beam(i*7,88,i*7+4,94,{174,94,95},1);break;
   }
  }
 }
 void drawFighterArt(int x,int y,int idx,bool faceRight,float scale,int pose=0,float phase=0.0f,float lane=0.0f){
  x+=static_cast<int>(std::sin(phase*2.8f+static_cast<float>(idx))*2.0f);
  circle(x,y+24,std::max(24,static_cast<int>(48.0f*scale)),{5,7,12},false);
  circle(x,y+25,std::max(18,static_cast<int>(34.0f*scale)),{18,24,34},false);
  if(pose==1)circle(x+((faceRight)?28:-28),y-69,std::max(16,static_cast<int>(58.0f*scale)),FIGHTERS[idx].accent,false);
  else if(pose==2)line(x-55,y-38,x+55,y-28,FIGHTERS[idx].accent,3);
  else if(pose==3)circle(x,y-92,std::max(15,static_cast<int>(49.0f*scale)),FIGHTERS[idx].accent,false);
  y+=static_cast<int>(lane+std::sin(phase*5.0f+static_cast<float>(idx))*3.0f);
  if(idx>=0&&idx<30){
   const int atlasIndex=idx<15?0:1,cell=idx%15,sourceX=(cell%5)*256,sourceY=(cell/5)*288;
   XImage* image=faceRight?fighterAtlases[static_cast<std::size_t>(atlasIndex)]:fighterAtlasesFlipped[static_cast<std::size_t>(atlasIndex)];
   Pixmap mask=faceRight?fighterMasks[static_cast<std::size_t>(atlasIndex)]:fighterMasksFlipped[static_cast<std::size_t>(atlasIndex)];
   if(image&&mask){
    const int drawX=x-128,drawY=y-146;
    XSetClipMask(d,gc,mask);XSetClipOrigin(d,gc,drawX-sourceX,drawY-sourceY);
    XPutImage(d,w,gc,image,sourceX,sourceY,drawX,drawY,256,288);
    XSetClipMask(d,gc,None);XSetClipOrigin(d,gc,0,0);
    if(pose==1){line(x+((faceRight)?42:-42),y-65,x+((faceRight)?108:-108),y-49,FIGHTERS[idx].accent,5);circle(x+((faceRight)?105:-105),y-49,7,FIGHTERS[idx].accent);}
    else if(pose==2){line(x-((faceRight)?24:-24),y-42,x+((faceRight)?70:-70),y-28,FIGHTERS[idx].accent,4);}
    else if(pose==3){line(x-30,y-82,x+30,y-65,FIGHTERS[idx].accent,5);}
    return;
   }
  }
  const Fighter&f=FIGHTERS[idx];
  const int dir=faceRight?1:-1;
  auto S=[&](int value){return std::max(1,static_cast<int>(static_cast<float>(value)*scale));};
  const Color outline={8,10,14};
  const Color skin=f.sketch==4?Color{115,125,135}:f.sketch==6?Color{28,24,40}:Color{218,180,150};
  const Color cloth=f.ink;
  const Color accent=f.accent;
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
  // Action pose overlay: strike extension, evasive sweep, or compact mobile guard.
  if(pose==1){
   line(x+dir*S(23),y-S(62),x+dir*S(88),y-S(49),skin,S(13));
   circle(x+dir*S(94),y-S(47),S(12),accent);
   line(x+dir*S(58),y-S(51),x+dir*S(116),y-S(42),accent,S(3));
  }else if(pose==2){
   line(x-dir*S(12),y-S(60),x+dir*S(70),y-S(37),skin,S(11));
   circle(x+dir*S(75),y-S(35),S(10),accent);
   line(x-dir*S(45),y-S(38),x-dir*S(78),y-S(23),accent,S(3));
  }else if(pose==3){
   line(x-dir*S(22),y-S(78),x+dir*S(31),y-S(58),skin,S(12));
   line(x+dir*S(31),y-S(58),x+dir*S(62),y-S(77),accent,S(8));
  }
  // Head, hair and graphic identity.
  circle(x,y-S(99),S(23),skin);
  rect(x-S(23),y-S(119),S(46),S(12),outline);
  rect(x-S(21),y-S(105),S(42),S(5),outline);
  line(x-S(10),y-S(96),x-S(3),y-S(96),outline,S(3));
  line(x+S(4),y-S(96),x+S(11),y-S(96),outline,S(3));
  switch(f.sketch){
   case 0: // Ivan — helmeted hairline and counter-boxer sash.
    poly({{(short)(x-S(26)),(short)(y-S(111))},{(short)(x-S(17)),(short)(y-S(130))},{(short)(x+S(18)),(short)(y-S(128))},{(short)(x+S(26)),(short)(y-S(111))}},outline,true);
    line(x-S(24),y-S(57),x+S(21),y-S(31),accent,S(8));break;
   case 1: // Mora — violet cap crest and long side ribbon.
    poly({{(short)(x-S(29)),(short)(y-S(99))},{(short)(x-S(25)),(short)(y-S(133))},{(short)(x+S(25)),(short)(y-S(133))},{(short)(x+S(30)),(short)(y-S(99))}},accent,true);
    line(x+S(19)*dir,y-S(79),x+S(53)*dir,y-S(34),accent,S(5));break;
   case 2: // Kurt — glasses and narrow scarf.
    circle(x-S(9),y-S(98),S(8),accent,false);circle(x+S(9),y-S(98),S(8),accent,false);line(x-S(1),y-S(98),x+S(1),y-S(98),accent,S(2));line(x,y-S(79),x+S(7)*dir,y-S(29),accent,S(5));break;
   case 3: // Vita — blue bob and shoulder guard.
    circle(x,y-S(113),S(25),accent);rect(x-S(34),y-S(65),S(18),S(24),accent);rect(x+S(16),y-S(65),S(18),S(24),accent);break;
   case 4: // R-01 — square mechanical head, lit optics.
    rect(x-S(25),y-S(122),S(50),S(43),{105,116,126});rect(x-S(17),y-S(110),S(10),S(8),accent);rect(x+S(7),y-S(110),S(10),S(8),accent);rect(x-S(10),y-S(91),S(20),S(8),outline);break;
   case 5: // Blop — afro silhouette and chain.
    circle(x,y-S(121),S(30),outline);line(x-S(20),y-S(35),x+S(20),y-S(35),accent,S(4));break;
   case 6: // Shadow — wrapped silhouette with violet edge.
    poly({{(short)(x-S(29)),(short)(y-S(99))},{(short)(x-S(20)),(short)(y-S(134))},{(short)(x+S(25)),(short)(y-S(130))},{(short)(x+S(30)),(short)(y-S(95))}},outline,true);
    line(x-S(12),y-S(96),x+S(12),y-S(96),accent,S(4));line(x+S(20)*dir,y-S(74),x+S(50)*dir,y-S(20),accent,S(6));break;
   case 7: // Skech — low hat and face wrap.
    rect(x-S(33),y-S(125),S(66),S(7),accent);rect(x-S(22),y-S(133),S(44),S(9),outline);rect(x-S(22),y-S(91),S(44),S(8),accent);break;
   case 8: // Vera — long hair, counter stance.
    circle(x,y-S(117),S(26),{35,27,27});line(x-S(22),y-S(90),x-S(34),y-S(29),outline,S(8));line(x-S(24),y-S(57),x+S(22),y-S(33),accent,S(5));break;
   case 9: // Leia — bun and side profile.
    circle(x+S(18),y-S(123),S(10),{82,53,34});line(x+S(20),y-S(95),x+S(36),y-S(35),accent,S(5));break;
   case 10: // Marta — copper hair and glasses.
    circle(x,y-S(119),S(27),{207,96,49});circle(x-S(9),y-S(98),S(8),outline,false);circle(x+S(9),y-S(98),S(8),outline,false);line(x-S(1),y-S(98),x+S(1),y-S(98),outline,S(2));break;
   case 11: // Nika — long dark hair with a sharp side sweep.
    circle(x,y-S(117),S(25),{36,31,39});line(x+S(20)*dir,y-S(109),x+S(36)*dir,y-S(42),outline,S(8));break;
   case 12: // Boris — shaved head and white heavy jacket.
    circle(x,y-S(99),S(24),{215,177,150});rect(x-S(32),y-S(78),S(64),S(42),{225,231,235});rect(x-S(32),y-S(36),S(64),S(5),accent);break;
   case 13: // Max — small sunglasses and bright collar.
    circle(x-S(9),y-S(98),S(8),outline);circle(x+S(9),y-S(98),S(8),outline);line(x-S(2),y-S(98),x+S(2),y-S(98),accent,S(2));
    poly({{(short)(x-S(31)),(short)(y-S(79))},{(short)(x-S(17)),(short)(y-S(63))},{(short)(x), (short)(y-S(78))},{(short)(x+S(18)),(short)(y-S(60))},{(short)(x+S(31)),(short)(y-S(79))}},accent,true);break;
   case 14: // Shcherbaty — broken hood, chipped amber smile and mechanical forearm.
    poly({{(short)(x-S(34)),(short)(y-S(95))},{(short)(x-S(29)),(short)(y-S(137))},{(short)(x+S(20)),(short)(y-S(132))},{(short)(x+S(36)),(short)(y-S(96))},{(short)(x+S(17)),(short)(y-S(82))},{(short)(x-S(17)),(short)(y-S(82))}},outline,true);
    rect(x-S(15),y-S(99),S(31),S(7),{218,142,61});
    line(x+S(35)*dir,y-S(66),x+S(54)*dir,y-S(23),{105,111,118},S(13));
    line(x+S(42)*dir,y-S(54),x+S(58)*dir,y-S(34),accent,S(5));
    rect(x+S(37)*dir-S(8),y-S(31),S(18),S(15),{105,111,118});
    line(x-S(19),y-S(42),x+S(14),y-S(42),accent,S(4));
    for(int mark=0;mark<3;mark++)line(x-S(24)+mark*S(8),y-S(70),x-S(19)+mark*S(8),y-S(60),accent,S(2));
    circle(x,y-S(28),S(7),accent);break;
  }
  rect(x-S(5),y-S(29),S(10),S(8),accent);
 }

 void drawFight(){
  drawArenaBackground();
  if(shake>0){shake*=.84f;if(shake<.6f)shake=0;}
  const float cellPhase=std::clamp(std::chrono::duration<float>(Clock::now()-fightClock).count()/0.78f,0.0f,1.0f);
  const int pose1=moves1.size()==8?(moves1[static_cast<std::size_t>(std::min(cell,7))].kind==7?2:moves1[static_cast<std::size_t>(std::min(cell,7))].kind==0?3:isAttack(moves1[static_cast<std::size_t>(std::min(cell,7))])?1:0):0;
  const int pose2=moves2.size()==8?(moves2[static_cast<std::size_t>(std::min(cell,7))].kind==7?2:moves2[static_cast<std::size_t>(std::min(cell,7))].kind==0?3:isAttack(moves2[static_cast<std::size_t>(std::min(cell,7))])?1:0):0;
  drawFighterArt(p1X+(int)(shake*((cell%2)?1:-1)),505,p1,true,2.15f,pose1,anim,p1Lane);
  drawFighterArt(p2X+(int)(shake*((cell%2)?-1:1)),505,p2,false,2.15f,pose2,anim,p2Lane);
  if(pose1==1&&cellPhase>0.3f){line(p1X+62,424,p1X+118,416,FIGHTERS[p1].accent,4);line(p1X+74,436,p1X+134,430,{245,246,248},1);}
  if(pose2==1&&cellPhase>0.3f){line(p2X-62,424,p2X-118,416,FIGHTERS[p2].accent,4);line(p2X-74,436,p2X-134,430,{245,246,248},1);}
  if(hitFlash>0){rect(0,0,W,H,{255,246,224},false);hitFlash*=.78f;}
  float particleScale=Clock::now()<slowMoUntil?0.15f:1.0f;for(auto &p:particles){p.x+=p.vx*particleScale;p.y+=p.vy*particleScale;p.vy+=.18f*particleScale;p.life-=.025f*particleScale;circle((int)p.x,(int)p.y,2,p.kind==0?Color{255,234,180}:Color{235,83,47});}particles.erase(std::remove_if(particles.begin(),particles.end(),[](auto&p){return p.life<=0;}),particles.end());
  rect(30,22,550,62,{20,22,28});rect(700,22,550,62,{20,22,28});drawPortrait(40,27,p1);drawPortrait(705,27,p2);text(116,48,FIGHTERS[p1].name,{255,255,246});text(780,48,FIGHTERS[p2].name,{255,255,246});bar(116,58,436,hp1,maxHp(p1),false);bar(780,58,436,hp2,maxHp(p2),true);
  text(585,55,"CELL",{245,246,248});text(615,80,std::to_string(cell+1)+" / 8",{255,230,0});
  text(48,105,"METER "+std::to_string(p1Meter)+" / "+std::to_string(p2Meter),{255,230,0});
  text(920,105,"ATTACK / FOOTWORK / MOBILE GUARD",{245,246,248});if(cell>=6){rect(540,95,200,26,{184,47,39});text(560,114,"FINAL CELLS",{255,245,230});}if(Clock::now()<slowMoUntil){rect(440,130,400,36,{32,28,38});text(505,153,"JUST GUARD / 0.15x SLOW MOTION",{255,238,190});}panel(30,625,1220,62);for(int i=0;i<8;i++){int x=52+i*146;Color c=i==cell?Color{197,49,39}:i<cell?Color{172,195,149}:Color{224,213,192};rect(x,638,128,34,c);rect(x,638,128,34,{33,31,29},false);std::string leftCode=moves1[i].code;std::string rightCode=moves2[i].code;text(x+12,660,std::to_string(i+1)+"  "+leftCode+" / "+rightCode,i==cell?Color{255,255,245}:Color{34,33,31});}
  text(48,610,log.empty()?"RESOLVING...":log.back(),{255,255,255});if(paused){rect(400,270,480,145,{243,233,212});rect(400,270,480,145,{27,27,28},false);center(325,"PAUSED",{28,28,28});center(365,"ENTER OR ESC TO RESUME",{90,80,68});}}
 void bar(int x,int y,int ww,int hp,int max,bool reverse){rect(x,y,ww,14,{60,54,49});int n=ww*std::max(0,hp)/max;if(reverse)rect(x+ww-n,y,n,14,{223,72,52});else rect(x,y,n,14,{223,72,52});}
 void drawResult(){drawPaper();center(100,"THE LAST PANEL",{33,32,32});center(150,p1Won?"PLAYER ONE WINS":"PLAYER TWO WINS",{181,47,39});center(205,FIGHTERS[p1Won?p1:p2].name,{30,30,30});panel(270,250,740,270);text(320,300,"FINAL SCORE",{32,32,32});text(320,355,FIGHTERS[p1].name+std::string("  ")+std::to_string(hp1),{35,35,35});text(320,400,FIGHTERS[p2].name+std::string("  ")+std::to_string(hp2),{35,35,35});text(320,465,"ARENA FINISHER: "+std::string(ARENAS[arena].finisher),{173,47,39});text(320,493,"WINS "+std::to_string(wins)+"    LOSSES "+std::to_string(losses),{75,68,59});text(320,520,mode==Mode::Arcade?"STORY STAGE "+std::to_string(storyStage+1)+" / "+std::to_string(ARENAS.size()):"LOCAL MATCH",{75,68,59});center(600,"[ENTER] CONTINUE / REMATCH     [ESC] MAIN MENU",{30,30,30});}
 void drawTraining(){
  drawPaper();label(52,54,"TRAINING DOJO / MOVE LAB");
  panel(50,100,1180,520);
  text(90,153,"15 ACTIVE FIGHTERS; 15 CONCEPT ENTRIES IN THE ARCHIVE.",{245,246,248});
  text(90,202,"P  ->  JAB / TWO-HIT RHYTHM",{255,230,0});
  text(90,245,"K  ->  LOW KICK / SWEEP & STRIKE",{177,145,255});
  text(90,288,"G  ->  GUARD / JUST-GUARD COUNTER",{245,246,248});
  text(90,354,"ROUTES",{255,230,0});
  text(90,392,"PKK    AERIAL DIVE          3 INPUTS / 230 BASE DAMAGE",{190,196,205});
  text(90,428,"PKPK   POLYSYLLABIC BARRAGE 4 INPUTS / 340 BASE DAMAGE",{190,196,205});
  text(90,460,"MORA: phase-shift evasions and close-range guard reflect.",{177,145,255});
  text(90,490,"IVAN: stronger two-input links and a low-health last stand.",{255,230,0});
  text(90,520,"SHCHERBATY: ROW LEDGER steals a repeated action cell; close guard reflects 12.",{218,142,61});
  text(90,550,"LOST FRUIT (KPGPK): +12% damage and guard break.",{218,142,61});
  text(90,580,"ENTER: TEST MATCH    ESC: BACK",{245,246,248});
 }
 void drawGallery(){
  drawPaper();label(24,38,"CHARACTER ARCHIVE / 30 LIBRARY ENTRIES");
  text(24,65,"UNIQUE SIGNATURES, PASSIVES AND COUNTERPLAY",{190,196,205});
  for(int i=0;i<static_cast<int>(FIGHTERS.size());++i){
   const int col=i%6,row=i/6,x=24+col*205,y=94+row*98;
   const Fighter&f=FIGHTERS[static_cast<std::size_t>(i)];
   panel(x,y,197,92);drawPortrait(x+6,y+9,i);
   text(x+76,y+18,f.name,{245,246,248});
   text(x+76,y+37,std::string(f.alias).substr(0,17),f.accent);
   text(x+76,y+56,std::string(f.archetype).substr(0,17),{190,196,205});
   text(x+8,y+78,std::string(f.signatureName).substr(0,20),{245,246,248});
  }
 }
 void bar(int x,int y,int ww,int hp,int max,bool reverse,Color accent){
   rect(x,y,ww,14,{28,35,47});
   const int safeMax=std::max(1,max);
   const int clampedHp=std::clamp(hp,0,safeMax);
   const int n=ww*clampedHp/safeMax;
   const Color fill=clampedHp*4<safeMax?Color{248,85,76}:accent;
   if(reverse)rect(x+ww-n,y+1,n,12,fill);else rect(x,y+1,n,12,fill);
   if(n>0){
    const int highlightX=reverse?x+ww-n:x;
    rect(highlightX,y+1,n,2,{247,248,250});
   }
   for(int i=1;i<10;++i){const int sx=x+i*ww/10;line(sx,y+1,sx,y+13,{15,20,29},1);}
   rect(x,y,ww,14,{76,88,108},false);
  }
  void drawResult(){
   drawPaper();
   const int winner=p1Won?p1:p2;
   const Color winnerAccent=FIGHTERS[winner].accent;
   text(0,104,"MATCH COMPLETE  /  THE LAST PANEL",{177,187,203},13);
   panel(285,145,710,450);
   rect(315,176,6,380,winnerAccent);
   text(354,214,"VICTORY",{255,230,0},13);
   text(354,270,FIGHTERS[winner].name,{245,246,248},30);
   text(354,302,FIGHTERS[winner].alias,{winnerAccent},13);
   drawFighterArt(815,505,winner,true,1.55f,0,anim);
   line(354,346,934,346,{56,67,85},1);
   text(354,385,"FINAL HEALTH",{151,164,184},11);
   text(354,415,FIGHTERS[p1].name+"  "+std::to_string(hp1),FIGHTERS[p1].accent,14);
   text(354,444,FIGHTERS[p2].name+"  "+std::to_string(hp2),FIGHTERS[p2].accent,14);
   text(354,487,"ARENA  /  "+std::string(ARENAS[arena].name),{238,242,249},12);
   text(354,516,"FINISHER  /  "+std::string(ARENAS[arena].finisher),{177,187,203},11);
   text(354,551,"PROFILE  "+std::to_string(wins)+" WINS  /  "+std::to_string(losses)+" LOSSES",{177,187,203},11);
   text(0,638,mode==Mode::Arcade?"STORY STAGE  "+std::to_string(storyStage+1)+" / 9":"LOCAL MATCH",{255,230,0},12);
   text(0,676,"ENTER  CONTINUE / REMATCH     —     ESC  MAIN MENU",{245,246,248},13);
  }
  void drawTraining(){
   drawPaper();
   label(42,44,"TRAINING DOJO  /  COMBAT LAB");
   text(42,74,"PRACTICE THE SYSTEM. LEARN THE RHYTHM.",{178,190,208});
   panel(42,105,1196,522);
   text(76,151,"THREE CORE ACTIONS",{245,246,248},18);
   rect(76,173,4,42,{255,230,0});text(96,190,"P  /  ATTACK",{255,230,0},13);
   text(96,212,"Jab, pressure and multi-beat routes.",{178,190,208});
   rect(76,238,4,42,{177,145,255});text(96,255,"M  /  MANEUVER",{195,181,255},13);
   text(96,277,"Footwork, angle changes, evasion and counter windows.",{178,190,208});
   rect(76,303,4,42,{123,211,160});text(96,320,"G  /  MOBILE GUARD",{145,224,181},13);
   text(96,342,"Protect while moving; manage spacing and meter.",{178,190,208});
   line(76,370,1201,370,{55,66,84},1);
   text(76,404,"ROUTE LAB  /  INPUT EXAMPLES",{245,246,248},15);
   text(76,438,"PKK     AERIAL DIVE                 3 INPUTS  /  230 BASE DAMAGE",{255,230,0});
   text(76,469,"PKPK   POLYSYLLABIC BARRAGE    4 INPUTS  /  340 BASE DAMAGE",{177,145,255});
   text(76,511,"IVAN  /  stronger two-input links and a low-health last stand.",{255,230,0});
   text(76,541,"MORA  /  phase-shift evasion and close-range guard reflection.",{177,145,255});
   text(76,571,"SHCHERBATY  /  ROW LEDGER, LOST FRUIT and guard-break pressure.",{218,166,92});
   text(76,605,"ENTER  TEST MATCH     /     ESC  BACK",{245,246,248});
   hudPanel(842,147,350,186,{177,145,255});
   text(873,183,"TRAINING PRINCIPLE",{177,145,255},12);
   text(873,220,"SPACE",{245,246,248},20);
   text(873,248,"Range is a resource.",{245,246,248},13);
   text(873,279,"Timing is a decision.",{245,246,248},13);
   text(873,310,"Recovery has a cost.",{245,246,248},13);
  }
  void drawGallery(){
   drawPaper();
   label(24,38,"CHARACTER ARCHIVE  /  30 FIGHTERS");
   text(24,65,"SIGNATURES, PASSIVES AND DISTINCT COMBAT IDENTITIES",{178,190,208});
   for(int i=0;i<static_cast<int>(FIGHTERS.size());++i){
    const int col=i%6,row=i/6,x=24+col*205,y=94+row*98;
    const Fighter&f=FIGHTERS[static_cast<std::size_t>(i)];
    rect(x+4,y+5,197,92,{3,5,9});
    rect(x,y,197,92,{15,20,29});
    rect(x,y,197,92,{54,65,83},false);
    rect(x,y,3,92,f.accent);
    drawPortrait(x+8,y+12,i);
    text(x+80,y+22,f.name,{245,246,248});
    text(x+80,y+41,std::string(f.alias).substr(0,17),f.accent);
    text(x+80,y+60,std::string(f.archetype).substr(0,17),{178,190,208});
    text(x+10,y+84,std::string(f.signatureName).substr(0,22),{216,224,237});
   }
   text(24,677,"ESC  BACK TO MAIN MENU",{255,230,0},12);
  }
 void render(){switch(screen){case Screen::Title:drawTitle();break;case Screen::Select:drawSelect();break;case Screen::Plan:drawPlan();break;case Screen::Fight:drawFight();break;case Screen::Result:drawResult();break;case Screen::Training:drawTraining();break;case Screen::Gallery:drawGallery();break;}XFlush(d);}
 void selectKey(KeySym k){
  auto step=[&](int&index,int delta){index=(index+delta+(int)FIGHTERS.size())%(int)FIGHTERS.size();};
  if(k==XK_Left||k==XK_a||k==XK_A)step(p1,-1);
  else if(k==XK_Right||k==XK_d||k==XK_D)step(p1,1);
  else if(k==XK_Up||k==XK_w||k==XK_W)step(p1,-6);
  else if(k==XK_Down||k==XK_s||k==XK_S)step(p1,6);
  else if(k==XK_j||k==XK_J)step(p2,-1);
  else if(k==XK_l||k==XK_L)step(p2,1);
  else if(k==XK_i||k==XK_I)step(p2,-6);
  else if(k==XK_k||k==XK_K)step(p2,6);
  else if(k==XK_bracketleft)arena=(arena+static_cast<int>(ARENAS.size())-1)%static_cast<int>(ARENAS.size());
  else if(k==XK_bracketright)arena=(arena+1)%static_cast<int>(ARENAS.size());
  else if(k==XK_1)cpuDifficulty=0;
  else if(k==XK_2)cpuDifficulty=1;
  else if(k==XK_3)cpuDifficulty=2;
  else if(k==XK_Tab)nightPreset=!nightPreset;
  else if(k==XK_Return){if(mode!=Mode::Versus&&p2==p1)p2=(p1+1)%(int)FIGHTERS.size();player2Local=mode==Mode::Versus;initFight();}
 }
 void addInput(int who,char c){auto&n=who==1?n1:n2;auto&s=who==1?seq1:seq2;if(n>=10)return;if(c=='F'&&std::find(s.begin(),s.begin()+n,'F')!=s.begin()+n)return;s[n++]=c;}
 void planKey(KeySym k){
  auto assign=[&](int who,char choice){
   if(who==1){choices1[static_cast<std::size_t>(focus1)]=choice;}
   else{choices2[static_cast<std::size_t>(focus2)]=choice;}
   planHint="CELL "+std::to_string(who==1?focus1+1:focus2+1)+": "+(choice=='A'?"ATTACK":choice=='M'?"MANEUVER":"MOBILE GUARD");
  };
  if(k==XK_Escape){screen=Screen::Select;return;}
  if(k==XK_Left||k==XK_a||k==XK_A){focus1=(focus1+7)%8;return;}
  if(k==XK_Right||k==XK_d||k==XK_D){focus1=(focus1+1)%8;return;}
  if(player2Local&&(k==XK_j||k==XK_J)){focus2=(focus2+7)%8;return;}
  if(player2Local&&(k==XK_l||k==XK_L)){focus2=(focus2+1)%8;return;}
  if(k==XK_BackSpace){choices1[static_cast<std::size_t>(focus1)]=0;planHint="P1 CELL "+std::to_string(focus1+1)+" CLEARED";return;}
  if(player2Local&&k==XK_Delete){choices2[static_cast<std::size_t>(focus2)]=0;planHint="P2 CELL "+std::to_string(focus2+1)+" CLEARED";return;}
  if(k==XK_Return){startResolution();return;}
  if(k==XK_1||k==XK_z||k==XK_Z)assign(1,'A');
  else if(k==XK_2||k==XK_x||k==XK_X)assign(1,'M');
  else if(k==XK_3||k==XK_c||k==XK_C)assign(1,'G');
  else if(player2Local&&(k==XK_n||k==XK_N))assign(2,'A');
  else if(player2Local&&(k==XK_m||k==XK_M))assign(2,'M');
  else if(player2Local&&(k==XK_comma||k==XK_less))assign(2,'G');
 }
 void handle(KeySym k){switch(screen){case Screen::Title:if(k==XK_1||k==XK_Return){mode=Mode::Arcade;storyStage=0;arena=0;p2=(p1+1)%(int)FIGHTERS.size();screen=Screen::Select;}else if(k==XK_2){mode=Mode::Versus;storyStage=0;screen=Screen::Select;}else if(k==XK_3)screen=Screen::Training;else if(k==XK_4)screen=Screen::Gallery;else if(k==XK_Escape)running=false;break;case Screen::Select:selectKey(k);break;case Screen::Plan:planKey(k);break;case Screen::Fight:if(k==XK_Escape)paused=!paused;else if(paused&&k==XK_Return)paused=false;break;case Screen::Result:if(k==XK_Return){if(mode==Mode::Arcade&&p1Won){if(storyStage<static_cast<int>(ARENAS.size())-1){storyStage++;arena=storyStage;p2=(p1+1+storyStage)%(int)FIGHTERS.size();initFight();}else{screen=Screen::Title;titleMessage="STORY CLEARED — ENTER TO PLAY AGAIN";}}else initFight();}else if(k==XK_Escape)screen=Screen::Title;break;case Screen::Training:if(k==XK_Return){mode=Mode::Training;player2Local=false;screen=Screen::Select;}else if(k==XK_Escape)screen=Screen::Title;break;case Screen::Gallery:if(k==XK_Escape)screen=Screen::Title;break;}}
 bool running=true;
 void tick(){auto now=Clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;dt=std::clamp(dt,0.0f,0.05f);if(now<slowMoUntil)dt*=0.15f;anim+=dt;if(screen==Screen::Fight&&!paused){if(now>=hitFreezeUntil)updateCombatMovement(dt);if(now>=hitFreezeUntil&&std::chrono::duration<float>(now-fightClock).count()>(.78f)){resolveCell();fightClock=now;}}if(screen==Screen::Fight&&paused){panel(420,285,440,120);text(575,330,"PAUSED",{30,30,30});text(485,365,"ENTER: RESUME  /  ESC: RESUME",{80,70,60});}}
 public:
  int selfTest(){
   if(FIGHTERS.size()!=30||ARENAS.size()!=22)return 1;
   if(std::string(FIGHTERS[0].name)!="Ivan"||std::string(FIGHTERS[1].name)!="Mora"||std::string(FIGHTERS[14].name)!="Shcherbaty"||std::string(FIGHTERS[15].name)!="Кайро"||std::string(FIGHTERS[29].name)!="Рейз")return 2;
   for(std::size_t i=0;i<FIGHTERS.size();++i){
    for(std::size_t j=i+1;j<FIGHTERS.size();++j){if(std::string(FIGHTERS[i].name)==FIGHTERS[j].name||std::string(FIGHTERS[i].signature)==FIGHTERS[j].signature)return 21;}
    if(std::char_traits<char>::length(FIGHTERS[i].signature)<3||std::char_traits<char>::length(FIGHTERS[i].signature)>5||std::char_traits<char>::length(FIGHTERS[i].desperation)!=5)return 22;
   }
   const char* expectedArenas[]={"FACTORY YARD","NIGHT BRIDGE","ARCADE HALL","HARBOR CRANE","UNDERGROUND RING","TOWER ROOFTOP","NEON DOCK","16-BIT ROOFTOP","METRO DEPOT","POTREBY - SUBURB ZERO","MARKET DISTRICT","FACTORY HALT","RAILWAY END","RIVER FREEZE","MUSEUM OF TIME","TV TOWER","ARCHIVE 404","SLEEPING CITY","MIRROR ZONE","MEMORY PLANT","THE FINAL BLOCK","THE LAST RAY"};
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
   for(int who=0;who<(int)FIGHTERS.size();who++){
    std::array<char,10>signatureInput{};
    const int sigLen=static_cast<int>(std::char_traits<char>::length(FIGHTERS[who].signature));
    std::copy(FIGHTERS[who].signature,FIGHTERS[who].signature+sigLen,signatureInput.begin());
    std::fill(signatureInput.begin()+sigLen,signatureInput.end(),'G');
    auto signatureMove=resolve(signatureInput,who,maxHp(who));
    if(signatureMove.empty()||signatureMove[0].code!=FIGHTERS[who].signature||signatureMove[0].inputCount!=sigLen)return 9;
    std::array<char,10>comeback{};
    std::copy(FIGHTERS[who].desperation,FIGHTERS[who].desperation+5,comeback.begin());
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
   Game phaseTest(true);phaseTest.p1=0;phaseTest.p2=1;phaseTest.hp1=FIGHTERS[0].hp;phaseTest.hp2=FIGHTERS[1].hp;phaseTest.p1X=400;phaseTest.p2X=500;phaseTest.cell=1;
   phaseTest.moves1.assign(8,Move{"K","LOW PRESSURE",75,4,1,1,0,false,false,true});
   phaseTest.moves2.assign(8,Move{"—","WAIT",0,0,8,0});
   phaseTest.resolveCell();
   if(phaseTest.hp2!=FIGHTERS[1].hp)return 20;
   Game hitTest(true);hitTest.p1=0;hitTest.p2=1;hitTest.hp1=FIGHTERS[0].hp;hitTest.hp2=FIGHTERS[1].hp;hitTest.p1X=400;hitTest.p2X=500;
   hitTest.moves1.assign(8,Move{"P","JAB",60,3,1,1});hitTest.moves2.assign(8,Move{"F","FAKE-OUT",0,1,6,1,false,false,true});
   hitTest.resolveCell();if(hitTest.hp2>=FIGHTERS[1].hp)return 12;
   Game blockTest(true);blockTest.p1=0;blockTest.p2=1;blockTest.hp1=FIGHTERS[0].hp;blockTest.hp2=FIGHTERS[1].hp;blockTest.p1X=400;blockTest.p2X=500;
   blockTest.moves1.assign(8,Move{"P","JAB",60,3,1,1});blockTest.moves2.assign(8,guard);
   blockTest.resolveCell();if(blockTest.hp1!=FIGHTERS[0].hp-18||blockTest.hp2!=FIGHTERS[1].hp)return 13;
   Game justTest(true);justTest.p1=0;justTest.p2=1;justTest.hp1=FIGHTERS[0].hp;justTest.hp2=FIGHTERS[1].hp;justTest.p1X=400;justTest.p2X=500;
   justTest.moves1.assign(8,guard);justTest.moves2.assign(8,barrage);justTest.resolveCell();
   if(justTest.hp2!=FIGHTERS[1].hp-145||justTest.slowMoUntil<=Clock::now())return 14;
   Game wallTest(true);wallTest.p1=0;wallTest.p2=1;wallTest.hp1=FIGHTERS[0].hp;wallTest.hp2=FIGHTERS[1].hp;
   wallTest.p1X=wallTest.W-340;wallTest.p2X=wallTest.W-170;wallTest.cell=6;barrage.range=260;
   wallTest.moves1.assign(8,barrage);wallTest.moves2.assign(8,Move{"K","KICK",75,4,1,1,true});
   wallTest.resolveCell();
   if(wallTest.hp2>=FIGHTERS[1].hp||std::none_of(wallTest.log.begin(),wallTest.log.end(),[](const std::string&entry){return entry.find("WALL-SPLAT")!=std::string::npos;}))return 15;
   Game fakeTest(true);fakeTest.p1=0;fakeTest.p2=1;fakeTest.hp1=FIGHTERS[0].hp;fakeTest.hp2=FIGHTERS[1].hp;fakeTest.p1X=400;fakeTest.p2X=500;
   fakeTest.moves1.assign(8,guard);fakeTest.moves2.assign(8,guard);
   fakeTest.moves1[0]=Move{"F","FAKE-OUT",0,1,6,1,false,false,true};
   fakeTest.resolveCell();if(!fakeTest.burnNextP2)return 16;
   std::array<char,10> shchInput={'K','P','G','P','K','G','G','G','G','G'};
   auto shchMoves=passiveTest.resolve(shchInput,14,FIGHTERS[14].hp);
   if(shchMoves.empty()||shchMoves[0].code!="KPGPK")return 23;
   passiveTest.applyPassive(shchMoves[0],14,true,FIGHTERS[14].hp);
   if(!shchMoves[0].unblockable||shchMoves[0].damage!=320)return 24;
   Game pocketTest(true);pocketTest.p1=14;pocketTest.p2=0;pocketTest.hp1=FIGHTERS[14].hp;pocketTest.hp2=FIGHTERS[0].hp;pocketTest.p1X=600;pocketTest.p2X=700;
   pocketTest.moves1.assign(8,guard);pocketTest.moves2.assign(8,Move{"P","JAB",60,3,1,1});
   pocketTest.resolveCell();if(pocketTest.hp2!=FIGHTERS[0].hp-12)return 25;
   Game ledgerTest(true);ledgerTest.p1=14;ledgerTest.p2=0;ledgerTest.hp1=FIGHTERS[14].hp;ledgerTest.hp2=FIGHTERS[0].hp;ledgerTest.p1X=600;ledgerTest.p2X=800;
   ledgerTest.moves1.assign(8,guard);ledgerTest.moves2.assign(8,Move{"P","JAB",60,3,1,1});
   ledgerTest.resolveCell();ledgerTest.resolveCell();
   if(!ledgerTest.burnNextP2||std::none_of(ledgerTest.log.begin(),ledgerTest.log.end(),[](const std::string&entry){return entry.find("ROW LEDGER")!=std::string::npos;}))return 26;
   ledgerTest.resolveCell();if(ledgerTest.burnNextP2)return 27;
   Game planTest(true);
   std::array<char,8> sampleChoices={'A','M','G','A','M','G','A','G'};
   int planMeter=0,planCounter=0;
   auto planned=planTest.buildMoves(sampleChoices,0,FIGHTERS[0].hp,planMeter,planCounter);
   if(planned.size()!=8||planned[0].kind==7||planned[1].kind!=7||!planned[1].fakeOut||planned[2].kind!=0)return 28;
   Game feintTest(true);feintTest.p1=0;feintTest.p2=1;feintTest.hp1=FIGHTERS[0].hp;feintTest.hp2=FIGHTERS[1].hp;feintTest.p1X=400;feintTest.p2X=500;
   Move angleFeint{"M","ANGLE FEINT",0,8,7};angleFeint.fakeOut=true;
   feintTest.moves1.assign(8,angleFeint);feintTest.moves2.assign(8,guard);feintTest.resolveCell();
   if(!feintTest.burnNextP2)return 31;
   Game movementTest(true);movementTest.p1=0;movementTest.p2=1;movementTest.p1X=420;movementTest.p2X=720;
   movementTest.moves1.assign(8,Move{"G","MOBILE GUARD",0,10,0});
   movementTest.moves2.assign(8,Move{"A","PRESSURE STRIKE",60,5,1,1});
   movementTest.anim=0.7f;const int oldP1=movementTest.p1X,oldP2=movementTest.p2X;
   movementTest.updateCombatMovement(0.25f);
   if(movementTest.p1X==oldP1&&movementTest.p2X==oldP2)return 29;
   Game adaptiveTest(true);adaptiveTest.p1=0;adaptiveTest.p2=1;adaptiveTest.p1X=420;adaptiveTest.p2X=600;
   adaptiveTest.choices1.fill('A');adaptiveTest.cpuDifficulty=2;adaptiveTest.cpuPlan();
   if(std::none_of(adaptiveTest.choices2.begin(),adaptiveTest.choices2.end(),[](char c){return c=='M';}))return 30;
   int humanMeter=0,humanCounter=0;adaptiveTest.moves1=adaptiveTest.buildMoves(adaptiveTest.choices1,adaptiveTest.p1,adaptiveTest.hp1,humanMeter,humanCounter);
   adaptiveTest.adaptCpuCell();if(adaptiveTest.moves2[0].kind!=7)return 32;
   Move kairoRoute{"PGPK","FLOW BREAK",246,8,4,4};passiveTest.applyPassive(kairoRoute,15,true,FIGHTERS[15].hp);if(kairoRoute.priority!=9)return 40;
   Move riffRoute{"GPKK","OFFBEAT OVERDRIVE",260,9,4,4};passiveTest.applyPassive(riffRoute,17,true,FIGHTERS[17].hp);if(riffRoute.priority!=10||riffRoute.damage<=260)return 41;
   Move brakkaRoute{"KKKPG","EMBER LOCK",280,8,4,5};passiveTest.applyPassive(brakkaRoute,18,true,FIGHTERS[18].hp*25/100);if(brakkaRoute.damage<=280)return 42;
   Move suriRoute{"GPKG","OPEN HORIZON",250,9,4,4};passiveTest.applyPassive(suriRoute,16,true,FIGHTERS[16].hp);if(!suriRoute.evade)return 43;
   Move vesperRoute{"KPGPG","DARK TIDE",256,9,4,5};passiveTest.applyPassive(vesperRoute,20,true,FIGHTERS[20].hp);if(!vesperRoute.evade)return 44;
   Move renjiRoute{"PPKGK","FIVE CUTS",268,8,4,5};passiveTest.applyPassive(renjiRoute,23,true,FIGHTERS[23].hp);if(renjiRoute.damage<=268)return 45;
   Move quillRoute=passiveTest.makeChoiceMove('A',22,1,FIGHTERS[22].hp,planMeter);if(quillRoute.range!=236)return 46;
   Move pipRoute=passiveTest.makeChoiceMove('A',27,1,FIGHTERS[27].hp,planMeter);if(pipRoute.range!=246)return 47;
   Game redirectTest(true);redirectTest.p1=16;redirectTest.p2=0;redirectTest.hp1=FIGHTERS[16].hp;redirectTest.hp2=FIGHTERS[0].hp;redirectTest.p1X=600;redirectTest.p2X=700;redirectTest.moves1.assign(8,guard);redirectTest.moves2.assign(8,Move{"P","JAB",60,3,1,1});redirectTest.resolveCell();if(redirectTest.hp2!=FIGHTERS[0].hp-8)return 48;
   Game razeTaxTest(true);razeTaxTest.p1=29;razeTaxTest.p2=28;razeTaxTest.hp1=FIGHTERS[29].hp;razeTaxTest.hp2=FIGHTERS[28].hp;razeTaxTest.p1Meter=50;razeTaxTest.p2Meter=30;razeTaxTest.p1X=600;razeTaxTest.p2X=700;razeTaxTest.moves1.assign(8,Move{"KPKPG","LOCK CRACK",270,9,4,5});razeTaxTest.moves2.assign(8,guard);razeTaxTest.resolveCell();if(razeTaxTest.p2Meter!=23)return 49;
   Game titanTest(true);titanTest.p1=0;titanTest.p2=24;titanTest.hp1=FIGHTERS[0].hp;titanTest.hp2=FIGHTERS[24].hp;titanTest.p1X=400;titanTest.p2X=500;titanTest.moves1.assign(8,Move{"P","JAB",100,5,1,1});titanTest.moves2.assign(8,Move{"—","WAIT",0,0,8,0});titanTest.resolveCell();if(titanTest.hp2>=FIGHTERS[24].hp)return 50;
   return 0;
  }
  int assetAudit() const{
   const auto path=findFighterAsset("fighters_atlas.png");
   if(path.empty()){
    std::cerr<<"POTREBY ASSET AUDIT FAIL: fighters_atlas.png not found\\n";
    return 1;
   }
   std::error_code error;
   auto resolved=std::filesystem::weakly_canonical(path,error);
   if(error)resolved=path;
   std::cout<<"POTREBY ASSET AUDIT PASS\\nportrait_atlas="<<resolved.string()<<"\\n";
   return 0;
  }
  explicit Game(bool self=false){loadProfile();if(!self){d=XOpenDisplay(nullptr);if(!d)throw std::runtime_error("Cannot open X display. Run from a graphical Linux desktop.");int sn=DefaultScreen(d);w=XCreateSimpleWindow(d,RootWindow(d,sn),30,30,SW,SH,2,BlackPixel(d,sn),WhitePixel(d,sn));XStoreName(d,w,"Potreby 0.7.0 — 30 fighters");XSelectInput(d,w,ExposureMask|KeyPressMask|StructureNotifyMask);wmDelete=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,w,&wmDelete,1);gc=XCreateGC(d,w,0,nullptr);font=XLoadQueryFont(d,"9x15bold");if(!font)font=XLoadQueryFont(d,"fixed");loadPortraitAtlas();loadFighterAtlases();XMapWindow(d,w);XFlush(d);}}
  ~Game(){if(d){if(portraitAtlas)XDestroyImage(portraitAtlas);for(std::size_t i=0;i<2;++i){if(fighterAtlases[i])XDestroyImage(fighterAtlases[i]);if(fighterAtlasesFlipped[i])XDestroyImage(fighterAtlasesFlipped[i]);if(fighterMasks[i])XFreePixmap(d,fighterMasks[i]);if(fighterMasksFlipped[i])XFreePixmap(d,fighterMasksFlipped[i]);}if(font)XFreeFont(d,font);XFreeGC(d,gc);XDestroyWindow(d,w);XCloseDisplay(d);}}
  int run(){while(running){while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==wmDelete)running=false;else if(e.type==KeyPress){KeySym k=XLookupKeysym(&e.xkey,0);handle(k);}}tick();render();usleep(16000);}return 0;}
};
}
int main(int argc,char**argv){using namespace potreby;if(argc>1&&std::string(argv[1])=="--asset-audit"){Game dummy(true);return dummy.assetAudit();}if(argc>1&&std::string(argv[1])=="--version"){std::cout<<"Potreby "<<POTREBY_VERSION<<"\n";return 0;}if(argc>1&&std::string(argv[1])=="--help"){std::cout<<"Potreby "<<POTREBY_VERSION<<"\n  --self-test  run deterministic gameplay tests\n  --asset-audit verify installed fighter art lookup\n  --version    print version\n  --help       print this help\n";return 0;}if(argc>1&&std::string(argv[1])=="--self-test"){
  Game dummy(true);auto check=dummy.selfTest();auto count=FIGHTERS.size();int totalHp=0;for(auto&f:FIGHTERS)totalHp+=f.hp;if(check){std::cerr<<"POTREBY SELF-TEST FAIL (case "<<check<<")\n";return 1;}
  std::cout<<"POTREBY SELF-TEST PASS\n"<<"fighters="<<count<<" arenas="<<ARENAS.size()<<" hp_checksum="<<totalHp<<"\n";
  std::cout<<"mechanics: 30 fighter signatures and passives, eight 3-choice cells, adaptive CPU, live footwork, range checks, evasion counters, mobile guard, meter and portrait and procedural action poses\n";return 0;
 }
 try{Game game;return game.run();}catch(const std::exception&e){std::cerr<<"POTREBY: "<<e.what()<<"\n";return 2;}}
