#pragma once

#include <string>
#include <string_view>

namespace dak::calculator {

enum class AngleUnit {
    Radians,
    Degrees
};

struct EvaluationResult {
    bool success = false;
    double value = 0.0;
    std::string error;
};

class ExpressionEngine final {
public:
    static EvaluationResult evaluate(
        std::string_view expression,
        AngleUnit angleUnit = AngleUnit::Radians,
        double previousAnswer = 0.0);
};

} // namespace dak::calculator
