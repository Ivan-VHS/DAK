#include "noi/studio_core.hpp"

#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    using namespace noi::native;
    const auto regular = format_timecode(1.0, {25, 1});
    const auto drop = format_timecode(60.06, {30'000, 1'001}, true);
    if (regular != "00:00:01:00" || drop != "00:01:00;02") {
        std::cerr << "timecode mismatch: " << regular << " / " << drop << '\n';
        return 1;
    }

    const std::array<Keyframe, 2> keys{{{0, 0.0, Interpolation::Linear}, {10, 10.0, Interpolation::Linear}}};
    if (std::abs(evaluate_keyframes(keys, 5) - 5.0) > 1e-9) {
        std::cerr << "keyframe interpolation mismatch\n";
        return 1;
    }

    const std::array<Rgb8, 4> pixels{{{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 255}}};
    const auto scopes = analyze_rgb_samples(pixels, 16, 8, 8);
    if (scopes.sample_count != 4 || scopes.vectorscope_density.size() != 64) {
        std::cerr << "scope analysis mismatch\n";
        return 1;
    }
    std::cout << "Noi C++20 core OK | " << regular << " | " << drop
              << " | samples=" << scopes.sample_count << '\n';
    return 0;
}
