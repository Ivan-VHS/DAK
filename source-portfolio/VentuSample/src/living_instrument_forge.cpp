#include "living_instrument_forge.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <new>
#include <numbers>
#include <utility>
namespace ventu {
namespace {
constexpr double pi=std::numbers::pi_v<double>, twoPi=2.0*pi;
constexpr std::size_t maxFrames=12'000'000u, maxNotes=512u, maxVoiceWork=48'000'000u;
std::uint32_t random32(std::uint32_t& s) noexcept {
    if (!s) s=0xA341316Cu;
    s^=s<<13u; s^=s>>17u; s^=s<<5u; return s;
}
double bipolar(std::uint32_t& s) noexcept {
    return static_cast<double>(random32(s)&0x7FFFFFFFu)/1073741824.0-1.0;
}
double range(std::uint32_t& s,double a,double b) noexcept { return a+(b-a)*(bipolar(s)+1.0)*0.5; }
double midiHz(int n) noexcept { return 440.0*std::exp2((static_cast<double>(n)-69.0)/12.0); }
double panLeft(double p) noexcept { return std::sqrt(std::max(0.0,(1.0-p)*0.5)); }
double panRight(double p) noexcept { return std::sqrt(std::max(0.0,(1.0+p)*0.5)); }

struct Voice {
    const LivingInstrumentPatch& patch;
    const LivingInstrumentNote& note;
    int rate;
    std::uint32_t rng;
    double baseHz, phase{0.0}, vibratoPhase{0.0}, driftPhase{0.0};
    double noise{0.0}, previousNoise{0.0}, motionPhase{0.0}, motionRate{0.2};
    std::vector<double> stringLine;
    std::size_t cursor{0u};
    std::array<double,8> modalPhase{}, modalRatio{}, modalWeight{}, modalDecay{};
    Voice(const LivingInstrumentPatch& p,const LivingInstrumentNote& n,int sr,double detune,std::uint32_t seed)
      :patch(p),note(n),rate(sr),rng(seed?seed:0x9E3779B9u),baseHz(midiHz(n.midiNote)*std::exp2(detune/1200.0)) {
        phase=range(rng,0.0,twoPi); vibratoPhase=range(rng,0.0,twoPi);
        driftPhase=range(rng,0.0,twoPi); motionPhase=range(rng,0.0,twoPi);
        motionRate=range(rng,0.18,0.24);
        if (p.model==LivingInstrumentModel::PluckedString) {
            const auto count=static_cast<std::size_t>(std::clamp(std::round(sr/std::clamp(baseHz,25.0,sr*0.42)),2.0,8192.0));
            stringLine.resize(count);
            for (double& x:stringLine) { noise+=0.22*(bipolar(rng)-noise); x=noise; }
        }
        constexpr std::array<double,8> ratios{1.0,2.01,2.73,4.08,5.42,6.91,8.37,10.2};
        constexpr std::array<double,8> weights{1.0,0.56,0.34,0.24,0.16,0.12,0.08,0.055};
        for (std::size_t i=0;i<8u;++i) {
            modalRatio[i]=ratios[i]*range(rng,0.992,1.008);
            modalWeight[i]=weights[i]*range(rng,0.86,1.14);
            modalDecay[i]=range(rng,0.42,1.0)*(0.32+p.body*1.65)*(1.2-p.damping*0.65);
            modalPhase[i]=range(rng,0.0,twoPi);
        }
    }
    double env(double t,double duration) const noexcept {
        const bool struck=patch.model==LivingInstrumentModel::PluckedString||patch.model==LivingInstrumentModel::ModalMetal;
        const double attackTime=struck?0.0015+(1.0-patch.brightness)*0.004:0.008+(1.0-patch.brightness)*0.045;
        const double a=std::clamp(t/attackTime,0.0,1.0), smooth=a*a*(3.0-2.0*a);
        if (t<duration) {
            if (struck) {
                const double decay=patch.model==LivingInstrumentModel::ModalMetal?0.7+patch.body*2.7:0.55+(1.0-patch.damping)*3.2;
                return smooth*std::exp(-t/decay);
            }
            return smooth*(0.985+0.015*std::sin(twoPi*0.31*t));
        }
        const double release=t-duration;
        return struck?smooth*std::exp(-t/0.9)*std::exp(-release/std::max(0.015,patch.releaseSeconds*0.55))
                     :std::exp(-release/std::max(0.015,patch.releaseSeconds));
    }
    double modal(double t,double hz) noexcept {
        double sum=0.0,total=0.0;
        const double bright=0.55+patch.brightness*0.9;
        for (std::size_t i=0;i<8u;++i) {
            const double f=hz*modalRatio[i]; if (f>=rate*0.46) continue;
            const double w=modalWeight[i]*std::exp(-static_cast<double>(i)*(1.0-patch.brightness)*0.22)
                *std::pow(bright,static_cast<double>(i)*0.35);
            modalPhase[i]+=twoPi*f/rate; if(modalPhase[i]>=twoPi)modalPhase[i]-=twoPi;
            sum+=std::sin(modalPhase[i])*w*std::exp(-t/modalDecay[i]); total+=w;
        }
        return total>0.0?sum/total:0.0;
    }
    double harmonics(double hz) noexcept {
        double sum=0.0,total=0.0;
        noise+=0.075*(bipolar(rng)-noise);
        const double brightness=patch.brightness*(0.72+0.28*std::exp(-0.9));
        const int count=patch.model==LivingInstrumentModel::Breath?8:14;
        for(int h=1;h<=count;++h) {
            const double k=static_cast<double>(h), f=hz*k; if(f>=rate*0.46)break;
            double w=1.0/std::pow(k,1.12);
            if(patch.model==LivingInstrumentModel::BowedString)
                w=(1.0/std::pow(k,1.36))*(0.72+0.28*std::sin(0.43*k+patch.seed*0.000001));
            else if(patch.model==LivingInstrumentModel::Breath)
                w=(1.0/std::pow(k,2.25))*(1.0+0.35*std::exp(-std::pow((f-2300.0)/1250.0,2.0)));
            else if(patch.model==LivingInstrumentModel::Reed)
                w=(1.0/std::pow(k,1.03))*(0.66+0.58*std::exp(-std::pow((f-1150.0)/1700.0,2.0)));
            else if(patch.model==LivingInstrumentModel::Brass)
                w=(1.0/std::pow(k,0.96))*(0.82+0.25*std::exp(-std::pow((f-900.0)/1550.0,2.0)));
            w*=std::exp(-k*(1.0-brightness)*0.105);
            sum+=std::sin(phase*k)*w; total+=w;
        }
        if(total>0.0)sum/=total;
        if(patch.model==LivingInstrumentModel::Reed)sum=std::tanh(sum*(1.45+patch.brightness*1.1));
        else if(patch.model==LivingInstrumentModel::Brass)sum=std::tanh(sum*(1.9+patch.brightness*1.5));
        else if(patch.model==LivingInstrumentModel::BowedString)sum+=(bipolar(rng)-previousNoise)*patch.breath*0.055;
        else sum+=noise*patch.breath*0.11;
        previousNoise=sum;
        return sum;
    }
    double next(double t,double duration) noexcept {
        const double amplitude=env(t,duration); if(amplitude<0.000015)return 0.0;
        const double fade=std::clamp((t-0.08)/0.24,0.0,1.0);
        const double cents=std::sin(twoPi*patch.vibratoRateHz*t+vibratoPhase)*patch.vibratoDepthCents*fade
            +std::sin(twoPi*0.19*t+driftPhase)*patch.driftDepthCents;
        const double hz=std::clamp(baseHz*std::exp2(cents/1200.0),18.0,rate*0.42);
        phase+=twoPi*hz/rate; if(phase>=twoPi)phase-=twoPi;
        double signal=0.0;
        if(patch.model==LivingInstrumentModel::PluckedString&&!stringLine.empty()) {
            const double raw=stringLine[cursor], nextValue=stringLine[(cursor+1u)%stringLine.size()];
            const double decay=std::clamp(0.992+patch.body*0.006-patch.damping*0.004,0.982,0.9994);
            stringLine[cursor]=0.5*(raw+nextValue)*decay*(0.75+patch.brightness*0.22);
            cursor=(cursor+1u)%stringLine.size();
            signal=raw*0.88+std::sin(twoPi*hz*2.015*t)*std::exp(-t*(3.0+patch.damping*6.0))*0.12;
        } else if(patch.model==LivingInstrumentModel::ModalMetal) signal=modal(t,hz);
        else signal=harmonics(hz);
        const double motion=0.985+0.015*std::sin(twoPi*motionRate*t+motionPhase);
        const double velocity=std::pow(static_cast<double>(note.velocity)/127.0,1.22);
        return signal*amplitude*motion*velocity*patch.outputGain*0.42;
    }
};
std::uint32_t noteSeed(const LivingInstrumentPatch& p,const LivingInstrumentNote& n,std::size_t i,std::uint32_t salt) noexcept {
    std::uint32_t v=p.seed^n.seed^salt^(static_cast<std::uint32_t>(i+1u)*0x9E3779B9u)
        ^(static_cast<std::uint32_t>(n.midiNote)*0x85EBCA6Bu);
    v^=v>>16u;v*=0x7FEB352Du;v^=v>>15u;v*=0x846CA68Bu;v^=v>>16u;
    return v?v:0xA341316Cu;
}
bool validNote(const LivingInstrumentNote& n,std::size_t frames) noexcept {
    return n.startFrame<frames&&n.durationFrames>0u&&n.durationFrames<=frames-n.startFrame
        &&n.midiNote>=24&&n.midiNote<=108&&n.velocity>=1&&n.velocity<=127
        &&std::isfinite(n.pan)&&n.pan>=-1.0&&n.pan<=1.0;
}
} // namespace

LivingInstrumentPatch forgeLivingInstrument(LivingInstrumentModel model,std::uint32_t seed) noexcept {
    LivingInstrumentPatch p; p.model=model;p.seed=seed?seed:0x6D2B79F5u;
    std::uint32_t s=p.seed^0xA511E9B3u;
    switch(model) {
    case LivingInstrumentModel::PluckedString:
        p.brightness=range(s,0.48,0.92);p.damping=range(s,0.28,0.62);p.body=range(s,0.38,0.82);
        p.breath=range(s,0.01,0.09);p.vibratoDepthCents=range(s,0.2,2.5);p.vibratoRateHz=range(s,4.1,5.8);
        p.driftDepthCents=range(s,0.1,0.8);p.stereoSpreadCents=range(s,1.0,4.2);p.releaseSeconds=range(s,0.14,0.42);p.outputGain=range(s,0.62,0.86);break;
    case LivingInstrumentModel::BowedString:
        p.brightness=range(s,0.42,0.78);p.damping=range(s,0.25,0.58);p.body=range(s,0.62,0.96);
        p.breath=range(s,0.10,0.34);p.vibratoDepthCents=range(s,4.0,17.0);p.vibratoRateHz=range(s,4.3,6.4);
        p.driftDepthCents=range(s,1.0,4.5);p.stereoSpreadCents=range(s,4.0,11.0);p.releaseSeconds=range(s,0.22,0.8);p.outputGain=range(s,0.58,0.76);break;
    case LivingInstrumentModel::Reed:
        p.brightness=range(s,0.54,0.9);p.damping=range(s,0.18,0.46);p.body=range(s,0.48,0.86);
        p.breath=range(s,0.18,0.52);p.vibratoDepthCents=range(s,2.0,10.0);p.vibratoRateHz=range(s,4.5,6.0);
        p.driftDepthCents=range(s,0.8,3.2);p.stereoSpreadCents=range(s,1.5,5.0);p.releaseSeconds=range(s,0.12,0.38);p.outputGain=range(s,0.56,0.74);break;
    case LivingInstrumentModel::Breath:
        p.brightness=range(s,0.28,0.68);p.damping=range(s,0.34,0.66);p.body=range(s,0.34,0.68);
        p.breath=range(s,0.34,0.72);p.vibratoDepthCents=range(s,2.5,12.0);p.vibratoRateHz=range(s,4.0,5.8);
        p.driftDepthCents=range(s,0.8,3.5);p.stereoSpreadCents=range(s,1.0,4.5);p.releaseSeconds=range(s,0.16,0.5);p.outputGain=range(s,0.58,0.76);break;
    case LivingInstrumentModel::Brass:
        p.brightness=range(s,0.62,0.96);p.damping=range(s,0.14,0.42);p.body=range(s,0.66,1.0);
        p.breath=range(s,0.12,0.38);p.vibratoDepthCents=range(s,1.5,8.0);p.vibratoRateHz=range(s,4.2,5.7);
        p.driftDepthCents=range(s,0.5,2.4);p.stereoSpreadCents=range(s,1.0,4.0);p.releaseSeconds=range(s,0.12,0.36);p.outputGain=range(s,0.54,0.72);break;
    case LivingInstrumentModel::ModalMetal:
        p.brightness=range(s,0.55,0.98);p.damping=range(s,0.22,0.62);p.body=range(s,0.24,0.78);
        p.breath=range(s,0.0,0.06);p.vibratoDepthCents=range(s,0.05,1.2);p.vibratoRateHz=range(s,4.5,6.1);
        p.driftDepthCents=range(s,0.1,0.7);p.stereoSpreadCents=range(s,2.0,7.5);p.releaseSeconds=range(s,0.2,0.8);p.outputGain=range(s,0.58,0.8);break;
    }
    return p;
}

std::string validateLivingInstrumentPatch(const LivingInstrumentPatch& p) {
    switch(p.model) {
    case LivingInstrumentModel::PluckedString:case LivingInstrumentModel::BowedString:
    case LivingInstrumentModel::Reed:case LivingInstrumentModel::Breath:
    case LivingInstrumentModel::Brass:case LivingInstrumentModel::ModalMetal:break;
    default:return "unknown living-instrument model";
    }
    const auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    if(!in(p.brightness,0,1)||!in(p.damping,0,1)||!in(p.body,0,1)||!in(p.breath,0,1)
       ||!in(p.vibratoDepthCents,0,35)||!in(p.vibratoRateHz,2,8)||!in(p.driftDepthCents,0,8)
       ||!in(p.stereoSpreadCents,0,20)||!in(p.releaseSeconds,0.01,3)||!in(p.outputGain,0,1.5))
        return "living-instrument controls are outside their finite supported ranges";
    return {};
}

LivingInstrumentReport renderLivingInstrument(const LivingInstrumentPatch& patch,
    const std::vector<LivingInstrumentNote>& notes,int sampleRate,int channels,
    std::size_t frames,LivingInstrumentBuffer& output) {
    LivingInstrumentReport report;
    const auto patchError=validateLivingInstrumentPatch(patch);
    if(!patchError.empty()){report.error=patchError;return report;}
    if(sampleRate<8000||sampleRate>192000||(channels!=1&&channels!=2)||frames==0u
       ||frames>maxFrames||notes.empty()||notes.size()>maxNotes
       ||frames>std::numeric_limits<std::size_t>::max()/static_cast<std::size_t>(channels)) {
        report.error="render dimensions or note count are outside supported limits";return report;
    }
    const std::size_t release=static_cast<std::size_t>(std::max(1.0,std::ceil(patch.releaseSeconds*sampleRate)));
    std::size_t work=0u;
    for(const auto& n:notes) {
        if(!validNote(n,frames)){report.error="a note contains an invalid start, duration, pitch, velocity or pan";return report;}
        const std::size_t voice=std::min(frames-n.startFrame,n.durationFrames+release);
        const std::size_t weighted=voice*static_cast<std::size_t>(channels);
        if(weighted>maxVoiceWork-work){report.error="instrument voice workload exceeds the offline synthesis budget";return report;}
        work+=weighted;
    }
    try {
        LivingInstrumentBuffer rendered;rendered.sampleRate=sampleRate;rendered.channels=channels;
        rendered.samples.assign(frames*static_cast<std::size_t>(channels),0.0F);
        for(std::size_t i=0u;i<notes.size();++i) {
            const auto& n=notes[i];const std::size_t length=std::min(frames-n.startFrame,n.durationFrames+release);
            const auto seed=noteSeed(patch,n,i,0x3C6EF372u);
            const double lp=std::clamp(n.pan-patch.stereoSpreadCents/200.0,-1.0,1.0);
            const double rp=std::clamp(n.pan+patch.stereoSpreadCents/200.0,-1.0,1.0);
            Voice left(patch,n,sampleRate,channels==2?-patch.stereoSpreadCents*0.5:0.0,seed^0xA5A5A5A5u);
            Voice right(patch,n,sampleRate,channels==2?patch.stereoSpreadCents*0.5:0.0,seed^0x5A5A5A5Au);
            const double duration=static_cast<double>(n.durationFrames)/sampleRate;
            const double gl=channels==2?panLeft(lp):1.0,gr=channels==2?panRight(rp):1.0;
            for(std::size_t frame=0;frame<length;++frame) {
                const double t=static_cast<double>(frame)/sampleRate;
                const std::size_t at=(n.startFrame+frame)*static_cast<std::size_t>(channels);
                rendered.samples[at]+=static_cast<float>(left.next(t,duration)*gl);
                if(channels==2)rendered.samples[at+1u]+=static_cast<float>(right.next(t,duration)*gr);
            }
            ++report.notesRendered;
        }
        for(float& s:rendered.samples) {
            if(!std::isfinite(s)){report.error="instrument synthesis produced a non-finite sample";return report;}
            if(std::abs(s)>1.0F){s=std::tanh(s*0.92F);++report.peakLimitedSamples;}
        }
        output=std::move(rendered);report.valid=true;return report;
    } catch(const std::bad_alloc&) {
        report.error="instrument synthesis ran out of memory; previous output was preserved";return report;
    }
}
} // namespace ventu
