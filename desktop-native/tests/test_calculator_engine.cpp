#include "calculator_engine.hpp"

#include <cmath>
#include <iostream>
#include <string_view>

namespace {

bool near(double actual, double expected, double tolerance = 1.0e-10)
{
    return std::abs(actual - expected) <= tolerance;
}

int check(std::string_view expression, double expected,
          dak::calculator::AngleUnit angleUnit = dak::calculator::AngleUnit::Radians,
          double previousAnswer = 0.0)
{
    const auto result = dak::calculator::ExpressionEngine::evaluate(
        expression, angleUnit, previousAnswer);
    if (!result.success || !near(result.value, expected)) {
        std::cerr << "FAIL: " << expression << " expected " << expected
                  << ", got " << (result.success ? std::to_string(result.value) : result.error) << '\n';
        return 1;
    }
    return 0;
}

int rejects(std::string_view expression)
{
    const auto result = dak::calculator::ExpressionEngine::evaluate(expression);
    if (result.success || result.error.empty()) {
        std::cerr << "FAIL: expression should have been rejected: " << expression << '\n';
        return 1;
    }
    return 0;
}

} // namespace

int main()
{
    int failures = 0;
    using dak::calculator::AngleUnit;

    failures += check("2+3*4", 14.0);
    failures += check("(2+3)*4", 20.0);
    failures += check("2^3^2", 512.0);
    failures += check("-2^2", -4.0);
    failures += check("2^-2", 0.25);
    failures += check("sqrt(81)+cbrt(27)", 12.0);
    failures += check("sin(30)", 0.5, AngleUnit::Degrees);
    failures += check("asin(0.5)", 30.0, AngleUnit::Degrees);
    failures += check("cos(pi)", -1.0);
    failures += check("2pi", 2.0 * 3.14159265358979323846); // Adjacent constants are multiplied implicitly.
    failures += check("2(3+4)", 14.0);
    failures += check("2sin(30)", 1.0, AngleUnit::Degrees);
    failures += check("5!", 120.0);
    failures += check("12.5%", 0.125);
    failures += check("mod(17,5)", 2.0);
    failures += check("root(-27,3)", -3.0);
    failures += check("ans*2", 18.0, AngleUnit::Radians, 9.0);
    failures += check("min(4,2,7)+max(4,2,7)", 9.0);
    failures += rejects("1/0");
    failures += rejects("sqrt(-1)");
    failures += rejects("unknown(2)");
    failures += rejects("2+");
    failures += rejects("171!");
    failures += rejects("1e999");

    if (failures != 0) {
        std::cerr << failures << " calculator test(s) failed.\n";
        return 1;
    }

    std::cout << "Engineering calculator engine passed.\n";
    return 0;
}
