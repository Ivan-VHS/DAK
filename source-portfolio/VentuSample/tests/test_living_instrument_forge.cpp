#include "living_instrument_forge.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
namespace {
void require(bool ok,const char* message){if(!ok){std::cerr<<"FAILED: "<<message<<'\n';std::exit(EXIT_FAILURE);}}
std::vector<ventu::LivingInstrumentNote> notes(){return {
    {0u,7200u,60,112,-0.22,11u},{8400u,6000u,64,94,0.08,12u},
    {15600u,9600u,67,104,0.28,13u},{18000u,3600u,72,82,-0.1,14u}};}
void testRepeatability(){
    const auto a=ventu::forgeLivingInstrument(ventu::LivingInstrumentModel::BowedString,0x12345678u);
    const auto b=ventu::forgeLivingInstrument(ventu::LivingInstrumentModel::BowedString,0x12345678u);
    require(a.brightness==b.brightness&&a.vibratoDepthCents==b.vibratoDepthCents,"patch forge must be seed-repeatable");
    ventu::LivingInstrumentBuffer x,y;
    const auto first=ventu::renderLivingInstrument(a,notes(),48000,2,32000u,x);
    const auto second=ventu::renderLivingInstrument(b,notes(),48000,2,32000u,y);
    require(first.valid&&second.valid&&first.notesRendered==4u,"phrase should render all notes");
    require(x.samples==y.samples,"same patch and phrase must render bit-identically");
}
void testModelFamilies(){
    std::vector<std::vector<float>> rendered;
    for(const auto model:{ventu::LivingInstrumentModel::PluckedString,ventu::LivingInstrumentModel::BowedString,
        ventu::LivingInstrumentModel::Reed,ventu::LivingInstrumentModel::Breath,
        ventu::LivingInstrumentModel::Brass,ventu::LivingInstrumentModel::ModalMetal}) {
        ventu::LivingInstrumentBuffer audio;
        const auto patch=ventu::forgeLivingInstrument(model,0xABCD1234u);
        const auto report=ventu::renderLivingInstrument(patch,notes(),44100,2,32000u,audio);
        require(report.valid,"every instrument family should render");
        require(std::any_of(audio.samples.begin(),audio.samples.end(),[](float v){return std::abs(v)>0.00001F;}),"voice should not be silent");
        require(std::all_of(audio.samples.begin(),audio.samples.end(),[](float v){return std::isfinite(v)&&std::abs(v)<=1.0F;}),"PCM must be finite and bounded");
        rendered.push_back(std::move(audio.samples));
    }
    for(std::size_t i=1u;i<rendered.size();++i)require(rendered[i]!=rendered.front(),"instrument families should sound distinct");
}
void testStereoAndFailure(){
    auto patch=ventu::forgeLivingInstrument(ventu::LivingInstrumentModel::Breath,987u);
    patch.stereoSpreadCents=8.0;
    ventu::LivingInstrumentBuffer audio;
    const std::vector<ventu::LivingInstrumentNote> phrase{{0u,12000u,69,118,0.75,71u}};
    const auto report=ventu::renderLivingInstrument(patch,phrase,48000,2,26000u,audio);
    require(report.valid,"stereo phrase should render");
    double left=0.0,right=0.0;
    for(std::size_t i=0;i<audio.frames();++i){left+=std::abs(audio.samples[i*2u]);right+=std::abs(audio.samples[i*2u+1u]);}
    require(left>0.0&&right>left*1.1,"pan should affect stereo placement");
    audio.samples={0.125F,-0.25F};audio.sampleRate=22050;audio.channels=1;const auto saved=audio.samples;
    const std::vector<ventu::LivingInstrumentNote> bad{{0u,400u,12,80,0.0,0u}};
    const auto rejected=ventu::renderLivingInstrument(patch,bad,48000,2,1000u,audio);
    require(!rejected.valid&&audio.samples==saved&&audio.sampleRate==22050,"failure must preserve previous output");
    patch.breath=std::numeric_limits<double>::quiet_NaN();
    require(!ventu::validateLivingInstrumentPatch(patch).empty(),"NaN patch values must fail");
}
void testMonoAndBounds(){
    const auto patch=ventu::forgeLivingInstrument(ventu::LivingInstrumentModel::ModalMetal,55u);
    ventu::LivingInstrumentBuffer mono;
    const std::vector<ventu::LivingInstrumentNote> phrase{{0u,4000u,72,100,0.0,1u}};
    const auto result=ventu::renderLivingInstrument(patch,phrase,22050,1,10000u,mono);
    require(result.valid&&mono.channels==1&&mono.frames()==10000u,"mono rendering should work");
    const auto saved=mono.samples;
    const auto tooLarge=ventu::renderLivingInstrument(patch,phrase,22050,1,12'000'001u,mono);
    require(!tooLarge.valid&&mono.samples==saved,"oversized buffers must be rejected transactionally");
}
}
int main(){
    testRepeatability();testModelFamilies();testStereoAndFailure();testMonoAndBounds();
    std::cout<<"VentuSample living instrument forge tests passed.\n";return 0;
}
