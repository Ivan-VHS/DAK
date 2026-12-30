#include "daw_engine.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace ventu::daw {
namespace {
constexpr std::size_t kNoTrack = static_cast<std::size_t>(-1);
constexpr float kMinGainDb = -96.0f;
constexpr float kMaxGainDb = 24.0f;
constexpr double kPi = 3.14159265358979323846;

bool validIdentifier(std::string_view value) noexcept {
    if (value.empty() || value.size() > 128u) return false;
    for (const unsigned char ch : value) if (ch < 0x21u || ch > 0x7eu) return false;
    return true;
}
bool finiteSamples(const AudioAsset& source) noexcept {
    if (source.channels != 1u && source.channels != 2u) return false;
    if (source.sampleRate < 8000u || source.sampleRate > 192000u ||
        source.samples.empty() || source.samples.size() % source.channels != 0u) return false;
    const auto frames = source.frameCount();
    if (frames == 0u || frames > kMaxAudioFrames) return false;
    return std::all_of(source.samples.begin(), source.samples.end(),
                       [](float value) { return std::isfinite(value); });
}
float dbToGain(float db) noexcept { return std::pow(10.0f, db / 20.0f); }
void setError(std::string* out, const std::string& message) { if (out) *out = message; }
bool findTrack(const Project& project, TrackId id) noexcept {
    return std::any_of(project.tracks.begin(), project.tracks.end(),
                       [id](const Track& track) { return track.id == id; });
}
} // namespace

std::size_t AudioAsset::frameCount() const noexcept {
    return channels == 0u ? 0u : samples.size() / static_cast<std::size_t>(channels);
}

ValidationReport validateProject(const Project& project) {
    ValidationReport report;
    if (project.name.empty() || project.name.size() > 256u) report.errors.emplace_back("project name must contain 1..256 characters");
    if (project.sampleRate < 8000u || project.sampleRate > 192000u) report.errors.emplace_back("project sample rate must be between 8000 and 192000 Hz");
    if (!std::isfinite(project.tempo) || project.tempo < 20.0 || project.tempo > 400.0) report.errors.emplace_back("project tempo must be finite and between 20 and 400 BPM");
    if (project.numerator == 0u || project.numerator > 32u ||
        (project.denominator != 1u && project.denominator != 2u && project.denominator != 4u &&
         project.denominator != 8u && project.denominator != 16u)) report.errors.emplace_back("time signature is unsupported");
    if (project.tracks.size() > kMaxTracks) report.errors.emplace_back("project exceeds the 64-track limit");
    if (project.masterInserts.size() > kMaxInsertsPerTrack) report.errors.emplace_back("master exceeds the 32-insert processor limit");
    for (const auto& insert : project.masterInserts) if (!insert) report.errors.emplace_back("master insert processor cannot be null");

    std::unordered_map<TrackId, std::size_t> trackIndex;
    std::unordered_set<std::string> objectIds;
    trackIndex.reserve(project.tracks.size());
    for (std::size_t i = 0u; i < project.tracks.size(); ++i) {
        const auto& track = project.tracks[i];
        if (track.id == 0u || !trackIndex.emplace(track.id, i).second) report.errors.emplace_back("track IDs must be non-zero and unique");
        if (track.name.empty() || track.name.size() > 128u) report.errors.emplace_back("track names must contain 1..128 characters");
        if (track.kind != TrackKind::Audio && track.kind != TrackKind::Bus && track.kind != TrackKind::Midi)
            report.errors.emplace_back("track kind is invalid");
        if (!std::isfinite(track.gainDb) || track.gainDb < kMinGainDb || track.gainDb > kMaxGainDb) report.errors.emplace_back("track gain is outside -96..+24 dB");
        if (!std::isfinite(track.pan) || track.pan < -1.0f || track.pan > 1.0f) report.errors.emplace_back("track pan is outside -1..+1");
        if (track.kind != TrackKind::Audio && !track.clips.empty()) report.errors.emplace_back("only audio tracks can contain audio clips; MIDI event playback is not implemented yet");
        if (track.kind != TrackKind::Audio && track.armed) report.errors.emplace_back("only audio tracks can be record-armed");
        if (track.clips.size() > kMaxClipsPerTrack) report.errors.emplace_back("track exceeds the clip limit");
        if (track.inserts.size() > kMaxInsertsPerTrack) report.errors.emplace_back("track exceeds the 32-insert processor limit");
        for (const auto& insert : track.inserts) if (!insert) report.errors.emplace_back("track insert processor cannot be null");

        for (const auto& clip : track.clips) {
            if (!validIdentifier(clip.id) || !objectIds.insert(clip.id).second) report.errors.emplace_back("clip IDs must be valid, unique printable identifiers");
            if (clip.lengthFrames == 0u || clip.lengthFrames > kMaxAudioFrames) report.errors.emplace_back("clip length is outside the supported frame range");
            if (clip.positionFrames > std::numeric_limits<std::uint64_t>::max() - clip.lengthFrames) report.errors.emplace_back("clip end position overflows the timeline frame counter");
            if (clip.takes.empty() || clip.takes.size() > kMaxTakesPerClip) report.errors.emplace_back("each clip must contain 1..64 takes");
            if (clip.activeTake >= clip.takes.size()) report.errors.emplace_back("clip active-take index is out of range");
            for (const auto& take : clip.takes) {
                if (!validIdentifier(take.id) || !objectIds.insert(take.id).second) report.errors.emplace_back("take IDs must be valid, unique printable identifiers");
                if (take.name.empty() || take.name.size() > 128u) report.errors.emplace_back("take names must contain 1..128 characters");
                if (!take.source || !finiteSamples(*take.source)) { report.errors.emplace_back("take source is missing or contains invalid audio data"); continue; }
                if (take.source->sampleRate != project.sampleRate) report.errors.emplace_back("take sample rate must match the project sample rate; resample before insertion");
                if (take.lengthFrames == 0u || take.lengthFrames > kMaxAudioFrames ||
                    take.sourceOffsetFrames > take.source->frameCount() ||
                    take.lengthFrames > take.source->frameCount() - take.sourceOffsetFrames)
                    report.errors.emplace_back("take source range exceeds its audio asset");
                if (take.lengthFrames < clip.lengthFrames) report.errors.emplace_back("takes must cover the full clip duration");
            }

            if (clip.compRegions.size() > kMaxCompRegions)
                report.errors.emplace_back("clip exceeds the 4096 comp-region limit");
            std::size_t previousCompEnd = 0u;
            bool firstCompRegion = true;
            for (const auto& region : clip.compRegions) {
                if (region.startFrame >= region.endFrame)
                    report.errors.emplace_back("comp regions must have a non-empty [start, end) range");
                if (region.endFrame > clip.lengthFrames)
                    report.errors.emplace_back("comp region exceeds the clip frame range");
                if (region.takeIndex >= clip.takes.size())
                    report.errors.emplace_back("comp region references a missing take");
                if (!firstCompRegion && region.startFrame < previousCompEnd)
                    report.errors.emplace_back("comp regions must be sorted and non-overlapping");
                previousCompEnd = region.endFrame;
                firstCompRegion = false;
            }
        }

        std::size_t pointCount = 0u;
        bool hasGainLane = false, hasPanLane = false;
        for (const auto& lane : track.automation) {
            pointCount += lane.points.size();
            if (lane.target == AutomationTarget::GainDb) {
                if (hasGainLane) report.errors.emplace_back("a track may have only one gain automation lane");
                hasGainLane = true;
            } else if (lane.target == AutomationTarget::Pan) {
                if (hasPanLane) report.errors.emplace_back("a track may have only one pan automation lane");
                hasPanLane = true;
            } else report.errors.emplace_back("automation target is invalid");
            if (lane.points.empty()) report.errors.emplace_back("automation lanes must contain at least one point");
            std::uint64_t previousFrame = 0u;
            bool first = true;
            for (const auto& point : lane.points) {
                if (!std::isfinite(point.value)) report.errors.emplace_back("automation values must be finite");
                if (!first && point.frame <= previousFrame) report.errors.emplace_back("automation points must be strictly ordered by timeline frame");
                if (lane.target == AutomationTarget::GainDb && (point.value < kMinGainDb || point.value > kMaxGainDb)) report.errors.emplace_back("gain automation is outside -96..+24 dB");
                if (lane.target == AutomationTarget::Pan && (point.value < -1.0f || point.value > 1.0f)) report.errors.emplace_back("pan automation is outside -1..+1");
                previousFrame = point.frame; first = false;
            }
        }
        if (pointCount > kMaxAutomationPoints) report.errors.emplace_back("track automation exceeds the point limit");
    }

    std::vector<std::vector<std::size_t>> edges(project.tracks.size());
    std::vector<std::size_t> indegree(project.tracks.size(), 0u);
    for (std::size_t i = 0u; i < project.tracks.size(); ++i) {
        const auto& track = project.tracks[i];
        const auto addEdge = [&](TrackId id) {
            if (id == 0u) return;
            const auto it = trackIndex.find(id);
            if (it == trackIndex.end()) { report.errors.emplace_back("routing target does not exist"); return; }
            if (project.tracks[it->second].kind != TrackKind::Bus) { report.errors.emplace_back("routing targets must be bus tracks"); return; }
            edges[i].push_back(it->second); ++indegree[it->second];
        };
        if (track.outputBusId == track.id) report.errors.emplace_back("a track cannot route to itself"); else addEdge(track.outputBusId);
        for (const auto& send : track.sends) {
            if (send.targetBusId == track.id) report.errors.emplace_back("a track cannot send to itself");
            if (!std::isfinite(send.gainDb) || send.gainDb < kMinGainDb || send.gainDb > kMaxGainDb) report.errors.emplace_back("send gain is outside -96..+24 dB");
            addEdge(send.targetBusId);
        }
    }
    std::queue<std::size_t> ready;
    for (std::size_t i = 0u; i < indegree.size(); ++i) if (indegree[i] == 0u) ready.push(i);
    std::size_t visited = 0u;
    while (!ready.empty()) {
        const auto node = ready.front(); ready.pop(); ++visited;
        for (const auto target : edges[node]) if (--indegree[target] == 0u) ready.push(target);
    }
    if (visited != project.tracks.size()) report.errors.emplace_back("mixer routing contains a feedback cycle");
    return report;
}

bool addTrack(Project& project, Track track, std::string* error) {
    if (project.tracks.size() >= kMaxTracks) { setError(error, "project has reached the 64-track limit"); return false; }
    if (track.id == 0u || track.name.empty() || track.name.size() > 128u || findTrack(project, track.id)) {
        setError(error, "track requires a unique non-zero ID and a name of 1..128 characters"); return false;
    }
    project.tracks.push_back(std::move(track)); return true;
}

bool addTake(Project& project, TrackId trackId, const std::string& clipId, Take take, bool makeActive, std::string* error) {
    for (auto& track : project.tracks) {
        if (track.id != trackId) continue;
        if (track.kind != TrackKind::Audio) { setError(error, "takes can only be added to audio tracks"); return false; }
        for (auto& clip : track.clips) {
            if (clip.id != clipId) continue;
            if (clip.takes.size() >= kMaxTakesPerClip) { setError(error, "clip has reached the 64-take limit"); return false; }
            if (!take.source || !finiteSamples(*take.source) || take.lengthFrames == 0u ||
                take.sourceOffsetFrames > take.source->frameCount() ||
                take.lengthFrames > take.source->frameCount() - take.sourceOffsetFrames ||
                take.lengthFrames < clip.lengthFrames || take.source->sampleRate != project.sampleRate ||
                !validIdentifier(take.id) || take.name.empty() || take.name.size() > 128u) {
                setError(error, "take format, ID, name or source range is incompatible with the clip"); return false;
            }
            for (const auto& otherTrack : project.tracks) for (const auto& otherClip : otherTrack.clips)
                for (const auto& otherTake : otherClip.takes) if (otherTake.id == take.id) {
                    setError(error, "take ID already exists in this project"); return false;
                }
            clip.takes.push_back(std::move(take)); if (makeActive) clip.activeTake = clip.takes.size()-1u; return true;
        }
        setError(error, "clip was not found on the selected track"); return false;
    }
    setError(error, "track was not found"); return false;
}

bool selectTake(Project& project, TrackId trackId, const std::string& clipId, std::size_t takeIndex, std::string* error) {
    for (auto& track : project.tracks) if (track.id == trackId) {
        if (track.kind != TrackKind::Audio) { setError(error, "takes can only be selected on audio tracks"); return false; }
        for (auto& clip : track.clips) if (clip.id == clipId) {
            if (takeIndex >= clip.takes.size()) { setError(error, "take index is out of range"); return false; }
            clip.activeTake = takeIndex; return true;
        }
        setError(error, "clip was not found on the selected track"); return false;
    }
    setError(error, "track was not found"); return false;
}
bool setCompRegion(Project& project, TrackId trackId, const std::string& clipId,
                    std::size_t startFrame, std::size_t endFrame,
                    std::size_t takeIndex, std::string* error) {
    for (auto& track : project.tracks) {
        if (track.id != trackId) continue;
        if (track.kind != TrackKind::Audio) {
            setError(error, "comp regions can only be edited on audio tracks");
            return false;
        }
        for (auto& clip : track.clips) {
            if (clip.id != clipId) continue;
            if (clip.compRegions.size() > kMaxCompRegions) {
                setError(error, "clip comp-region state exceeds the 4096-region limit");
                return false;
            }
            std::size_t previousEnd = 0u;
            bool firstRegion = true;
            for (const auto& existing : clip.compRegions) {
                if (existing.startFrame >= existing.endFrame ||
                    existing.endFrame > clip.lengthFrames ||
                    existing.takeIndex >= clip.takes.size() ||
                    (!firstRegion && existing.startFrame < previousEnd)) {
                    setError(error, "existing comp-region state is invalid; repair or clear it before editing");
                    return false;
                }
                previousEnd = existing.endFrame;
                firstRegion = false;
            }
            if (startFrame >= endFrame || endFrame > clip.lengthFrames) {
                setError(error, "comp region must be a non-empty clip-relative [start, end) range");
                return false;
            }
            if (takeIndex >= clip.takes.size()) {
                setError(error, "comp region take index is out of range");
                return false;
            }

            std::vector<CompRegion> candidate;
            candidate.reserve(clip.compRegions.size() + 1u);
            for (const auto& existing : clip.compRegions) {
                if (existing.endFrame <= startFrame || existing.startFrame >= endFrame) {
                    candidate.push_back(existing);
                    continue;
                }
                if (existing.startFrame < startFrame)
                    candidate.push_back({existing.startFrame, startFrame, existing.takeIndex});
                if (existing.endFrame > endFrame)
                    candidate.push_back({endFrame, existing.endFrame, existing.takeIndex});
            }
            candidate.push_back({startFrame, endFrame, takeIndex});
            std::sort(candidate.begin(), candidate.end(),
                      [](const CompRegion& left, const CompRegion& right) {
                          return left.startFrame < right.startFrame;
                      });

            std::vector<CompRegion> compact;
            compact.reserve(candidate.size());
            for (const auto& region : candidate) {
                if (!compact.empty() &&
                    compact.back().endFrame == region.startFrame &&
                    compact.back().takeIndex == region.takeIndex) {
                    compact.back().endFrame = region.endFrame;
                } else {
                    compact.push_back(region);
                }
            }
            if (compact.size() > kMaxCompRegions) {
                setError(error, "comp edit would exceed the 4096-region limit");
                return false;
            }
            clip.compRegions.swap(compact);
            return true;
        }
        setError(error, "clip was not found on the selected track");
        return false;
    }
    setError(error, "track was not found");
    return false;
}

bool clearCompRegions(Project& project, TrackId trackId, const std::string& clipId,
                      std::string* error) {
    for (auto& track : project.tracks) {
        if (track.id != trackId) continue;
        if (track.kind != TrackKind::Audio) {
            setError(error, "comp regions can only be cleared on audio tracks");
            return false;
        }
        for (auto& clip : track.clips) {
            if (clip.id != clipId) continue;
            clip.compRegions.clear();
            return true;
        }
        setError(error, "clip was not found on the selected track");
        return false;
    }
    setError(error, "track was not found");
    return false;
}


bool AudioEngine::prepare(const Project& project, std::size_t maxBlockFrames, std::string* error) {
    stop(); prepared_.store(false, std::memory_order_release);
    if (maxBlockFrames == 0u || maxBlockFrames > kMaxBlockFrames) { setError(error, "maximum audio block must be between 1 and 8192 frames"); return false; }
    const auto validation = validateProject(project);
    if (!validation.valid()) { setError(error, validation.errors.front()); return false; }

    std::unordered_map<TrackId,std::size_t> indexById;
    indexById.reserve(project.tracks.size());
    for (std::size_t i=0u;i<project.tracks.size();++i) indexById.emplace(project.tracks[i].id,i);

    std::vector<std::vector<std::size_t>> edges(project.tracks.size());
    std::vector<std::size_t> indegree(project.tracks.size(),0u);
    for (std::size_t i=0u;i<project.tracks.size();++i) {
        const auto add=[&](TrackId id){ if(id==0u)return; const auto it=indexById.find(id); if(it!=indexById.end()){edges[i].push_back(it->second);++indegree[it->second];} };
        add(project.tracks[i].outputBusId);
        for(const auto& send:project.tracks[i].sends)add(send.targetBusId);
    }
    std::queue<std::size_t> ready;
    for(std::size_t i=0u;i<indegree.size();++i)if(indegree[i]==0u)ready.push(i);
    std::vector<std::size_t> order;order.reserve(project.tracks.size());
    while(!ready.empty()){const auto node=ready.front();ready.pop();order.push_back(node);for(auto to:edges[node])if(--indegree[to]==0u)ready.push(to);}
    if(order.size()!=project.tracks.size()){setError(error,"mixer routing contains a feedback cycle");return false;}

    bool anySolo=false;for(const auto& track:project.tracks)anySolo=anySolo||track.solo;
    std::vector<RuntimeTrack> runtime;runtime.reserve(project.tracks.size());
    for(const auto& source:project.tracks){
        RuntimeTrack track;track.id=source.id;track.kind=source.kind;track.gain=dbToGain(source.gainDb);track.gainDb=source.gainDb;track.pan=source.pan;
        track.muted=source.muted;track.solo=source.solo;track.armed=source.armed;track.audibleInSolo=!anySolo||source.solo;
        track.outputBusIndex=source.outputBusId==0u?kNoTrack:indexById.at(source.outputBusId);
        track.left.assign(maxBlockFrames,0.0f);track.right.assign(maxBlockFrames,0.0f);
        track.clips.reserve(source.clips.size());
        for (const auto& clip : source.clips) {
            RuntimeClip runtimeClip;
            runtimeClip.positionFrames = clip.positionFrames;
            runtimeClip.lengthFrames = clip.lengthFrames;
            runtimeClip.activeTake = clip.activeTake;
            runtimeClip.takes.reserve(clip.takes.size());
            for (const auto& take : clip.takes)
                runtimeClip.takes.push_back({take.source, take.sourceOffsetFrames, take.lengthFrames});
            runtimeClip.compRegions = clip.compRegions;
            track.clips.push_back(std::move(runtimeClip));
        }
        track.sends.reserve(source.sends.size());
        for(const auto& send:source.sends)track.sends.push_back({indexById.at(send.targetBusId),dbToGain(send.gainDb),send.preFader});
        track.automation.reserve(source.automation.size());
        for(const auto& lane:source.automation)track.automation.push_back({lane.target,lane.points,0u});
        track.inserts.reserve(source.inserts.size());
        for (const auto& insert : source.inserts) {
            std::string insertError;
            bool ok = false;
            try { ok = insert->prepare(project.sampleRate, maxBlockFrames, insertError); }
            catch (...) { insertError = "insert prepare threw an exception"; }
            if (!ok) {
                setError(error, insertError.empty() ? "insert processor prepare failed" : insertError);
                insert->reset();
                for (auto& preparedInsert : track.inserts) preparedInsert->reset();
                for (auto& preparedTrack : runtime) for (auto& preparedInsert : preparedTrack.inserts) preparedInsert->reset();
                return false;
            }
            insert->reset();
            const auto latency = insert->latencyFrames();
            const auto tail = insert->tailFrames();
            if (latency > std::numeric_limits<std::size_t>::max() - track.insertLatencyFrames) {
                setError(error, "insert latency sum overflows");
                insert->reset();
                for (auto& preparedInsert : track.inserts) preparedInsert->reset();
                for (auto& preparedTrack : runtime) for (auto& preparedInsert : preparedTrack.inserts) preparedInsert->reset();
                return false;
            }
            track.insertLatencyFrames += latency;
            if (tail == std::numeric_limits<std::size_t>::max() ||
                track.insertTailFrames == std::numeric_limits<std::size_t>::max() ||
                tail > std::numeric_limits<std::size_t>::max() - track.insertTailFrames)
                track.insertTailFrames = std::numeric_limits<std::size_t>::max();
            else
                track.insertTailFrames += tail;
            track.inserts.push_back(insert);
        }
        runtime.push_back(std::move(track));
    }
    std::vector<std::shared_ptr<AudioProcessor>> masterInserts;
    masterInserts.reserve(project.masterInserts.size());
    std::vector<float> masterLeft(maxBlockFrames,0.0f),masterRight(maxBlockFrames,0.0f);
    std::size_t masterLatency=0u,masterTail=0u;
    for (const auto& insert : project.masterInserts) {
        std::string insertError;
        bool ok=false;
        try { ok=insert->prepare(project.sampleRate,maxBlockFrames,insertError); }
        catch (...) { insertError="master insert prepare threw an exception"; }
        if (!ok) {
            setError(error,insertError.empty()?"master insert processor prepare failed":insertError);
            insert->reset();
            for (auto& preparedInsert : masterInserts) preparedInsert->reset();
            for (auto& preparedTrack : runtime) for (auto& preparedInsert : preparedTrack.inserts) preparedInsert->reset();
            return false;
        }
        insert->reset();
        const auto latency=insert->latencyFrames(),tail=insert->tailFrames();
        if (latency>std::numeric_limits<std::size_t>::max()-masterLatency) {
            setError(error,"master insert latency sum overflows");
            insert->reset();
            for (auto& preparedInsert : masterInserts) preparedInsert->reset();
            for (auto& preparedTrack : runtime) for (auto& preparedInsert : preparedTrack.inserts) preparedInsert->reset();
            return false;
        }
        masterLatency+=latency;
        if (tail==std::numeric_limits<std::size_t>::max() ||
            masterTail==std::numeric_limits<std::size_t>::max() ||
            tail>std::numeric_limits<std::size_t>::max()-masterTail)
            masterTail=std::numeric_limits<std::size_t>::max();
        else
            masterTail+=tail;
        masterInserts.push_back(insert);
    }

    // Soloing a bus retains all upstream tracks; soloing a channel retains its bus path.
    if(anySolo){
        for(std::size_t soloIndex=0u;soloIndex<runtime.size();++soloIndex){
            if(!runtime[soloIndex].solo)continue;
            std::vector<std::size_t> pending{soloIndex};
            std::vector<bool> seen(runtime.size(),false);
            while(!pending.empty()){
                const auto current=pending.back();pending.pop_back();if(seen[current])continue;seen[current]=true;runtime[current].audibleInSolo=true;
                const auto& selected=runtime[current];
                // A soloed channel must remain audible through the buses it feeds.
                if(selected.kind==TrackKind::Audio){
                    std::vector<std::size_t> busPending;
                    if(selected.outputBusIndex!=kNoTrack)busPending.push_back(selected.outputBusIndex);
                    for(const auto& send:selected.sends)busPending.push_back(send.targetIndex);
                    std::vector<bool> busSeen(runtime.size(),false);
                    while(!busPending.empty()){
                        const auto busIndex=busPending.back();busPending.pop_back();
                        if(busSeen[busIndex])continue;
                        busSeen[busIndex]=true;runtime[busIndex].audibleInSolo=true;
                        const auto& bus=runtime[busIndex];
                        if(bus.outputBusIndex!=kNoTrack)busPending.push_back(bus.outputBusIndex);
                        for(const auto& send:bus.sends)busPending.push_back(send.targetIndex);
                    }
                }
                // When the selected node is a bus, walk back to every source feeding it.
                if(selected.kind==TrackKind::Bus){
                    for(std::size_t source=0u;source<runtime.size();++source){
                        const auto& candidate=runtime[source];bool feeds=candidate.outputBusIndex==current;
                        for(const auto& send:candidate.sends)feeds=feeds||send.targetIndex==current;
                        if(feeds){runtime[source].audibleInSolo=true;pending.push_back(source);}
                    }
                }
            }
        }
    }

    tracks_=std::move(runtime);renderOrder_=std::move(order);masterInserts_=std::move(masterInserts);
    masterLeft_=std::move(masterLeft);masterRight_=std::move(masterRight);
    masterInsertLatencyFrames_=masterLatency;masterInsertTailFrames_=masterTail;
    maxBlockFrames_=maxBlockFrames;sampleRate_=project.sampleRate;
    hasSolo_=anySolo;masterGain_.store(1.0f,std::memory_order_release);positionFrames_.store(0u,std::memory_order_release);
    recording_.store(false,std::memory_order_release);recordingOverflow_.store(false,std::memory_order_release);recordingFrames_.store(0u,std::memory_order_release);
    recordingBuffer_.clear();recordingCapacityFrames_=0u;recordingTrackId_=0u;clearMeters();prepared_.store(true,std::memory_order_release);return true;
}

void AudioEngine::release() noexcept {
    stop();recording_.store(false,std::memory_order_release);prepared_.store(false,std::memory_order_release);
    tracks_.clear();renderOrder_.clear();masterInserts_.clear();masterLeft_.clear();masterRight_.clear();
    masterInsertLatencyFrames_=0u;masterInsertTailFrames_=0u;recordingBuffer_.clear();maxBlockFrames_=0u;sampleRate_=0u;recordingCapacityFrames_=0u;recordingTrackId_=0u;
    positionFrames_.store(0u,std::memory_order_release);recordingFrames_.store(0u,std::memory_order_release);recordingOverflow_.store(false,std::memory_order_release);clearMeters();
}
bool AudioEngine::start() noexcept { if(!prepared_.load(std::memory_order_acquire))return false;playing_.store(true,std::memory_order_release);return true; }
void AudioEngine::stop() noexcept { playing_.store(false,std::memory_order_release); }
bool AudioEngine::seek(std::uint64_t frame) noexcept {
    if(!prepared_.load(std::memory_order_acquire)||playing_.load(std::memory_order_acquire))return false;
    positionFrames_.store(frame,std::memory_order_release);for(auto& track:tracks_)for(auto& lane:track.automation)lane.cursor=0u;return true;
}
bool AudioEngine::isPrepared()const noexcept{return prepared_.load(std::memory_order_acquire);}
bool AudioEngine::isPlaying()const noexcept{return playing_.load(std::memory_order_acquire);}
std::uint64_t AudioEngine::positionFrames()const noexcept{return positionFrames_.load(std::memory_order_acquire);}
unsigned AudioEngine::sampleRate()const noexcept{return sampleRate_;}
std::size_t AudioEngine::maxBlockFrames()const noexcept{return maxBlockFrames_;}
bool AudioEngine::setMasterGainDb(float value)noexcept{if(!std::isfinite(value)||value<kMinGainDb||value>kMaxGainDb)return false;masterGain_.store(dbToGain(value),std::memory_order_release);return true;}

float AudioEngine::automationValue(RuntimeAutomation& lane,std::uint64_t frame,float fallback)noexcept{
    if(lane.points.empty())return fallback;if(lane.cursor>=lane.points.size()||frame<lane.points[lane.cursor].frame)lane.cursor=0u;
    while(lane.cursor+1u<lane.points.size()&&lane.points[lane.cursor+1u].frame<=frame)++lane.cursor;
    const auto& left=lane.points[lane.cursor];if(frame<=left.frame||lane.cursor+1u>=lane.points.size())return frame<left.frame?fallback:left.value;
    const auto& right=lane.points[lane.cursor+1u];const auto span=right.frame-left.frame;if(span==0u)return right.value;
    const float amount=static_cast<float>(frame-left.frame)/static_cast<float>(span);return left.value+(right.value-left.value)*amount;
}

bool AudioEngine::renderBlock(float* output,std::size_t frames)noexcept{
    if(output==nullptr||frames==0u)return false;
    if(frames>kMaxBlockFrames)return false;
    if(frames>maxBlockFrames_||!prepared_.load(std::memory_order_acquire)){std::fill_n(output,frames*2u,0.0f);return false;}
    if(!playing_.load(std::memory_order_acquire)){std::fill(output,output+frames*2u,0.0f);return true;}
    const std::uint64_t start=positionFrames_.load(std::memory_order_relaxed);
    if(start>std::numeric_limits<std::uint64_t>::max()-frames){std::fill(output,output+frames*2u,0.0f);playing_.store(false,std::memory_order_release);return false;}
    const auto end=start+static_cast<std::uint64_t>(frames);const float master=masterGain_.load(std::memory_order_acquire);
    for(auto& track:tracks_){
        std::fill_n(track.left.data(),frames,0.0f);std::fill_n(track.right.data(),frames,0.0f);
        for (const auto& clip : track.clips) {
            const auto clipEnd = clip.positionFrames + static_cast<std::uint64_t>(clip.lengthFrames);
            const auto from = std::max(start, clip.positionFrames);
            const auto to = std::min(end, clipEnd);
            if (from >= to || clip.takes.empty()) continue;

            const auto relativeFrom = static_cast<std::size_t>(from - clip.positionFrames);
            auto region = std::lower_bound(
                clip.compRegions.begin(), clip.compRegions.end(), relativeFrom,
                [](const CompRegion& value, std::size_t frame) {
                    return value.endFrame <= frame;
                });
            for (auto frame = from; frame < to; ++frame) {
                const auto relativeFrame = static_cast<std::size_t>(frame - clip.positionFrames);
                while (region != clip.compRegions.end() && region->endFrame <= relativeFrame)
                    ++region;

                std::size_t takeIndex = clip.activeTake;
                if (region != clip.compRegions.end() &&
                    region->startFrame <= relativeFrame && relativeFrame < region->endFrame)
                    takeIndex = region->takeIndex;
                if (takeIndex >= clip.takes.size()) continue;

                const auto& take = clip.takes[takeIndex];
                if (!take.source) continue;
                const auto& source = *take.source;
                const auto sourceFrame = take.sourceOffsetFrames + relativeFrame;
                const auto sourceOffset = sourceFrame * source.channels;
                const float left = source.samples[sourceOffset];
                const float right = source.channels == 1u ? left : source.samples[sourceOffset + 1u];
                const auto destination = static_cast<std::size_t>(frame - start);
                track.left[destination] += left;
                track.right[destination] += right;
            }
        }
    }
    std::fill(output,output+frames*2u,0.0f);double sumSquares=0.0;float peak=0.0f;
    for(const auto index:renderOrder_){
        auto& track=tracks_[index];
        if(track.muted||(hasSolo_&&!track.audibleInSolo)){std::fill_n(track.left.data(),frames,0.0f);std::fill_n(track.right.data(),frames,0.0f);trackPeak_[index].store(0.0f,std::memory_order_relaxed);trackRms_[index].store(0.0f,std::memory_order_relaxed);continue;}
        for (const auto& insert : track.inserts) {
            if (!insert->process(track.left.data(), track.right.data(), frames)) {
                std::fill_n(output, frames * 2u, 0.0f);
                playing_.store(false, std::memory_order_release);
                return false;
            }
        }
        for(const auto& send:track.sends)if(send.preFader){auto& target=tracks_[send.targetIndex];for(std::size_t f=0u;f<frames;++f){target.left[f]+=track.left[f]*send.gain;target.right[f]+=track.right[f]*send.gain;}}
        float trackPeak=0.0f;double trackSquares=0.0;
        for(std::size_t f=0u;f<frames;++f){
            const auto timeline=start+static_cast<std::uint64_t>(f);float gain=track.gain,pan=track.pan;
            for(auto& lane:track.automation){
                if(lane.target==AutomationTarget::GainDb)gain=dbToGain(automationValue(lane,timeline,track.gainDb));
                else if(lane.target==AutomationTarget::Pan)pan=automationValue(lane,timeline,track.pan);
            }
            const float leftPan=pan>0.0f?std::cos(pan*static_cast<float>(kPi*0.5)):1.0f;
            const float rightPan=pan<0.0f?std::cos(-pan*static_cast<float>(kPi*0.5)):1.0f;
            track.left[f]*=gain*leftPan;track.right[f]*=gain*rightPan;
            trackPeak=std::max(trackPeak,std::max(std::fabs(track.left[f]),std::fabs(track.right[f])));trackSquares+=static_cast<double>(track.left[f])*track.left[f]+static_cast<double>(track.right[f])*track.right[f];
        }
        trackPeak_[index].store(trackPeak,std::memory_order_relaxed);trackRms_[index].store(static_cast<float>(std::sqrt(trackSquares/(static_cast<double>(frames)*2.0))),std::memory_order_relaxed);
        for(const auto& send:track.sends)if(!send.preFader){auto& target=tracks_[send.targetIndex];for(std::size_t f=0u;f<frames;++f){target.left[f]+=track.left[f]*send.gain;target.right[f]+=track.right[f]*send.gain;}}
        if(track.outputBusIndex!=kNoTrack){auto& target=tracks_[track.outputBusIndex];for(std::size_t f=0u;f<frames;++f){target.left[f]+=track.left[f];target.right[f]+=track.right[f];}}
        else for(std::size_t f=0u;f<frames;++f){output[f*2u]+=track.left[f]*master;output[f*2u+1u]+=track.right[f]*master;}
    }
    if (!masterInserts_.empty()) {
        for (std::size_t frame=0u;frame<frames;++frame) {
            masterLeft_[frame]=output[frame*2u];
            masterRight_[frame]=output[frame*2u+1u];
        }
        for (const auto& insert : masterInserts_) {
            if (!insert->process(masterLeft_.data(),masterRight_.data(),frames)) {
                std::fill_n(output,frames*2u,0.0f);
                playing_.store(false,std::memory_order_release);
                return false;
            }
        }
        for (std::size_t frame=0u;frame<frames;++frame) {
            output[frame*2u]=masterLeft_[frame];
            output[frame*2u+1u]=masterRight_[frame];
        }
    }
    for(std::size_t f=0u;f<frames;++f){float& l=output[f*2u];float& r=output[f*2u+1u];if(!std::isfinite(l))l=0.0f;if(!std::isfinite(r))r=0.0f;const float p=std::max(std::fabs(l),std::fabs(r));peak=std::max(peak,p);sumSquares+=static_cast<double>(l)*l+static_cast<double>(r)*r;}
    masterPeak_.store(peak,std::memory_order_relaxed);masterRms_.store(static_cast<float>(std::sqrt(sumSquares/(static_cast<double>(frames)*2.0))),std::memory_order_relaxed);
    positionFrames_.store(end,std::memory_order_release);return true;
}

bool AudioEngine::beginRecording(TrackId id,std::size_t capacity,std::string* error){
    if(!prepared_.load(std::memory_order_acquire)){setError(error,"audio engine must be prepared before recording");return false;}
    if(recording_.load(std::memory_order_acquire)){setError(error,"a recording is already active");return false;}
    if(capacity==0u||capacity>kMaxAudioFrames){setError(error,"recording capacity must be between 1 and 20 million frames");return false;}
    const auto found=std::find_if(tracks_.begin(),tracks_.end(),[id](const RuntimeTrack& t){return t.id==id;});
    if(found==tracks_.end()||found->kind!=TrackKind::Audio||!found->armed){setError(error,"record destination must be an armed audio track");return false;}
    recordingBuffer_.assign(capacity*2u,0.0f);recordingCapacityFrames_=capacity;recordingTrackId_=id;
    recordingFrames_.store(0u,std::memory_order_release);recordingOverflow_.store(false,std::memory_order_release);recording_.store(true,std::memory_order_release);return true;
}
std::size_t AudioEngine::captureInput(const float* input,std::size_t frames,unsigned channels)noexcept{
    if(!recording_.load(std::memory_order_acquire)||input==nullptr||frames==0u||(channels!=1u&&channels!=2u))return 0u;
    const auto start=recordingFrames_.load(std::memory_order_relaxed);
    if(start>=recordingCapacityFrames_){recordingOverflow_.store(true,std::memory_order_relaxed);recording_.store(false,std::memory_order_release);return 0u;}
    const auto count=std::min(frames,recordingCapacityFrames_-start);
    for(std::size_t f=0u;f<count;++f){const float l=input[f*channels],r=channels==1u?l:input[f*channels+1u];recordingBuffer_[(start+f)*2u]=std::isfinite(l)?l:0.0f;recordingBuffer_[(start+f)*2u+1u]=std::isfinite(r)?r:0.0f;}
    recordingFrames_.store(start+count,std::memory_order_release);
    if(count<frames){recordingOverflow_.store(true,std::memory_order_relaxed);recording_.store(false,std::memory_order_release);}return count;
}
std::optional<RecordingResult> AudioEngine::finishRecording(std::string id,std::string name,std::string* error){
    recording_.store(false,std::memory_order_release);const auto frames=recordingFrames_.load(std::memory_order_acquire);
    if(frames==0u||sampleRate_==0u){setError(error,"recording contains no captured frames");return std::nullopt;}
    if(!validIdentifier(id)||name.empty()||name.size()>128u){setError(error,"recording take requires a valid ID and name");return std::nullopt;}
    auto asset=std::make_shared<AudioAsset>();asset->id=id;asset->sampleRate=sampleRate_;asset->channels=2u;
    asset->samples.assign(recordingBuffer_.begin(),recordingBuffer_.begin()+static_cast<std::ptrdiff_t>(frames*2u));
    RecordingResult result;result.trackId=recordingTrackId_;result.take.id=std::move(id);result.take.name=std::move(name);result.take.source=std::move(asset);result.take.lengthFrames=frames;
    recordingBuffer_.clear();recordingCapacityFrames_=0u;recordingTrackId_=0u;recordingFrames_.store(0u,std::memory_order_release);return result;
}
void AudioEngine::cancelRecording()noexcept{recording_.store(false,std::memory_order_release);recordingBuffer_.clear();recordingCapacityFrames_=0u;recordingTrackId_=0u;recordingFrames_.store(0u,std::memory_order_release);recordingOverflow_.store(false,std::memory_order_release);}
std::size_t AudioEngine::recordedFrames()const noexcept{return recordingFrames_.load(std::memory_order_acquire);}
bool AudioEngine::recordingOverflowed()const noexcept{return recordingOverflow_.load(std::memory_order_acquire);}
Meter AudioEngine::masterMeter()const noexcept{return {masterPeak_.load(std::memory_order_relaxed),masterRms_.load(std::memory_order_relaxed)};}
Meter AudioEngine::trackMeter(TrackId id)const noexcept{for(std::size_t i=0u;i<tracks_.size();++i)if(tracks_[i].id==id)return {trackPeak_[i].load(std::memory_order_relaxed),trackRms_[i].load(std::memory_order_relaxed)};return {};}
std::size_t AudioEngine::trackInsertLatencyFrames(TrackId id)const noexcept{for(const auto& track:tracks_)if(track.id==id)return track.insertLatencyFrames;return 0u;}
std::size_t AudioEngine::trackInsertTailFrames(TrackId id)const noexcept{for(const auto& track:tracks_)if(track.id==id)return track.insertTailFrames;return 0u;}
std::size_t AudioEngine::masterInsertLatencyFrames()const noexcept{return masterInsertLatencyFrames_;}
std::size_t AudioEngine::masterInsertTailFrames()const noexcept{return masterInsertTailFrames_;}
void AudioEngine::clearMeters()noexcept{masterPeak_.store(0.0f,std::memory_order_relaxed);masterRms_.store(0.0f,std::memory_order_relaxed);for(auto& meter:trackPeak_)meter.store(0.0f,std::memory_order_relaxed);for(auto& meter:trackRms_)meter.store(0.0f,std::memory_order_relaxed);}
} // namespace ventu::daw
