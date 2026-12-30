#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
namespace {
constexpr int kRate = 48000;
constexpr double kPi = 3.1415926535897932384626433832795;
constexpr double kPeakTarget = 0.86; // conservative PCM peak headroom

struct Rng {
    std::uint64_t state;
    explicit Rng(std::uint64_t seed) : state(seed ? seed : 0x9e3779b97f4a7c15ULL) {}
    std::uint64_t next() {
        state ^= state >> 12; state ^= state << 25; state ^= state >> 27;
        return state * 0x2545F4914F6CDD1DULL;
    }
    double unit() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }
    double signedUnit() { return unit() * 2.0 - 1.0; }
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint64_t>(hi - lo + 1)); }
};

struct Audio {
    std::vector<float> l, r;
    explicit Audio(std::size_t frames = 0) : l(frames, 0.0f), r(frames, 0.0f) {}
    std::size_t size() const { return l.size(); }
};

struct NoteEvent { std::uint32_t tick; std::uint8_t note, velocity, channel; std::uint32_t duration; };
struct Style {
    const char* id; const char* title; int bpm; int root; int swing; int bars; int density;
    double kickGain, snareGain, hatGain, bassGain, musicGain, textureGain;
    bool trap, dusty;
};

const std::array<Style,3> kStyles{{
    {"east-coast-pocket", "East Coast Pocket", 93, 5, 58, 4, 66, 0.92, 0.78, 0.34, 0.70, 0.47, 0.16, false, true},
    {"harlem-dip-trap", "Harlem Dip-Trap", 147, 1, 55, 4, 78, 0.98, 0.84, 0.42, 0.88, 0.40, 0.12, true, true},
    {"boom-bap-crate", "Boom Bap Crate", 86, 2, 61, 4, 58, 0.86, 0.85, 0.30, 0.62, 0.58, 0.20, false, true}
}};

const std::array<const char*,12> kFamilies{{
    "SubBoom", "TitanImpact", "BrassPulse", "MetalHit", "Ostinato", "PercussionLoop",
    "Riser", "Atmosphere", "HybridAccent", "ImpactTail", "GlassShard", "ReversePressure"
}};
const std::array<const char*,12> kKeys{{"Cmin","Csmin","Dmin","Dsmin","Emin","Fmin","Fsmin","Gmin","Gsmin","Amin","Asmin","Bmin"}};

std::size_t frameAt(double seconds) { return static_cast<std::size_t>(std::max(0.0, seconds) * kRate); }
void add(Audio& a, std::size_t start, double sample, double pan = 0.0) {
    if (start >= a.size()) return;
    pan = std::clamp(pan, -1.0, 1.0);
    const double gl = std::sqrt((1.0 - pan) * 0.5);
    const double gr = std::sqrt((1.0 + pan) * 0.5);
    a.l[start] += static_cast<float>(sample * gl);
    a.r[start] += static_cast<float>(sample * gr);
}

void addKick(Audio& out, double seconds, double velocity, Rng& rng) {
    const std::size_t start = frameAt(seconds);
    const std::size_t len = frameAt(0.58);
    double phase = 0.0;
    for (std::size_t i=0; i<len && start+i<out.size(); ++i) {
        const double t = static_cast<double>(i)/kRate;
        const double hz = 39.0 + 118.0*std::exp(-t*34.0) + 3.0*std::sin(2*kPi*5.1*t)*std::exp(-t*8.0);
        phase += 2*kPi*hz/kRate;
        const double body = std::sin(phase) + 0.20*std::sin(phase*2.02)*std::exp(-t*26.0);
        const double clickEnv = std::exp(-t*620.0);
        const double click = (rng.signedUnit()*0.45 + std::sin(2*kPi*3400.0*t)*0.18)*clickEnv;
        const double thump = std::tanh((body*0.86 + click)*1.28) * std::exp(-t*5.9);
        add(out,start+i,thump*velocity*0.86,0.0);
    }
}

void addSnare(Audio& out, double seconds, double velocity, Rng& rng, double pan=0.0) {
    const std::size_t start=frameAt(seconds), len=frameAt(0.34);
    double phase=0.0, lp=0.0, hpPrev=0.0;
    for(std::size_t i=0;i<len && start+i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        const double white=rng.signedUnit();
        lp += 0.16*(white-lp);
        const double bright=white-lp;
        phase += 2*kPi*(196.0+28.0*std::exp(-t*25.0))/kRate;
        const double body=(std::sin(phase)+0.24*std::sin(phase*1.98))*std::exp(-t*17.5);
        const double crack=bright*std::exp(-t*19.0)*0.54;
        const double clapEnv=std::exp(-t*36.0)*(0.24*std::sin(2*kPi*1850*t)+0.15*rng.signedUnit());
        const double val=std::tanh((body*0.46+crack+clapEnv)*1.34)*velocity;
        add(out,start+i,val,pan+0.025*std::sin(t*23.0));
    }
    // Three short, noise-shaped clap layers give the backbeat a real transient tail.
    const double taps[]{0.012,0.025,0.039};
    for(int hit=0;hit<3;++hit){
        const std::size_t tap=frameAt(seconds+taps[hit]);
        const std::size_t tapLen=frameAt(0.008);
        double tapLp=0.0;
        for(std::size_t j=0;j<tapLen && tap+j<out.size();++j){
            const double t=static_cast<double>(j)/kRate;
            const double n=rng.signedUnit(); tapLp+=0.22*(n-tapLp);
            const double burst=(n-tapLp)*std::exp(-t*260.0)*0.09*velocity;
            add(out,tap+j,burst,hit==1?0.36:-0.36);
        }
    }
    (void)hpPrev;
}

void addHat(Audio& out, double seconds, double velocity, double decay, Rng& rng, double pan) {
    const std::size_t start=frameAt(seconds), len=frameAt(decay);
    double lp=0.0, phaseA=0.0, phaseB=0.0, phaseC=0.0;
    const double fA=6250.0+rng.range(-350,350), fB=8370.0+rng.range(-420,420), fC=11200.0+rng.range(-500,500);
    for(std::size_t i=0;i<len && start+i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        const double n=rng.signedUnit(); lp+=0.08*(n-lp); const double noise=n-lp;
        phaseA+=2*kPi*fA/kRate; phaseB+=2*kPi*fB/kRate; phaseC+=2*kPi*fC/kRate;
        const double metal=0.26*std::sin(phaseA)+0.17*std::sin(phaseB)+0.11*std::sin(phaseC);
        const double e=std::exp(-t*(decay<0.09?75.0:22.0));
        const double val=(noise*0.34+metal)*e*velocity;
        add(out,start+i,val,pan+0.04*std::sin(t*38.0));
    }
}

void addPerc(Audio& out,double seconds,double velocity,Rng& rng,double pan,int kind) {
    const std::size_t start=frameAt(seconds),len=frameAt(kind==0?0.19:0.27);
    const double f=kind==0?720.0+rng.range(-100,180):340.0+rng.range(-70,110);
    double phase=0.0,lp=0.0;
    for(std::size_t i=0;i<len && start+i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        phase+=2*kPi*f*(1.0+0.07*std::exp(-t*28.0))/kRate;
        const double noise=rng.signedUnit();lp+=0.12*(noise-lp);
        const double tone=std::sin(phase)*std::exp(-t*(kind==0?23.0:14.0));
        const double val=(tone*0.50+(noise-lp)*0.08)*velocity;
        add(out,start+i,val,pan);
    }
}

void addBass(Audio& out,double seconds,double duration,int midi,double velocity,double glideSemis=0.0,double pan=0.0) {
    const std::size_t start=frameAt(seconds),len=frameAt(duration);
    double phase=0.0;
    const double base=440.0*std::pow(2.0,(midi-69)/12.0);
    for(std::size_t i=0;i<len && start+i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        const double glide=glideSemis*(1.0-std::exp(-t*13.0));
        const double hz=base*std::pow(2.0,glide/12.0);
        phase+=2*kPi*hz/kRate;
        const double fundamental=std::sin(phase);
        const double second=0.19*std::sin(phase*2.0);
        const double third=0.065*std::sin(phase*3.0);
        const double e=std::min(1.0,t/0.009)*std::exp(-t*1.75);
        const double raw=(fundamental+second+third)*e*velocity;
        add(out,start+i,std::tanh(raw*1.32),pan);
    }
}

void addKeys(Audio& out,double seconds,double duration,int midi,double velocity,Rng& rng,double pan,double brightness=0.60) {
    const std::size_t start=frameAt(seconds),len=frameAt(duration);
    const double f=440.0*std::pow(2.0,(midi-69)/12.0);
    const double detune=1.0+0.0012*(rng.signedUnit());
    double p1=0.0,p2=0.0,p3=0.0,p4=0.0,lp=0.0;
    const double attack=0.012+rng.unit()*0.016;
    for(std::size_t i=0;i<len && start+i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        p1+=2*kPi*f/kRate; p2+=2*kPi*f*2.003/kRate; p3+=2*kPi*f*3.997/kRate; p4+=2*kPi*f*detune/kRate;
        const double raw=0.58*std::sin(p1)+0.22*std::sin(p2)+0.10*std::sin(p3)+0.17*std::sin(p4+0.02);
        const double a=std::min(1.0,t/attack);
        const double release=std::exp(-t/std::max(0.08,duration*0.55));
        const double cutoff=0.18+0.72*brightness*std::exp(-t*1.6);
        lp+=cutoff*(raw-lp);
        const double env=a*release;
        add(out,start+i,lp*env*velocity,pan+0.08*std::sin(t*5.4));
    }
}

void addSoulChop(Audio& out,double seconds,double duration,int midi,double velocity,Rng& rng,double pan) {
    const std::size_t start=frameAt(seconds),len=frameAt(duration);
    const double f=440.0*std::pow(2.0,(midi-69)/12.0);
    const double detune=1.0+0.0018*rng.signedUnit();
    double p1=0.0,p2=0.0,p3=0.0,p4=0.0,formantA=0.0,formantB=0.0,noiseLp=0.0;
    const double attack=0.004+rng.unit()*0.006;
    for(std::size_t i=0;i<len && start+i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        p1+=2*kPi*f/kRate;p2+=2*kPi*f*2.01/kRate;p3+=2*kPi*f*3.98/kRate;p4+=2*kPi*f*detune/kRate;
        const double raw=0.48*std::sin(p1)+0.23*std::sin(p2)+0.13*std::sin(p3)+0.16*std::sin(p4+0.04);
        // Broad, moving resonances suggest a sampled keyboard/gospel chop without using a borrowed recording.
        formantA+=0.19*(raw-formantA);formantB+=0.07*(raw-formantB);
        const double vowel=raw*0.56+(formantA-formantB)*0.48;
        const double grain=(std::sin(2*kPi*7.2*t)>-0.18)?1.0:0.11;
        const double env=std::min(1.0,t/attack)*std::exp(-t/std::max(0.045,duration*0.38));
        const double n=rng.signedUnit();noiseLp+=0.12*(n-noiseLp);
        const double dust=(n-noiseLp)*0.028;
        const double val=std::tanh((vowel*grain+dust)*1.22)*env*velocity;
        add(out,start+i,val,pan+0.07*std::sin(t*8.0));
    }
}

void addPad(Audio& out,double seconds,double duration,const std::vector<int>& chord,double velocity,Rng& rng) {
    for(std::size_t n=0;n<chord.size();++n){
        const std::size_t start=frameAt(seconds),len=frameAt(duration);
        const double f=440.0*std::pow(2.0,(chord[n]-69)/12.0);
        double p1=0.0,p2=0.0,lp=0.0;
        const double detune=1.0+(n%2?0.0022:-0.0017)+rng.signedUnit()*0.00025;
        for(std::size_t i=0;i<len && start+i<out.size();++i){
            const double t=static_cast<double>(i)/kRate;
            p1+=2*kPi*f/kRate;p2+=2*kPi*f*detune/kRate;
            const double raw=0.65*std::sin(p1)+0.35*std::sin(p2);
            const double attack=std::min(1.0,t/0.19);
            const double tail=std::exp(-t/std::max(0.3,duration*0.95));
            lp+=0.11*(raw-lp);
            add(out,start+i,lp*attack*tail*velocity/static_cast<double>(chord.size()),n%2?0.42:-0.42);
        }
    }
}

void addVinyl(Audio& out,double amount,std::uint64_t seed) {
    Rng rng(seed); double rumble=0.0, crack=0.0;
    for(std::size_t i=0;i<out.size();++i){
        const double t=static_cast<double>(i)/kRate;
        const double n=rng.signedUnit(); rumble+=0.0018*(n-rumble);
        const bool pop=(rng.next()%180000ULL)==0ULL;
        const double popValue=pop?(rng.signedUnit()*0.7):0.0;
        crack=0.996*crack+0.004*n;
        const double wow=1.0+0.0015*std::sin(2*kPi*0.27*t)+0.0007*std::sin(2*kPi*0.63*t);
        const double mono=(rumble*0.62+(n-crack)*0.028+popValue*0.06)*amount*wow;
        out.l[i]+=static_cast<float>(mono);
        out.r[i]+=static_cast<float>(mono*0.88 + (n-crack)*amount*0.006);
    }
}

void stereoize(Audio& a, int leftDelayMs, int rightDelayMs, double amount) {
    const Audio source=a;
    const std::size_t leftDelay=static_cast<std::size_t>(leftDelayMs)*kRate/1000;
    const std::size_t rightDelay=static_cast<std::size_t>(rightDelayMs)*kRate/1000;
    for(std::size_t i=0;i<a.size();++i){
        const double delayedLeft=i>=leftDelay?source.l[i-leftDelay]:0.0;
        const double delayedRight=i>=rightDelay?source.r[i-rightDelay]:0.0;
        a.l[i]=static_cast<float>(source.l[i]+delayedRight*amount);
        a.r[i]=static_cast<float>(source.r[i]+delayedLeft*amount);
    }
}

void lowMonoAndWidth(Audio& a, double width) {
    double lowL=0.0, lowR=0.0;
    const double lowCoeff=1.0-std::exp(-2.0*kPi*125.0/kRate);
    for(std::size_t i=0;i<a.size();++i){
        const double left=a.l[i],right=a.r[i];
        lowL+=lowCoeff*(left-lowL); lowR+=lowCoeff*(right-lowR);
        const double lowMid=(lowL+lowR)*0.5;
        const double lowSide=(lowL-lowR)*0.5*0.10;
        const double highL=left-lowL, highR=right-lowR;
        const double mid=(highL+highR)*0.5;
        const double side=(highL-highR)*0.5*width;
        a.l[i]=static_cast<float>(lowMid+lowSide+mid+side);
        a.r[i]=static_cast<float>(lowMid-lowSide+mid-side);
    }
}

Audio makeWet(const Audio& dry) {
    Audio wet(dry.size());
    const int tapsMs[]{17,29,43,67,91,127,151};
    const double gains[]{0.17,0.12,0.09,0.075,0.055,0.040,0.028};
    for(std::size_t i=0;i<dry.size();++i){
        double l=dry.l[i]*0.82,r=dry.r[i]*0.82;
        for(std::size_t k=0;k<std::size(tapsMs);++k){
            const std::size_t delay=static_cast<std::size_t>(tapsMs[k])*kRate/1000;
            if(i>=delay){
                const double g=gains[k];
                if(k%2==0){l+=dry.r[i-delay]*g;r+=dry.l[i-delay]*g*0.94;}
                else {l+=dry.l[i-delay]*g*0.72;r+=dry.r[i-delay]*g*0.72;}
            }
        }
        wet.l[i]=static_cast<float>(l);wet.r[i]=static_cast<float>(r);
    }
    stereoize(wet,19,27,0.085);
    lowMonoAndWidth(wet,1.18);
    return wet;
}

void softNormalize(Audio& a,double target) {
    double peak=0.0;
    for(std::size_t i=0;i<a.size();++i){peak=std::max(peak,std::abs(static_cast<double>(a.l[i])));peak=std::max(peak,std::abs(static_cast<double>(a.r[i])));}
    if(peak<1e-10)return;
    const double gain=std::min(8.0,target/peak);
    for(std::size_t i=0;i<a.size();++i){
        const double l=static_cast<double>(a.l[i])*gain,r=static_cast<double>(a.r[i])*gain;
        a.l[i]=static_cast<float>(std::tanh(l*1.06)/std::tanh(1.06));
        a.r[i]=static_cast<float>(std::tanh(r*1.06)/std::tanh(1.06));
    }
}

void glueCompress(Audio& a) {
    double env=0.0;
    for(std::size_t i=0;i<a.size();++i){
        const double l=a.l[i],r=a.r[i];const double detector=std::max(std::abs(l),std::abs(r));
        const double coeff=detector>env?0.008:0.00065;env+=coeff*(detector-env);
        const double db=20.0*std::log10(std::max(env,1e-7));
        double gain=1.0;
        if(db>-11.0){const double outDb=-11.0+(db+11.0)/2.2;gain=std::pow(10.0,(outDb-db)/20.0);}
        a.l[i]=static_cast<float>(l*gain);a.r[i]=static_cast<float>(r*gain);
    }
}

bool writeWav(const fs::path& path,const Audio& a,std::uint64_t seed) {
    if(a.size()==0)return false;
    std::ofstream o(path,std::ios::binary);if(!o)return false;
    const std::uint32_t dataBytes=static_cast<std::uint32_t>(a.size()*6ULL);
    auto u16=[&](std::uint16_t v){o.put(static_cast<char>(v&255));o.put(static_cast<char>((v>>8)&255));};
    auto u32=[&](std::uint32_t v){for(int s=0;s<32;s+=8)o.put(static_cast<char>((v>>s)&255));};
    o.write("RIFF",4);u32(36+dataBytes);o.write("WAVEfmt ",8);u32(16);u16(1);u16(2);u32(kRate);u32(kRate*6);u16(6);u16(24);o.write("data",4);u32(dataBytes);
    Rng rng(seed);
    auto sample=[&](float x){
        const double dither=(rng.unit()-rng.unit())/8388608.0;
        const double v=std::clamp(static_cast<double>(std::isfinite(x)?x:0.0f)+dither,-0.999999,0.999999);
        const std::int32_t s=static_cast<std::int32_t>(std::lrint(v*8388607.0));
        const std::uint32_t p=static_cast<std::uint32_t>(s);
        o.put(static_cast<char>(p&255));o.put(static_cast<char>((p>>8)&255));o.put(static_cast<char>((p>>16)&255));
    };
    for(std::size_t i=0;i<a.size();++i){sample(a.l[i]);sample(a.r[i]);}
    return static_cast<bool>(o);
}

struct Metrics { double peak{},rms{},crest{},corr{}; };
Metrics measure(const Audio& a) {
    Metrics m;double sum=0,sl=0,sr=0,cross=0;std::size_t n=a.size()*2;
    for(std::size_t i=0;i<a.size();++i){double l=a.l[i],r=a.r[i];m.peak=std::max({m.peak,std::abs(l),std::abs(r)});sum+=l*l+r*r;sl+=l*l;sr+=r*r;cross+=l*r;}
    m.rms=n?std::sqrt(sum/n):0;m.crest=m.rms>0?20*std::log10(m.peak/m.rms):0;
    m.corr=(sl>0&&sr>0)?cross/std::sqrt(sl*sr):0;return m;
}

void putVar(std::vector<std::uint8_t>& out,std::uint32_t v){
    std::uint8_t b[4];int n=0;b[n++]=static_cast<std::uint8_t>(v&0x7f);while((v>>=7)!=0)b[n++]=static_cast<std::uint8_t>((v&0x7f)|0x80);while(n--)out.push_back(b[n]);
}
void writeMidi(const fs::path& path,const std::vector<NoteEvent>& notes,int bpm){
    std::vector<std::pair<std::uint32_t,std::vector<std::uint8_t>>> ev;
    const std::uint32_t tempo=60000000u/static_cast<std::uint32_t>(bpm);
    ev.push_back({0,{0xFF,0x51,0x03,static_cast<std::uint8_t>((tempo>>16)&255),static_cast<std::uint8_t>((tempo>>8)&255),static_cast<std::uint8_t>(tempo&255)}});
    ev.push_back({0,{0xFF,0x58,0x04,4,2,24,8}});
    for(const auto& n:notes){ev.push_back({n.tick,{static_cast<std::uint8_t>(0x90|n.channel),n.note,n.velocity}});ev.push_back({n.tick+n.duration,{static_cast<std::uint8_t>(0x80|n.channel),n.note,0}});}
    std::stable_sort(ev.begin(),ev.end(),[](const auto&a,const auto&b){return a.first<b.first;});
    std::vector<std::uint8_t> track;std::uint32_t last=0;
    for(const auto& e:ev){putVar(track,e.first-last);track.insert(track.end(),e.second.begin(),e.second.end());last=e.first;}
    track.insert(track.end(),{0,0xFF,0x2F,0});
    std::ofstream o(path,std::ios::binary);if(!o)return;
    auto be16=[&](std::uint16_t v){o.put(static_cast<char>(v>>8));o.put(static_cast<char>(v&255));};
    auto be32=[&](std::uint32_t v){o.put(static_cast<char>(v>>24));o.put(static_cast<char>((v>>16)&255));o.put(static_cast<char>((v>>8)&255));o.put(static_cast<char>(v&255));};
    o.write("MThd",4);be32(6);be16(0);be16(1);be16(480);o.write("MTrk",4);be32(static_cast<std::uint32_t>(track.size()));o.write(reinterpret_cast<const char*>(track.data()),static_cast<std::streamsize>(track.size()));
}

struct BeatResult { Audio drums,bass,music,texture,mix,wet;std::vector<NoteEvent> midi; };
BeatResult renderBeat(const Style& s,int variation,std::uint64_t seed){
    const double beat=60.0/s.bpm;const double duration=s.bars*4.0*beat;const std::size_t frames=frameAt(duration);
    BeatResult b{Audio(frames),Audio(frames),Audio(frames),Audio(frames),Audio(frames),Audio(frames),{}};
    Rng rng(seed+static_cast<std::uint64_t>(variation)*0x9e3779b97f4a7c15ULL);
    const int midiRoot=36+s.root;
    const int kickEast[]{0,6,8,11,14},kickBoom[]{0,5,8,14},kickTrap[]{0,3,7,10,14};
    const int snareEast[]{4,12},snareTrap[]{8};
    const int keyProgression[4][4]={{0,3,7,10},{8,0,3,7},{3,7,10,2},{10,2,5,8}};
    const int melodyIntervals[]{0,3,7,10,12,10,7,3,5,7,10,14,12,10,7,3};
    for(int bar=0;bar<s.bars;++bar){
        const int* kicks=s.trap?kickTrap:(s.bpm<90?kickBoom:kickEast);
        const int kickCount=s.trap?5:(s.bpm<90?4:5);
        for(int k=0;k<kickCount;++k){
            int step=kicks[k];if(variation%2==1 && k==2)step=std::max(0,step-1);
            const double t=bar*4*beat+step*(beat/4.0);
            addKick(b.drums,t,s.kickGain*(0.88+rng.unit()*0.12),rng);
            b.midi.push_back({static_cast<std::uint32_t>((bar*16+step)*120),static_cast<std::uint8_t>(36),static_cast<std::uint8_t>(108),9,75});
        }
        const int* snares=s.trap?snareTrap:snareEast;const int snareCount=s.trap?1:2;
        for(int k=0;k<snareCount;++k){
            const int step=snares[k];const double t=bar*4*beat+step*(beat/4.0)+(s.trap?0.0:0.006);
            addSnare(b.drums,t,s.snareGain*(0.93+rng.unit()*0.08),rng,k%2?0.08:-0.08);
            b.midi.push_back({static_cast<std::uint32_t>((bar*16+step)*120),static_cast<std::uint8_t>(38),static_cast<std::uint8_t>(102),9,60});
        }
        for(int step=0;step<16;++step){
            const bool offbeat=(step%4)==2;
            double t=bar*4*beat+step*(beat/4.0);
            if(offbeat)t+=beat*(s.swing-50)/100.0*0.42;
            if(s.trap && step%2==0){
                const double v=(step%4==0?0.82:0.59)*(0.85+rng.unit()*0.22);
                addHat(b.drums,t,v*s.hatGain,step%4==0?0.075:0.043,rng,(step%4==0?0.22:-0.22));
                if(step==14 && (variation==1 || bar%2==1)){
                    for(int roll=1;roll<=3;++roll)addHat(b.drums,t+roll*0.038,0.36*s.hatGain,0.025,rng,0.28);
                }
            } else if(!s.trap && step%2==0){
                const double v=(step%4==0?0.76:0.48)*(0.84+rng.unit()*0.25);
                addHat(b.drums,t,v*s.hatGain,(step%8==6?0.09:0.052),rng,(step%4==0?-0.28:0.24));
            }
            if((step==3 || step==11) && rng.unit() < (s.density/150.0))addPerc(b.drums,t+0.008,0.26,rng,step==3?-0.45:0.45,0);
        }
        // Kick-locked sub movement with occasional fifth/octave pickups.
        for(int beatNo=0;beatNo<4;++beatNo){
            const int note=(beatNo==3 && (bar+variation)%2==0)?midiRoot+7:midiRoot;
            const double t=bar*4*beat+beatNo*beat;
            if(beatNo==0 || beatNo==2 || (s.trap && beatNo==3)){
                addBass(b.bass,t,beat*0.88,note,s.bassGain*(beatNo==0?0.94:0.70),beatNo==3?2.4:0.0);
                b.midi.push_back({static_cast<std::uint32_t>((bar*4+beatNo)*480),static_cast<std::uint8_t>(note),static_cast<std::uint8_t>(86),1,360});
            }
        }
        // Rich minor-7th chord voicings; vary inversion per pass, but preserve root gravity.
        std::vector<int> chord;
        for(int n=0;n<4;++n)chord.push_back(48+s.root+keyProgression[bar%4][n]+(n==0 && variation%2?12:0));
        addPad(b.music,bar*4*beat,4*beat*0.98,chord,s.musicGain*0.20,rng);
        // Short pitched-up soul-style chops add a memorable sample-led phrase to the loop.
        const double chopBeats[]{0.72,1.62,2.72,3.56};
        const int chopIntervals[]{12,15,19,22};
        for(int chop=0;chop<4;++chop){
            if(((bar+chop+variation)%4)==3)continue;
            const int note=72+s.root+chopIntervals[(chop+variation)%4];
            const double t=bar*4*beat+chopBeats[chop]*beat;
            addSoulChop(b.music,t,beat*0.34,note,s.musicGain*(chop==0?0.33:0.24),rng,chop%2?0.38:-0.32);
            b.midi.push_back({static_cast<std::uint32_t>(std::max(0.0,t/beat*480)),static_cast<std::uint8_t>(note),static_cast<std::uint8_t>(chop==0?82:68),0,155});
        }
        for(int beatNo=0;beatNo<4;++beatNo){
            const int index=(bar*4+beatNo+variation*2)%16;
            const bool hit=(beatNo==0 || beatNo==2 || (variation==1 && beatNo==3));
            if(hit){
                const int note=60+s.root+melodyIntervals[index];
                const double t=bar*4*beat+beatNo*beat+(beatNo%2?beat*0.11:0.018);
                addKeys(b.music,t,beat*0.73,note,s.musicGain*(beatNo==0?0.50:0.30),rng,(beatNo%2?0.30:-0.24),0.75);
                b.midi.push_back({static_cast<std::uint32_t>(std::max(0.0,t/beat*480)),static_cast<std::uint8_t>(note),static_cast<std::uint8_t>(78),0,300});
            }
        }
        // A few upper-register answer notes, never a constant wall of sound.
        if((bar+variation)%2==0){
            const int note=72+s.root+(bar%2?10:7);
            const double t=bar*4*beat+3.25*beat;
            addKeys(b.music,t,beat*0.55,note,s.musicGain*0.19,rng,0.42,0.95);
            b.midi.push_back({static_cast<std::uint32_t>((bar*16+13)*120),static_cast<std::uint8_t>(note),static_cast<std::uint8_t>(64),0,210});
        }
    }
    if(s.dusty)addVinyl(b.texture,s.textureGain,seed^0xD1B54A32D192ED03ULL);
    // A quiet reverse-like swell and filtered noise lift the phrase edges.
    Rng tx(seed^0x94D049BB133111EBULL);double lp=0.0;
    for(std::size_t i=0;i<frames;++i){
        const double t=static_cast<double>(i)/kRate;
        const double phase=std::fmod(t,duration/(s.bars));
        const double local=phase/(duration/s.bars);
        const double swell=std::pow(std::max(0.0,local),3.4)*std::pow(std::max(0.0,1.0-local),0.35);
        const double n=tx.signedUnit();lp+=0.025*(n-lp);
        const double noise=(n-lp)*s.textureGain*0.035*swell;
        b.texture.l[i]+=static_cast<float>(noise);
        b.texture.r[i]+=static_cast<float>(noise*0.93);
    }
    // Independent stem headroom, then a linked stereo mix bus.
    softNormalize(b.drums,0.72);softNormalize(b.bass,0.64);softNormalize(b.music,0.58);softNormalize(b.texture,0.46);
    stereoize(b.music,11,19,0.36);
    stereoize(b.texture,17,27,0.30);
    for(std::size_t i=0;i<frames;++i){
        b.mix.l[i]=b.drums.l[i]*0.84f+b.bass.l[i]*0.62f+b.music.l[i]*0.68f+b.texture.l[i]*0.60f;
        b.mix.r[i]=b.drums.r[i]*0.84f+b.bass.r[i]*0.62f+b.music.r[i]*0.68f+b.texture.r[i]*0.60f;
    }
    stereoize(b.mix,9,21,0.08);
    lowMonoAndWidth(b.mix,1.48);
    glueCompress(b.mix);softNormalize(b.mix,0.80);
    b.wet=makeWet(b.mix);softNormalize(b.wet,0.80);
    return b;
}

Audio renderOneShot(int index,std::uint64_t seed,int root){
    const double secs[]{2.8,2.3,2.6,1.8,3.9,4.0,3.6,4.0,2.4,3.2,2.1,3.4};
    const std::size_t frames=frameAt(secs[index]);Audio a(frames);Rng rng(seed+index*0x9e3779b9u);
    const double base[]{43,61,146,410,110,180,260,72,210,64,680,132};
    double p1=0,p2=0,p3=0,lp=0,lp2=0;
    const double hz=base[index]*std::pow(2.0,root/12.0);
    for(std::size_t i=0;i<frames;++i){
        const double t=static_cast<double>(i)/kRate,x=static_cast<double>(i)/frames;
        const double n=rng.signedUnit();lp+=0.08*(n-lp);lp2+=0.015*(n-lp2);
        p1+=2*kPi*hz*(1.0+0.10*std::exp(-t*8.0))/kRate;
        p2+=2*kPi*hz*2.01/kRate;p3+=2*kPi*hz*3.98/kRate;
        const double attack=std::exp(-t*(index==6||index==11?4.0:22.0));
        const double body=std::sin(p1)+0.25*std::sin(p2)+0.11*std::sin(p3);
        const double metallic=(0.28*std::sin(p1*2.73)+0.19*std::sin(p1*4.17)+0.12*std::sin(p1*6.31));
        const double noise=(n-lp)*0.45+(lp-lp2)*0.4;
        double val=0.0;
        switch(index){
        case 0: val=(body*0.7+noise*0.17)*std::exp(-t*3.9);break;
        case 1: val=(body*0.52+noise*0.36)*std::exp(-t*3.2);break;
        case 2: val=(body*0.55+metallic*0.35)*attack;break;
        case 3: val=(metallic*0.70+noise*0.16)*std::exp(-t*4.8);break;
        case 4: val=(body*0.52+0.16*std::sin(p1*0.5))*std::exp(-t*1.45)*(0.72+0.28*std::sin(2*kPi*2.0*t));break;
        case 5: val=(noise*0.62+metallic*0.12)*std::exp(-std::fmod(t,0.22)*16.0);break;
        case 6: val=(noise*0.66+body*0.18)*std::pow(x,2.5);break;
        case 7: val=(noise*0.28+body*0.34+0.12*std::sin(2*kPi*0.3*t))*std::exp(-t*0.45);break;
        case 8: val=(metallic*0.38+noise*0.22+body*0.22)*attack;break;
        case 9: val=(body*0.35+noise*0.22)*std::exp(-t*1.05);break;
        case 10: val=(metallic*0.64+noise*0.08)*std::exp(-t*3.5);break;
        case 11: val=(noise*0.62+body*0.18)*std::pow(x,3.0);break;
        }
        const double pan=0.12*std::sin(2*kPi*(0.18+index*0.013)*t);
        add(a,i,std::tanh(val*1.30)*0.52,pan);
    }
    stereoize(a,11,19,0.11);
    lowMonoAndWidth(a,1.18);
    softNormalize(a,0.78);return a;
}

bool writePack(const Style& s,int variation,const fs::path& root,std::uint64_t seed){
    std::ostringstream dir;dir<<s.id<<"_"<<s.bpm<<"bpm_"<<kKeys[static_cast<std::size_t>(s.root)]<<"_take"<<(variation+1);
    const fs::path pack=root/dir.str();fs::create_directories(pack);
    const auto result=renderBeat(s,variation,seed);
    const auto write=[&](const std::string& name,const Audio& a,std::uint64_t salt){return writeWav(pack/(name+".wav"),a,seed^salt);};
    if(!write("01_Mix_Dry",result.mix,1)||!write("02_Mix_Wet",result.wet,2)||!write("03_Drums",result.drums,3)||!write("04_Bass",result.bass,4)||!write("05_Music",result.music,5)||!write("06_Texture",result.texture,6))return false;
    writeMidi(pack/"07_Groove_and_Notes.mid",result.midi,s.bpm);
    const Metrics m=measure(result.mix);
    std::ofstream meta(pack/"ventu_render_manifest.json");
    meta<<"{\n  \"schema\": \"ventusample.cineforge-xl.v1\",\n  \"engine\": \"VentuSample CINEFORGE XL local deterministic DSP\",\n"
        <<"  \"profile\": \""<<s.id<<"\",\n  \"tempo_bpm\": "<<s.bpm<<",\n  \"root_pitch_class\": "<<s.root<<",\n"
        <<"  \"meter\": \"4/4\",\n  \"bars\": "<<s.bars<<",\n  \"variation\": "<<variation+1<<",\n  \"seed\": "<<seed<<",\n"
        <<"  \"sample_rate_hz\": 48000,\n  \"bit_depth\": 24,\n  \"channels\": 2,\n  \"mix_metrics\": {\"peak\": "<<m.peak<<", \"rms\": "<<m.rms<<", \"crest_db\": "<<m.crest<<", \"stereo_correlation\": "<<m.corr<<"},\n"
        <<"  \"features\": [\"seeded multi-layer synthesis\",\"transient-shaped kick and snare\",\"metallic partial hi-hats\",\"harmonic bass\",\"minor seventh voicings\",\"swing and micro-variation\",\"stereo early reflections\",\"linked bus compression\",\"TPDF dither\"],\n"
        <<"  \"notes\": \"Procedural synthesis only; no external audio model or third-party samples.\"\n}\n";
    return static_cast<bool>(meta);
}

} // namespace

int main(int argc,char**argv){
    const fs::path root=argc>1?fs::path(argv[1]):fs::path("Ventu_CINEFORGE_XL");
    fs::create_directories(root);
    std::ofstream readme(root/"README.txt");
    readme<<"VentuSample CINEFORGE XL — enhanced local procedural crate\n\n"
          <<"Rendered at 48 kHz / 24-bit PCM stereo. Every take includes dry/wet mix, drums, bass, music, texture, MIDI and a JSON render receipt.\n"
          <<"The 12 CINEFORGE sound families are included as upgraded one-shots in each profile folder.\n"
          <<"No external audio generator, external sample library, online model or third-party sound source was used.\n\n"
          <<"Mix profiles: East Coast Pocket 93 BPM, Harlem Dip-Trap 147 BPM, Boom Bap Crate 86 BPM. Each has two deterministic takes.\n"
          <<"All generated sounds are original procedural material. MIDI contains the generated note/groove events.\n";
    for(const auto&s:kStyles){
        for(int variation=0;variation<2;++variation){
            const std::uint64_t seed=0x56454E5455000000ULL+static_cast<std::uint64_t>(s.bpm)*131ULL+static_cast<std::uint64_t>(s.root)*997ULL+variation*7919ULL;
            if(!writePack(s,variation,root,seed)){std::cerr<<"Failed to render "<<s.id<<" take "<<variation+1<<"\n";return 2;}
        }
        fs::path one= root/(std::string(s.id)+"_one-shots");fs::create_directories(one);
        std::ofstream oneManifest(one/"one_shot_manifest.json");
        oneManifest<<"{\n  \"schema\": \"ventusample.cineforge-xl.one-shots.v1\",\n  \"profile\": \""<<s.id<<"\",\n  \"bpm\": "<<s.bpm<<",\n  \"root\": \""<<kKeys[static_cast<std::size_t>(s.root)]<<"\",\n  \"sample_rate_hz\": 48000,\n  \"bit_depth\": 24,\n  \"channels\": 2,\n  \"assets\": [\n";
        for(int i=0;i<12;++i){
            Audio a=renderOneShot(i,0xA51CE000ULL+static_cast<std::uint64_t>(s.bpm)*53ULL+i*937ULL,s.root);
            const auto file=std::string(kFamilies[i])+"_XL.wav";
            if(!writeWav(one/file,a,0x910000ULL+i+s.bpm)){std::cerr<<"One-shot write error\n";return 3;}
            const auto m=measure(a);
            oneManifest<<"    {\"name\": \""<<kFamilies[i]<<"\", \"file\": \""<<file<<"\", \"peak\": "<<m.peak<<", \"rms\": "<<m.rms<<", \"crest_db\": "<<m.crest<<"}"<<(i==11?"\n":",\n");
        }
        oneManifest<<"  ]\n}\n";
    }
    readme.close();
    std::cout<<"VentuSample CINEFORGE XL render complete: "<<root<<"\n";
    return 0;
}