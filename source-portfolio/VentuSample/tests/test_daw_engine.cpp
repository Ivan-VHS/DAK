#include "daw_engine.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <limits>
#include <string>
#include <utility>
#include <vector>
namespace {
void require(bool value,const char* message){if(!value){std::cerr<<"FAILED: "<<message<<'\n';std::exit(EXIT_FAILURE);}}
std::shared_ptr<ventu::daw::AudioAsset> makeTone(const std::string& id,float value,std::size_t frames=256u){
 auto asset=std::make_shared<ventu::daw::AudioAsset>();asset->id=id;asset->sampleRate=48000u;asset->channels=2u;asset->samples.assign(frames*2u,value);return asset;
}
ventu::daw::Project makeProject(){
 using namespace ventu::daw;Project p;p.name="DAW test";Track t;t.id=1u;t.name="Audio 1";Clip c;c.id="clip-1";c.lengthFrames=256u;c.takes.push_back({"take-a","Take A",makeTone("asset-a",0.25f),0u,256u});t.clips.push_back(std::move(c));p.tracks.push_back(std::move(t));return p;
}
void testTransport(){
 using namespace ventu::daw;auto p=makeProject();AudioEngine e;std::string error;require(e.prepare(p,128u,&error),"project should prepare");std::vector<float> out(256u,1.0f);
 require(e.renderBlock(out.data(),128u),"stopped render should be valid");require(out.front()==0.0f&&out.back()==0.0f,"stopped engine must be silent");
 require(e.start(),"engine should start");require(e.renderBlock(out.data(),128u),"playback block should render");require(std::fabs(out[0]-0.25f)<0.0001f,"clip should reach master");require(e.positionFrames()==128u,"transport should advance");
 e.stop();require(e.seek(0u)&&e.positionFrames()==0u,"stopped transport should seek");
}
void testTakesAutomation(){
 using namespace ventu::daw;auto p=makeProject();std::string error;
 require(addTake(p,1u,"clip-1",{"take-b","Take B",makeTone("asset-b",0.5f),0u,256u},true,&error),"second take should add");
 require(selectTake(p,1u,"clip-1",0u,&error),"active take should be selectable");p.tracks[0].automation.push_back({AutomationTarget::GainDb,{{0u,-6.0206f},{128u,0.0f}}});
 AudioEngine e;require(e.prepare(p,128u,&error),"take/automation project should prepare");require(e.start(),"engine should start");std::vector<float> out(256u);
 require(e.renderBlock(out.data(),128u),"automated render should work");require(std::fabs(out[0]-0.125f)<0.002f,"active take and gain automation should apply");
}
void testRegionCompingRender() {
 using namespace ventu::daw;
 auto project = makeProject();
 std::string error;
 require(addTake(project, 1u, "clip-1",
     {"take-b", "Take B", makeTone("asset-b", 0.75f), 0u, 256u},
     false, &error), "alternate take should be added without changing the active take");
 require(setCompRegion(project, 1u, "clip-1", 64u, 128u, 1u, &error),
     "first comp region should be accepted");
 require(setCompRegion(project, 1u, "clip-1", 192u, 256u, 1u, &error),
     "second comp region should be accepted");
 require(validateProject(project).valid(), "comp regions should satisfy project validation");

 AudioEngine engine;
 require(engine.prepare(project, 128u, &error), "comp project should prepare");
 require(engine.start(), "comp project should start");
 std::vector<float> output(256u);
 require(engine.renderBlock(output.data(), 128u), "first comp block should render");
 require(std::fabs(output[0] - 0.25f) < 0.0001f, "base take should render before the first comp region");
 require(std::fabs(output[63u * 2u] - 0.25f) < 0.0001f, "base take should render through the frame before comp-in");
 require(std::fabs(output[64u * 2u] - 0.75f) < 0.0001f, "alternate take should start at the inclusive comp-in frame");
 require(std::fabs(output[127u * 2u] - 0.75f) < 0.0001f, "alternate take should render through the frame before comp-out");

 require(engine.renderBlock(output.data(), 128u), "second comp block should render");
 require(std::fabs(output[0] - 0.25f) < 0.0001f, "base take should resume after comp-out");
 require(std::fabs(output[63u * 2u] - 0.25f) < 0.0001f, "base take should render before the second comp region");
 require(std::fabs(output[64u * 2u] - 0.75f) < 0.0001f, "comp region should render across an audio block boundary");
}

void testCompRegionReplacementIsTransactional() {
 using namespace ventu::daw;
 auto project = makeProject();
 std::string error;
 require(addTake(project, 1u, "clip-1",
     {"take-b", "Take B", makeTone("asset-b", 0.5f), 0u, 256u}, false, &error),
     "second take should be added");
 require(addTake(project, 1u, "clip-1",
     {"take-c", "Take C", makeTone("asset-c", 0.75f), 0u, 256u}, false, &error),
     "third take should be added");
 require(setCompRegion(project, 1u, "clip-1", 32u, 96u, 1u, &error),
     "initial comp region should be added");
 require(setCompRegion(project, 1u, "clip-1", 48u, 80u, 0u, &error),
     "overlap should replace only the requested range");
 require(setCompRegion(project, 1u, "clip-1", 96u, 128u, 1u, &error),
     "adjacent regions from the same take should be accepted");

 const auto regions = project.tracks[0].clips[0].compRegions;
 require(regions.size() == 3u, "overlap splitting and adjacent coalescing should produce three regions");
 require(regions[0].startFrame == 32u && regions[0].endFrame == 48u && regions[0].takeIndex == 1u,
     "left fragment should preserve its original take");
 require(regions[1].startFrame == 48u && regions[1].endFrame == 80u && regions[1].takeIndex == 0u,
     "replacement should occupy the exact requested range");
 require(regions[2].startFrame == 80u && regions[2].endFrame == 128u && regions[2].takeIndex == 1u,
     "right fragment and adjacent same-take range should be coalesced");

 const auto beforeInvalidEdit = project.tracks[0].clips[0].compRegions;
 require(!setCompRegion(project, 1u, "clip-1", 96u, 96u, 2u, &error),
     "empty comp range must be rejected");
 require(project.tracks[0].clips[0].compRegions.size() == beforeInvalidEdit.size(),
     "rejected edit must not mutate the region count");
 for (std::size_t index = 0u; index < beforeInvalidEdit.size(); ++index) {
     const auto& actual = project.tracks[0].clips[0].compRegions[index];
     const auto& expected = beforeInvalidEdit[index];
     require(actual.startFrame == expected.startFrame && actual.endFrame == expected.endFrame
             && actual.takeIndex == expected.takeIndex,
         "rejected edit must preserve all existing regions");
 }
 require(clearCompRegions(project, 1u, "clip-1", &error),
     "comp regions should be clearable");
 require(project.tracks[0].clips[0].compRegions.empty(),
     "clearing comping should restore active-take rendering");
}

void testProjectRejectsOverlappingCompRegions() {
 using namespace ventu::daw;
 auto project = makeProject();
 project.tracks[0].clips[0].compRegions = {{32u, 96u, 0u}, {80u, 128u, 0u}};
 require(!validateProject(project).valid(),
     "project validation must reject overlapping comp regions supplied outside the edit API");
}

void testRoutingMixerSolo(){
 using namespace ventu::daw;auto p=makeProject();Track bus;bus.id=2u;bus.name="Bus";bus.kind=TrackKind::Bus;p.tracks.push_back(bus);p.tracks[0].outputBusId=2u;
 std::string error;AudioEngine e;require(e.prepare(p,128u,&error),"one-way bus should prepare");require(e.start(),"engine should start");std::vector<float> out(256u);
 require(e.renderBlock(out.data(),128u),"bus graph should render");require(std::fabs(out[0]-0.25f)<0.0001f,"audio should traverse output bus");
 p.tracks[1].outputBusId=1u;require(!validateProject(p).valid(),"routing cycle should be rejected");
 auto m=makeProject();Track second;second.id=2u;second.name="Right";second.gainDb=-6.0206f;second.pan=1.0f;Clip c;c.id="right-clip";c.lengthFrames=256u;c.takes.push_back({"right-take","Right take",makeTone("right-source",0.5f),0u,256u});second.clips.push_back(c);m.tracks.push_back(second);
 require(e.prepare(m,128u,&error),"mixer project should prepare");require(e.start(),"mixer should start");require(e.renderBlock(out.data(),128u),"mixer should render");
 require(std::fabs(out[0]-0.25f)<0.0001f&&std::fabs(out[1]-0.50f)<0.002f,"pan and gain should mix both tracks");require(e.masterMeter().peak>=0.49f,"master peak meter should be updated");require(std::fabs(e.trackMeter(1u).rms-0.25f)<0.0001f,"track RMS meter should be available");
 e.stop();m.tracks[0].solo=true;require(e.prepare(m,128u,&error),"solo graph should prepare");require(e.start(),"solo should start");require(e.renderBlock(out.data(),128u),"solo should render");
 require(std::fabs(out[0]-0.25f)<0.0001f&&std::fabs(out[1]-0.25f)<0.0001f,"solo should mute unrelated tracks");
}
void testRecording(){
 using namespace ventu::daw;auto p=makeProject();p.tracks[0].armed=true;AudioEngine e;std::string error;require(e.prepare(p,128u,&error),"record graph should prepare");
 auto noArm=p;noArm.tracks[0].armed=false;AudioEngine e2;require(e2.prepare(noArm,128u,&error),"disarmed graph should prepare");require(!e2.beginRecording(1u,8u,&error),"disarmed track must not record");
 require(e.beginRecording(1u,8u,&error),"armed audio track should record");const float input[]={0.1f,-0.1f,0.2f,-0.2f,0.3f,-0.3f,0.4f,-0.4f,0.5f,-0.5f,0.6f,-0.6f,0.7f,-0.7f,0.8f,-0.8f,0.9f,-0.9f,1.0f,-1.0f};
 require(e.captureInput(input,10u,2u)==8u,"capture should stop at preallocated capacity");require(e.recordingOverflowed(),"capture overflow must be visible");
 auto result=e.finishRecording("recorded-take","Recorded Take",&error);require(result.has_value(),"recording should finalize after callback stop");require(result->trackId==1u&&result->take.lengthFrames==8u,"recorded take metadata should be kept");require(result->take.source->samples[0]==0.1f,"captured PCM should be retained");
}

class DoubleInsert final : public ventu::daw::AudioProcessor {
public:
 bool prepare(unsigned rate,std::size_t block,std::string& error) override {
  prepared = rate == 48000u && block == 128u;
  if (!prepared) error = "unexpected insert format";
  return prepared;
 }
 bool process(float* left,float* right,std::size_t frames) noexcept override {
  if (!prepared) return false;
  for (std::size_t i=0u;i<frames;++i) { left[i]*=2.0f; right[i]*=2.0f; }
  return true;
 }
 void reset() noexcept override {}
 std::size_t latencyFrames() const noexcept override { return 12u; }
 std::size_t tailFrames() const noexcept override { return 48u; }
 bool prepared{false};
};
void testRealtimeInsertChain(){
 using namespace ventu::daw;
 auto project=makeProject();
 auto insert=std::make_shared<DoubleInsert>();
 project.tracks[0].inserts.push_back(insert);
 AudioEngine engine;
 std::string error;
 require(engine.prepare(project,128u,&error),"insert chain should prepare");
 require(insert->prepared,"insert should prepare outside the render callback");
 require(engine.trackInsertLatencyFrames(1u)==12u,"insert latency should be reported to the graph");
 require(engine.trackInsertTailFrames(1u)==48u,"insert tail should be reported to the graph");
 require(engine.start(),"insert chain should start");
 std::vector<float> output(256u);
 require(engine.renderBlock(output.data(),128u),"insert chain should process a block");
 require(std::fabs(output[0]-0.5f)<0.0001f,"insert processing should run before the channel fader");
}


void testRealtimeMasterInsertChain(){
 using namespace ventu::daw;
 auto project=makeProject();
 auto insert=std::make_shared<DoubleInsert>();
 project.masterInserts.push_back(insert);
 AudioEngine engine;
 std::string error;
 require(engine.prepare(project,128u,&error),"master insert chain should prepare");
 require(engine.masterInsertLatencyFrames()==12u,"master insert latency should be reported");
 require(engine.masterInsertTailFrames()==48u,"master insert tail should be reported");
 require(engine.start(),"master insert graph should start");
 std::vector<float> output(256u);
 require(engine.renderBlock(output.data(),128u),"master insert should process the stereo master block");
 require(std::fabs(output[0]-0.5f)<0.0001f,"master insert should process post-mix stereo audio");
}

void testLimits(){
 using namespace ventu::daw;auto p=makeProject();AudioEngine e;std::string error;require(!e.prepare(p,kMaxBlockFrames+1u,&error),"oversized callback must be rejected");Project bad;bad.sampleRate=1000u;require(!validateProject(bad).valid(),"unsupported sample rate must be rejected");require(!e.setMasterGainDb(25.0f),"excessive master gain must fail");require(e.setMasterGainDb(-6.0206f),"valid master gain should pass");
}
}

void testCaptureInputSanitizesAndBoundsRecording() {
 using namespace ventu::daw;
 auto project = makeProject();
 project.tracks[0].armed = true;
 AudioEngine engine;
 std::string error;
 require(engine.prepare(project, 128u, &error), "recording project should prepare");

 require(engine.beginRecording(1u, 2u, &error), "armed audio track should accept capture");
 require(!engine.beginRecording(1u, 1u, &error),
     "an active recording must not have its backing buffer reinitialized");
 const float input[] = {
     0.25f, std::numeric_limits<float>::quiet_NaN(),
     std::numeric_limits<float>::infinity(), -0.5f
 };
 require(engine.captureInput(input, 2u, 2u) == 2u,
     "capture should accept the available stereo frames");
 auto recorded = engine.finishRecording("capture-1", "Captured input", &error);
 require(recorded.has_value(), "captured frames should produce a take");
 const auto& samples = recorded->take.source->samples;
 require(samples.size() == 4u, "stereo capture should retain two frames");
 require(std::fabs(samples[0] - 0.25f) < 0.0001f
         && samples[1] == 0.0f && samples[2] == 0.0f
         && std::fabs(samples[3] + 0.5f) < 0.0001f,
     "non-finite input samples should be replaced with silence");

 require(engine.beginRecording(1u, 1u, &error), "a second bounded capture should start");
 const float overflow_input[] = {0.125f, 0.25f, 0.5f, 0.75f};
 require(engine.captureInput(overflow_input, 2u, 2u) == 1u,
     "capture must stop at the allocated frame capacity");
 require(engine.recordingOverflowed(), "truncated capture must expose its overflow flag");
 auto bounded = engine.finishRecording("capture-2", "Bounded input", &error);
 require(bounded.has_value() && bounded->take.lengthFrames == 1u,
     "bounded capture must preserve exactly the accepted frame");
}

int main(){testTransport();testCaptureInputSanitizesAndBoundsRecording();testTakesAutomation();testRegionCompingRender();testCompRegionReplacementIsTransactional();testProjectRejectsOverlappingCompRegions();testRoutingMixerSolo();testRecording();testRealtimeInsertChain();testRealtimeMasterInsertChain();testLimits();std::cout<<"Ventu DAW engine tests passed\n";return EXIT_SUCCESS;}
