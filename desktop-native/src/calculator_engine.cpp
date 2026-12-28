#include "calculator_engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace dak::calculator {
namespace {

constexpr double kPi = 3.141592653589793238462643383279502884;
constexpr double kTau = 2.0 * kPi;
constexpr double kEpsilon = 1.0e-14;
constexpr std::size_t kMaximumExpressionLength = 1024;
constexpr unsigned int kMaximumNesting = 48;

class ParseError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Parser final {
public:
    Parser(std::string_view source, AngleUnit angleUnit, double previousAnswer)
        : source_(source), angleUnit_(angleUnit), previousAnswer_(previousAnswer)
    {
    }

    double parse()
    {
        if (source_.empty()) {
            fail("Enter an expression.");
        }
        if (source_.size() > kMaximumExpressionLength) {
            fail("Expression is too long (maximum 1024 characters).");
        }
        if (!std::isfinite(previousAnswer_)) {
            fail("Previous answer is not finite.");
        }

        const double value = parseExpression();
        skipWhitespace();
        if (!atEnd()) {
            fail("Unexpected character.");
        }
        return checked(value);
    }

private:
    std::string_view source_;
    AngleUnit angleUnit_;
    double previousAnswer_;
    std::size_t position_ = 0;
    unsigned int nesting_ = 0;

    [[noreturn]] void fail(const char *message) const
    {
        throw ParseError(std::string(message) + " At character " + std::to_string(position_ + 1) + ".");
    }

    [[noreturn]] void fail(const std::string &message) const
    {
        throw ParseError(message + " At character " + std::to_string(position_ + 1) + ".");
    }

    bool atEnd() const noexcept
    {
        return position_ >= source_.size();
    }

    void skipWhitespace() noexcept
    {
        while (!atEnd() && std::isspace(static_cast<unsigned char>(source_[position_])) != 0) {
            ++position_;
        }
    }

    bool consume(char token) noexcept
    {
        skipWhitespace();
        if (atEnd() || source_[position_] != token) {
            return false;
        }
        ++position_;
        return true;
    }

    void expect(char token, const char *message)
    {
        if (!consume(token)) {
            fail(message);
        }
    }

    void enterNesting()
    {
        if (nesting_ >= kMaximumNesting) {
            fail("Expression nesting limit exceeded.");
        }
        ++nesting_;
    }

    double checked(double value) const
    {
        if (!std::isfinite(value)) {
            fail("The result is outside the finite numeric range.");
        }
        return value;
    }

    double parseExpression()
    {
        double value = parseTerm();
        for (;;) {
            if (consume('+')) {
                value = checked(value + parseTerm());
            } else if (consume('-')) {
                value = checked(value - parseTerm());
            } else {
                return value;
            }
        }
    }

    double parseTerm()
    {
        double value = parseUnary();
        for (;;) {
            if (consume('*')) {
                value = checked(value * parseUnary());
            } else if (consume('/')) {
                const double divisor = parseUnary();
                if (divisor == 0.0) {
                    fail("Division by zero.");
                }
                value = checked(value / divisor);
            } else {
                skipWhitespace();
                if (atEnd()) return value;
                const unsigned char next = static_cast<unsigned char>(source_[position_]);
                if (source_[position_] != '(' && std::isalpha(next) == 0 && next != '_') {
                    return value;
                }
                value = checked(value * parseUnary());
            }
        }
    }

    double parseUnary()
    {
        if (consume('+')) {
            return parseUnary();
        }
        if (consume('-')) {
            return checked(-parseUnary());
        }
        return parsePower();
    }

    double parsePower()
    {
        const double base = parsePostfix();
        if (consume('^')) {
            return checked(std::pow(base, parseUnary()));
        }
        return base;
    }

    double parsePostfix()
    {
        double value = parsePrimary();
        for (;;) {
            if (consume('%')) {
                value = checked(value / 100.0);
            } else if (consume('!')) {
                if (value < 0.0 || value > 170.0 || std::floor(value) != value) {
                    fail("Factorial requires a whole number from 0 to 170.");
                }
                double factorial = 1.0;
                for (unsigned int index = 2; index <= static_cast<unsigned int>(value); ++index) {
                    factorial *= static_cast<double>(index);
                }
                value = checked(factorial);
            } else {
                return value;
            }
        }
    }

    double parseNumber()
    {
        skipWhitespace();
        const std::size_t start = position_;
        bool hasDigits = false;

        while (!atEnd() && std::isdigit(static_cast<unsigned char>(source_[position_])) != 0) {
            hasDigits = true;
            ++position_;
        }
        if (!atEnd() && source_[position_] == '.') {
            ++position_;
            while (!atEnd() && std::isdigit(static_cast<unsigned char>(source_[position_])) != 0) {
                hasDigits = true;
                ++position_;
            }
        }
        if (!hasDigits) {
            fail("Invalid number.");
        }
        if (!atEnd() && (source_[position_] == 'e' || source_[position_] == 'E')) {
            const std::size_t exponentStart = position_++;
            if (!atEnd() && (source_[position_] == '+' || source_[position_] == '-')) {
                ++position_;
            }
            const std::size_t digitsStart = position_;
            while (!atEnd() && std::isdigit(static_cast<unsigned char>(source_[position_])) != 0) {
                ++position_;
            }
            if (digitsStart == position_) {
                position_ = exponentStart;
                fail("Invalid scientific exponent.");
            }
        }

        const std::string token(source_.substr(start, position_ - start));
        char *end = nullptr;
        const double value = std::strtod(token.c_str(), &end);
        if (end == nullptr || *end != '\0') {
            fail("Invalid number.");
        }
        return checked(value);
    }

    std::string parseIdentifier()
    {
        skipWhitespace();
        const std::size_t start = position_;
        while (!atEnd()) {
            const unsigned char character = static_cast<unsigned char>(source_[position_]);
            if (std::isalpha(character) == 0 && character != '_') {
                break;
            }
            ++position_;
        }
        std::string name(source_.substr(start, position_ - start));
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return name;
    }

    double parsePrimary()
    {
        skipWhitespace();
        if (consume('(')) {
            enterNesting();
            const double value = parseExpression();
            expect(')', "Expected a closing parenthesis.");
            --nesting_;
            return value;
        }

        if (!atEnd()) {
            const unsigned char character = static_cast<unsigned char>(source_[position_]);
            if (std::isdigit(character) != 0 || source_[position_] == '.') {
                return parseNumber();
            }
        }

        const std::string name = parseIdentifier();
        if (name.empty()) {
            fail("Expected a number, constant or function.");
        }

        if (name == "pi") return kPi;
        if (name == "tau") return kTau;
        if (name == "e") return std::exp(1.0);
        if (name == "phi") return (1.0 + std::sqrt(5.0)) / 2.0;
        if (name == "ans") return previousAnswer_;

        expect('(', "Unknown constant or missing function argument list.");
        enterNesting();
        std::vector<double> arguments;
        skipWhitespace();
        if (!consume(')')) {
            for (;;) {
                arguments.push_back(parseExpression());
                if (consume(')')) break;
                expect(',', "Expected a comma between function arguments.");
                if (arguments.size() >= 8) {
                    fail("A function may have at most eight arguments.");
                }
            }
        }
        --nesting_;
        return applyFunction(name, arguments);
    }

    double angleInput(double value) const
    {
        return angleUnit_ == AngleUnit::Degrees ? value * (kPi / 180.0) : value;
    }

    double angleOutput(double value) const
    {
        return angleUnit_ == AngleUnit::Degrees ? value * (180.0 / kPi) : value;
    }

    double applyFunction(const std::string &name, const std::vector<double> &arguments)
    {
        const auto require = [this, &arguments, &name](std::size_t count) {
            if (arguments.size() != count) {
                fail(name + " expects " + std::to_string(count) + " argument(s).");
            }
        };
        const auto unary = [&require, &arguments](auto operation) {
            require(1);
            return operation(arguments[0]);
        };

        double value = 0.0;
        if (name == "sin") value = unary([this](double x) { return std::sin(angleInput(x)); });
        else if (name == "cos") value = unary([this](double x) { return std::cos(angleInput(x)); });
        else if (name == "tan") {
            value = unary([this](double x) {
                const double radians = angleInput(x);
                if (std::abs(std::cos(radians)) < kEpsilon) {
                    throw ParseError("Tangent is undefined at this angle.");
                }
                return std::tan(radians);
            });
        } else if (name == "asin") value = unary([this](double x) { return angleOutput(std::asin(x)); });
        else if (name == "acos") value = unary([this](double x) { return angleOutput(std::acos(x)); });
        else if (name == "atan") value = unary([this](double x) { return angleOutput(std::atan(x)); });
        else if (name == "sinh") value = unary([](double x) { return std::sinh(x); });
        else if (name == "cosh") value = unary([](double x) { return std::cosh(x); });
        else if (name == "tanh") value = unary([](double x) { return std::tanh(x); });
        else if (name == "sqrt") value = unary([](double x) {
            if (x < 0.0) throw ParseError("Square root requires a non-negative value.");
            return std::sqrt(x);
        });
        else if (name == "cbrt") value = unary([](double x) { return std::cbrt(x); });
        else if (name == "ln") value = unary([](double x) {
            if (x <= 0.0) throw ParseError("Natural logarithm requires a positive value.");
            return std::log(x);
        });
        else if (name == "log" || name == "log10") value = unary([](double x) {
            if (x <= 0.0) throw ParseError("Base-10 logarithm requires a positive value.");
            return std::log10(x);
        });
        else if (name == "log2") value = unary([](double x) {
            if (x <= 0.0) throw ParseError("Base-2 logarithm requires a positive value.");
            return std::log2(x);
        });
        else if (name == "exp") value = unary([](double x) { return std::exp(x); });
        else if (name == "abs") value = unary([](double x) { return std::abs(x); });
        else if (name == "floor") value = unary([](double x) { return std::floor(x); });
        else if (name == "ceil") value = unary([](double x) { return std::ceil(x); });
        else if (name == "round") value = unary([](double x) { return std::round(x); });
        else if (name == "trunc") value = unary([](double x) { return std::trunc(x); });
        else if (name == "sign") value = unary([](double x) { return (x > 0.0) - (x < 0.0); });
        else if (name == "rad") value = unary([](double x) { return x * (kPi / 180.0); });
        else if (name == "deg") value = unary([](double x) { return x * (180.0 / kPi); });
        else if (name == "min" || name == "max") {
            if (arguments.empty()) fail(name + " requires at least one argument.");
            value = arguments.front();
            for (double argument : arguments) {
                value = name == "min" ? std::min(value, argument) : std::max(value, argument);
            }
        } else if (name == "pow" || name == "mod") {
            require(2);
            if (name == "mod" && arguments[1] == 0.0) fail("mod() divisor must not be zero.");
            value = name == "pow"
                ? std::pow(arguments[0], arguments[1])
                : std::fmod(arguments[0], arguments[1]);
        } else if (name == "root") {
            require(2);
            const double degree = arguments[1];
            if (degree == 0.0) fail("root() degree must not be zero.");
            if (arguments[0] < 0.0 && std::floor(degree) == degree
                && std::fmod(std::abs(degree), 2.0) == 1.0) {
                value = -std::pow(-arguments[0], 1.0 / degree);
            } else {
                value = std::pow(arguments[0], 1.0 / degree);
            }
        } else {
            fail("Unknown function: " + name + ".");
        }
        return checked(value);
    }
};

} // namespace

EvaluationResult ExpressionEngine::evaluate(
    std::string_view expression,
    AngleUnit angleUnit,
    double previousAnswer)
{
    try {
        Parser parser(expression, angleUnit, previousAnswer);
        return {true, parser.parse(), {}};
    } catch (const std::exception &error) {
        return {false, 0.0, error.what()};
    }
}

} // namespace dak::calculator
