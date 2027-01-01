#include "trill_drill_will.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace ventu::trill_drill_will {
namespace {

constexpr std::uint32_t kTicksPerQuarter = 960u;
constexpr std::uint32_t kTicksPerBar = kTicksPerQuarter * 4u;
constexpr int kMinBpm = 60;
constexpr int kMaxBpm = 180;
constexpr int kMinBars = 1;
constexpr int kMaxBars = 64;
constexpr int kMinSwing = 50;
constexpr int kMaxSwing = 68;

class StableRandom {
public:
    explicit StableRandom(std::uint32_t seed) noexcept
        : state_(seed == 0u ? 0x9E3779B9u : seed) {}

    std::uint32_t next() noexcept
    {
        state_ ^= state_ << 13u;
        state_ ^= state_ >> 17u;
        state_ ^= state_ << 5u;
        return state_;
    }

    int between(int minimum, int maximum) noexcept
    {
        return minimum + static_cast<int>(next() %
            static_cast<std::uint32_t>(maximum - minimum + 1));
    }

    bool chance(int percent) noexcept
    {
        return static_cast<int>(next() % 100u) < percent;
    }

private:
    std::uint32_t state_;
};

struct SectionRecipe {
    const char* name;
    int bars;
    double density;
    double tension;
};

std::vector<SectionRecipe> makeSectionRecipes(int bars)
{
    if (bars == 1) {
        return {{"Theme", 1, 0.78, 0.58}};
    }

    const int introBars = bars >= 4 ? std::max(1, bars / 8) : 0;
    const int outroBars = bars >= 4 ? std::max(1, bars / 8) : 0;
    const int breakdownBars = bars >= 8 ? std::max(1, bars / 8) : 0;
    const int remaining = bars - introBars - outroBars - breakdownBars;
    const int themeBars = (remaining + 1) / 2;
    const int variationBars = remaining - themeBars;

    std::vector<SectionRecipe> recipes;
    if (introBars > 0) recipes.push_back({"Intro", introBars, 0.42, 0.24});
    if (themeBars > 0) recipes.push_back({"Theme", themeBars, 0.74, 0.58});
    if (variationBars > 0) recipes.push_back({"Variation", variationBars, 0.94, 0.82});
    if (breakdownBars > 0) recipes.push_back({"Breakdown", breakdownBars, 0.34, 0.30});
    if (outroBars > 0) recipes.push_back({"Outro", outroBars, 0.40, 0.18});
    return recipes;
}

int densityChance(double density, int baseChance)
{
    return std::clamp(static_cast<int>(std::lround(density * baseChance)), 1, 99);
}

void addEvent(
    Plan& plan,
    std::set<std::tuple<std::uint32_t, Role, std::string>>& seen,
    std::uint32_t tick,
    Role role,
    int velocity,
    std::string articulation)
{
    if (tick >= plan.totalTicks) return;
    const auto key = std::make_tuple(tick, role, articulation);
    if (!seen.insert(key).second) return;
    plan.events.push_back(Event{
        tick,
        role,
        static_cast<std::uint8_t>(std::clamp(velocity, 1, 127)),
        std::move(articulation),
    });
}

void addBarEvents(
    Plan& plan,
    StableRandom& random,
    std::set<std::tuple<std::uint32_t, Role, std::string>>& seen,
    std::uint32_t barStart,
    double density)
{
    const bool trill = plan.mode == Mode::Trill || plan.mode == Mode::Hybrid;
    const bool drill = plan.mode == Mode::Drill || plan.mode == Mode::Hybrid;
    const int swingOffset = (plan.swingPercent - kMinSwing) * 6;

    addEvent(plan, seen, barStart, Role::Kick, random.between(104, 120), "anchor");
    if (trill && random.chance(densityChance(density, 58))) {
        addEvent(plan, seen, barStart + 1440u, Role::Kick,
                 random.between(88, 112), "pocket");
    }
    if (drill) {
        constexpr std::array<std::uint32_t, 3> drillKicks{720u, 1680u, 2640u};
        for (const auto offset : drillKicks) {
            if (random.chance(densityChance(density, 56))) {
                addEvent(plan, seen, barStart + offset, Role::Kick,
                         random.between(84, 112), "syncopated");
            }
        }
    }

    if (plan.mode == Mode::Drill) {
        addEvent(plan, seen, barStart + 1920u, Role::Snare,
                 random.between(96, 116), "half-time");
    } else {
        addEvent(plan, seen, barStart + 960u, Role::Snare,
                 random.between(90, 112), "backbeat");
        addEvent(plan, seen, barStart + 2880u, Role::Snare,
                 random.between(86, 108), "backbeat");
        if (plan.mode == Mode::Hybrid && random.chance(38)) {
            addEvent(plan, seen, barStart + 1920u, Role::Snare,
                     random.between(88, 108), "half-time-accent");
        }
    }

    const int hatChance = densityChance(density, plan.mode == Mode::Trill ? 78 : 68);
    for (int step = 0; step < 16; ++step) {
        if (!random.chance(hatChance)) continue;
        const auto offset = static_cast<std::uint32_t>(step * 240 +
            ((step % 2 == 1) ? swingOffset : 0));
        addEvent(plan, seen, barStart + offset, Role::Hat,
                 random.between(54, 94), "sixteenth");
    }

    if (trill) {
        for (int beat = 0; beat < 4; ++beat) {
            if (!random.chance(densityChance(density, 62))) continue;
            const auto runStart = barStart + static_cast<std::uint32_t>(beat * 960 + 480);
            for (std::uint32_t note = 0; note < 3u; ++note) {
                addEvent(plan, seen, runStart + note * 160u, Role::Melody,
                         random.between(62, 94), "triplet-ornament");
            }
        }
    }

    if (drill) {
        constexpr std::array<std::uint32_t, 4> bassPoints{0u, 1440u, 2400u, 3360u};
        for (std::size_t index = 0; index < bassPoints.size(); ++index) {
            if (!random.chance(densityChance(density, index == 0u ? 94 : 56))) continue;
            addEvent(plan, seen, barStart + bassPoints[index], Role::Bass,
                     random.between(84, 112), index == 0u ? "root" : "glide-marker");
        }
    } else {
        addEvent(plan, seen, barStart + 1920u, Role::Bass,
                 random.between(72, 98), "sustain-anchor");
    }

    if (random.chance(densityChance(density, 34))) {
        addEvent(plan, seen, barStart + 3360u, Role::Accent,
                 random.between(70, 102), "turnaround");
    }
}

} // namespace

std::string validateRequest(const Request& request)
{
    if (request.bpm < kMinBpm || request.bpm > kMaxBpm)
        return "BPM must be between 60 and 180.";
    if (request.bars < kMinBars || request.bars > kMaxBars)
        return "Bars must be between 1 and 64.";
    if (request.swingPercent < kMinSwing || request.swingPercent > kMaxSwing)
        return "Swing must be between 50 and 68 percent.";
    switch (request.mode) {
    case Mode::Trill:
    case Mode::Drill:
    case Mode::Hybrid:
        break;
    default:
        return "Unknown Trill Drill Will mode.";
    }
    return {};
}

Plan buildPlan(const Request& request)
{
    const auto error = validateRequest(request);
    if (!error.empty()) throw std::invalid_argument(error);

    Plan plan;
    plan.mode = request.mode;
    plan.bpm = request.bpm;
    plan.bars = request.bars;
    plan.swingPercent = request.swingPercent;
    plan.seed = request.seed;
    plan.totalTicks = static_cast<std::uint32_t>(request.bars) * kTicksPerBar;

    StableRandom random(request.seed);
    std::set<std::tuple<std::uint32_t, Role, std::string>> seen;
    std::uint32_t cursor = 0u;

    for (const auto& recipe : makeSectionRecipes(request.bars)) {
        const auto sectionStart = cursor;
        const auto sectionEnd = sectionStart +
            static_cast<std::uint32_t>(recipe.bars) * kTicksPerBar;
        plan.sections.push_back(Section{
            recipe.name, sectionStart, sectionEnd, recipe.density, recipe.tension
        });
        for (int localBar = 0; localBar < recipe.bars; ++localBar) {
            addBarEvents(plan, random, seen,
                         sectionStart + static_cast<std::uint32_t>(localBar) * kTicksPerBar,
                         recipe.density);
        }
        cursor = sectionEnd;
    }

    std::sort(plan.events.begin(), plan.events.end(),
        [](const Event& left, const Event& right) {
            if (left.tick != right.tick) return left.tick < right.tick;
            if (left.role != right.role) return left.role < right.role;
            return left.articulation < right.articulation;
        });
    return plan;
}

const char* modeName(Mode mode) noexcept
{
    switch (mode) {
    case Mode::Trill: return "Trill";
    case Mode::Drill: return "Drill";
    case Mode::Hybrid: return "Hybrid";
    }
    return "Unknown";
}

const char* roleName(Role role) noexcept
{
    switch (role) {
    case Role::Kick: return "kick";
    case Role::Snare: return "snare";
    case Role::Hat: return "hat";
    case Role::Bass: return "bass";
    case Role::Melody: return "melody";
    case Role::Accent: return "accent";
    }
    return "unknown";
}

} // namespace ventu::trill_drill_will
