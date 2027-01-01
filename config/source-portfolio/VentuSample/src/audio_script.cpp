#include "audio_script.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <new>
#include <string_view>
#include <system_error>
#include <utility>

namespace ventu {
namespace {

enum class TokenKind {
    Identifier,
    String,
    Number,
    LeftBrace,
    RightBrace,
    Equal,
    Semicolon,
    End
};

struct Token {
    TokenKind kind{TokenKind::End};
    std::string text;
    std::size_t offset{0u};
    std::size_t line{1u};
    std::size_t column{1u};
};

void setDiagnostic(AudioScriptDiagnostic& diagnostic,
                   std::string code,
                   std::string message,
                   std::size_t offset,
                   std::size_t line,
                   std::size_t column) {
    diagnostic.code = std::move(code);
    diagnostic.message = std::move(message);
    diagnostic.offset = offset;
    diagnostic.line = line;
    diagnostic.column = column;
}

bool isUtf8(std::string_view value) noexcept {
    std::size_t index = 0u;
    while (index < value.size()) {
        const auto lead = static_cast<unsigned char>(value[index]);
        std::size_t width = 0u;
        if (lead <= 0x7Fu) {
            width = 1u;
        } else if (lead >= 0xC2u && lead <= 0xDFu) {
            width = 2u;
        } else if (lead >= 0xE0u && lead <= 0xEFu) {
            width = 3u;
        } else if (lead >= 0xF0u && lead <= 0xF4u) {
            width = 4u;
        } else {
            return false;
        }
        if (width > value.size() - index) {
            return false;
        }
        for (std::size_t offset = 1u; offset < width; ++offset) {
            const auto next = static_cast<unsigned char>(value[index + offset]);
            if ((next & 0xC0u) != 0x80u) {
                return false;
            }
            if (offset == 1u) {
                if (lead == 0xE0u && next < 0xA0u) return false;
                if (lead == 0xEDu && next > 0x9Fu) return false;
                if (lead == 0xF0u && next < 0x90u) return false;
                if (lead == 0xF4u && next > 0x8Fu) return false;
            }
        }
        index += width;
    }
    return true;
}

bool isAsciiLetter(char value) noexcept {
    return (value >= 'a' && value <= 'z') ||
           (value >= 'A' && value <= 'Z');
}

bool isIdentifierStart(char value) noexcept {
    return isAsciiLetter(value) || value == '_';
}

bool isIdentifierContinue(char value) noexcept {
    return isIdentifierStart(value) || (value >= '0' && value <= '9');
}

class Lexer final {
public:
    Lexer(std::string_view source, AudioScriptDiagnostic& diagnostic)
        : source_(source), diagnostic_(diagnostic) {}

    bool scan(std::vector<Token>& output) {
        while (!atEnd()) {
            const char value = peek();
            if (value == ' ' || value == '\t' || value == '\r' || value == '\n') {
                advance();
            } else if (value == '#') {
                skipComment();
            } else if (value == '"') {
                if (!scanString(output)) return false;
            } else if (isIdentifierStart(value)) {
                scanIdentifier(output);
            } else if (value >= '0' && value <= '9') {
                scanNumber(output);
            } else if (value == '-' && peek(1u) >= '0' && peek(1u) <= '9') {
                scanNumber(output, true);
            } else if (value == '{') {
                addToken(output, TokenKind::LeftBrace, "{");
                advance();
            } else if (value == '}') {
                addToken(output, TokenKind::RightBrace, "}");
                advance();
            } else if (value == '=') {
                addToken(output, TokenKind::Equal, "=");
                advance();
            } else if (value == ';') {
                addToken(output, TokenKind::Semicolon, ";");
                advance();
            } else {
                return fail("VAS-LEX-0001", "unexpected character in audio script");
            }
            if (diagnostic_.code.size() != 0u) return false;
        }
        return addToken(output, TokenKind::End, {});
    }

private:
    bool atEnd() const noexcept { return index_ >= source_.size(); }

    char peek(std::size_t lookahead = 0u) const noexcept {
        const std::size_t position = index_ + lookahead;
        return position < source_.size() ? source_[position] : '\0';
    }

    char advance() noexcept {
        const char value = source_[index_++];
        if (value == '\n') {
            ++line_;
            column_ = 1u;
        } else if (value == '\r') {
            if (peek() == '\n') {
                ++column_;
            } else {
                ++line_;
                column_ = 1u;
            }
        } else {
            ++column_;
        }
        return value;
    }

    bool fail(std::string code, std::string message) {
        setDiagnostic(diagnostic_, std::move(code), std::move(message),
                      index_, line_, column_);
        return false;
    }

    bool addToken(std::vector<Token>& output, TokenKind kind,
                  std::string text) {
        const std::size_t limit = kind == TokenKind::End
            ? kAudioScriptMaxTokens
            : kAudioScriptMaxTokens - 1u;
        if (output.size() >= limit) {
            return fail("VAS-LEX-0002", "audio script exceeds the 4096-token limit");
        }
        output.push_back(Token{kind, std::move(text), index_, line_, column_});
        return true;
    }

    void skipComment() noexcept {
        while (!atEnd() && peek() != '\n' && peek() != '\r') advance();
    }

    bool scanString(std::vector<Token>& output) {
        const std::size_t start = index_;
        const std::size_t startLine = line_;
        const std::size_t startColumn = column_;
        advance();
        std::string value;
        while (!atEnd() && peek() != '"') {
            char current = advance();
            if (current == '\n' || current == '\r') {
                setDiagnostic(diagnostic_, "VAS-LEX-0003",
                              "string literal cannot contain a raw line break",
                              start, startLine, startColumn);
                return false;
            }
            if (current == '\\') {
                if (atEnd()) {
                    setDiagnostic(diagnostic_, "VAS-LEX-0004",
                                  "unfinished escape sequence",
                                  start, startLine, startColumn);
                    return false;
                }
                const char escaped = advance();
                switch (escaped) {
                case '"': value.push_back('"'); break;
                case '\\': value.push_back('\\'); break;
                case 'n': value.push_back('\n'); break;
                case 'r': value.push_back('\r'); break;
                case 't': value.push_back('\t'); break;
                default:
                    setDiagnostic(diagnostic_, "VAS-LEX-0005",
                                  "unsupported string escape",
                                  index_ - 1u, line_, column_ - 1u);
                    return false;
                }
            } else {
                value.push_back(current);
            }
        }
        if (atEnd()) {
            setDiagnostic(diagnostic_, "VAS-LEX-0006",
                          "unterminated string literal", start, startLine, startColumn);
            return false;
        }
        advance();
        if (!addToken(output, TokenKind::String, std::move(value))) return false;
        Token& token = output.back();
        token.offset = start;
        token.line = startLine;
        token.column = startColumn;
        return true;
    }

    void scanIdentifier(std::vector<Token>& output) {
        const std::size_t start = index_;
        const std::size_t startLine = line_;
        const std::size_t startColumn = column_;
        while (!atEnd() && isIdentifierContinue(peek())) advance();
        if (!addToken(output, TokenKind::Identifier,
                      std::string(source_.substr(start, index_ - start)))) return;
        Token& token = output.back();
        token.offset = start;
        token.line = startLine;
        token.column = startColumn;
    }

    void scanNumber(std::vector<Token>& output, bool negative = false) {
        const std::size_t start = index_;
        const std::size_t startLine = line_;
        const std::size_t startColumn = column_;
        if (negative) advance();
        while (!atEnd() && peek() >= '0' && peek() <= '9') advance();
        if (!atEnd() && peek() == '.' &&
            peek(1u) >= '0' && peek(1u) <= '9') {
            advance();
            while (!atEnd() && peek() >= '0' && peek() <= '9') advance();
        }
        if (!addToken(output, TokenKind::Number,
                      std::string(source_.substr(start, index_ - start)))) return;
        Token& token = output.back();
        token.offset = start;
        token.line = startLine;
        token.column = startColumn;
    }

    std::string_view source_;
    AudioScriptDiagnostic& diagnostic_;
    std::size_t index_{0u};
    std::size_t line_{1u};
    std::size_t column_{1u};
};

enum class Parameter {
    Amount,
    Tone,
    Rate,
    Mix
};

class Parser final {
public:
    Parser(const std::vector<Token>& tokens,
           AudioScriptDiagnostic& diagnostic)
        : tokens_(tokens), diagnostic_(diagnostic) {}

    bool parse(AudioScriptProgram& output) {
        if (!consumeKeyword("audio", "expected 'audio' at the start of the document")) {
            return false;
        }
        const Token* name = consume(TokenKind::String, "expected a quoted audio-script name");
        if (name == nullptr) return false;
        if (name->text.empty() || name->text.size() > 96u) {
            return failAt(*name, "VAS-SEM-0001",
                          "audio-script name must contain 1 to 96 UTF-8 bytes");
        }

        AudioScriptProgram candidate;
        candidate.name = name->text;
        if (!consume(TokenKind::LeftBrace, "expected '{' after audio-script name") ||
            !consumeKeyword("chain", "expected 'chain' block") ||
            !consume(TokenKind::LeftBrace, "expected '{' after 'chain'")) {
            return false;
        }

        while (!check(TokenKind::RightBrace) && !check(TokenKind::End)) {
            if (candidate.workstationChain.size() >= kAudioScriptMaxSteps) {
                return failCurrent("VAS-SEM-0002",
                                   "audio script exceeds the 512-step unified DSP-chain limit");
            }
            if (!parsePlugin(candidate)) return false;
        }

        if (candidate.workstationChain.empty()) {
            return failCurrent("VAS-SEM-0003",
                               "audio script must declare at least one plugin step");
        }
        if (!consume(TokenKind::RightBrace, "expected '}' after DSP chain") ||
            !consume(TokenKind::RightBrace, "expected '}' after audio block") ||
            !consume(TokenKind::End, "unexpected content after audio block")) {
            return false;
        }
        output = std::move(candidate);
        return true;
    }

private:
    bool check(TokenKind kind) const noexcept {
        return peek().kind == kind;
    }

    const Token& peek() const noexcept {
        return tokens_[position_];
    }

    const Token& advance() noexcept {
        const Token& current = tokens_[position_];
        if (!check(TokenKind::End)) ++position_;
        return current;
    }

    bool failAt(const Token& token, std::string code, std::string message) {
        setDiagnostic(diagnostic_, std::move(code), std::move(message),
                      token.offset, token.line, token.column);
        return false;
    }

    bool failCurrent(std::string code, std::string message) {
        return failAt(peek(), std::move(code), std::move(message));
    }

    const Token* consume(TokenKind kind, std::string message) {
        if (check(kind)) return &advance();
        (void)failCurrent("VAS-PARSE-0001", std::move(message));
        return nullptr;
    }

    bool consumeKeyword(std::string_view keyword, std::string message) {
        if (check(TokenKind::Identifier) && peek().text == keyword) {
            (void)advance();
            return true;
        }
        return failCurrent("VAS-PARSE-0002", std::move(message));
    }

    bool parsePlugin(AudioScriptProgram& program) {
        if (!consumeKeyword("plugin", "expected 'plugin' inside the chain")) {
            return false;
        }
        const Token* pluginName = consume(TokenKind::String,
                                          "expected a quoted plugin ID or namespaced key");
        if (pluginName == nullptr) return false;

        std::string key = pluginName->text;
        if (key.find(':') == std::string::npos) key = "quantum:" + key;
        const auto* module = findAudioWorkstationModule(key);
        if (module == nullptr) {
            return failAt(*pluginName, "VAS-SEM-0004",
                          "module key is not present in the unified local DSP catalogue");
        }
        if (!consume(TokenKind::LeftBrace, "expected '{' after plugin name")) {
            return false;
        }

        AudioWorkstationStep step = makeAudioWorkstationStep(key);
        std::array<bool, 5u> seen{};
        while (!check(TokenKind::RightBrace) && !check(TokenKind::End)) {
            if (!check(TokenKind::Identifier)) {
                return failCurrent("VAS-PARSE-0003",
                                   "expected a parameter name for the selected DSP engine");
            }
            const Token parameterToken = advance();
            std::size_t parameterIndex = 5u;

            if (module->engine == AudioWorkstationEngine::Quantum) {
                if (parameterToken.text == "amount") parameterIndex = 0u;
                else if (parameterToken.text == "tone") parameterIndex = 1u;
                else if (parameterToken.text == "rate") parameterIndex = 2u;
                else if (parameterToken.text == "mix") parameterIndex = 3u;
            } else if (module->engine == AudioWorkstationEngine::AudioSuite) {
                if (parameterToken.text == "amount") parameterIndex = 0u;
                else if (parameterToken.text == "wet") parameterIndex = 1u;
                else if (parameterToken.text == "rate") parameterIndex = 2u;
                else if (parameterToken.text == "tone") parameterIndex = 3u;
                else if (parameterToken.text == "width") parameterIndex = 4u;
            } else {
                if (parameterToken.text == "p1") parameterIndex = 0u;
                else if (parameterToken.text == "p2") parameterIndex = 1u;
                else if (parameterToken.text == "p3") parameterIndex = 2u;
                else if (parameterToken.text == "p4") parameterIndex = 3u;
                else if (parameterToken.text == "p5") parameterIndex = 4u;
            }

            if (parameterIndex >= module->parameterCount) {
                return failAt(parameterToken, "VAS-SEM-0005",
                              "unknown parameter for this DSP engine or module");
            }
            if (seen[parameterIndex]) {
                return failAt(parameterToken, "VAS-SEM-0006",
                              "a DSP parameter may be assigned only once per module block");
            }
            if (!consume(TokenKind::Equal, "expected '=' after parameter name")) {
                return false;
            }
            const Token* number = consume(TokenKind::Number,
                                          "expected a finite number within the parameter range");
            if (number == nullptr) return false;

            double value = 0.0;
            const char* first = number->text.data();
            const char* last = first + number->text.size();
            const auto parsed = std::from_chars(first, last, value,
                                                std::chars_format::general);
            if (parsed.ec != std::errc{} || parsed.ptr != last ||
                !std::isfinite(value)
                || value < module->minimums[parameterIndex]
                || value > module->maximums[parameterIndex]) {
                return failAt(*number, "VAS-SEM-0007",
                              "DSP parameter is outside the module's native range");
            }
            if (!consume(TokenKind::Semicolon, "expected ';' after parameter value")) {
                return false;
            }
            seen[parameterIndex] = true;
            step.parameters[parameterIndex] = value;
        }
        if (!consume(TokenKind::RightBrace, "expected '}' after plugin parameters")) {
            return false;
        }

        if (step.engine == AudioWorkstationEngine::Quantum) {
            program.chain.push_back(QuantumAudioChainStep{
                step.moduleId,
                QuantumAudioParameters{
                    step.parameters[0], step.parameters[1],
                    step.parameters[2], step.parameters[3]
                }
            });
        }
        program.workstationChain.push_back(std::move(step));
        return true;
    }

    const std::vector<Token>& tokens_;
    AudioScriptDiagnostic& diagnostic_;
    std::size_t position_{0u};
};

} // namespace

bool compileAudioScript(std::string_view source,
                        AudioScriptProgram& output,
                        AudioScriptDiagnostic& diagnostic) {
    output = AudioScriptProgram{};
    diagnostic = AudioScriptDiagnostic{};

    if (source.size() > kAudioScriptMaxSourceBytes) {
        setDiagnostic(diagnostic, "VAS-LEX-0007",
                      "audio script exceeds the 64 KiB source limit",
                      kAudioScriptMaxSourceBytes, 1u,
                      kAudioScriptMaxSourceBytes + 1u);
        return false;
    }
    if (source.find('\0') != std::string_view::npos) {
        setDiagnostic(diagnostic, "VAS-LEX-0008",
                      "audio script contains an embedded NUL byte", 0u, 1u, 1u);
        return false;
    }
    if (!isUtf8(source)) {
        setDiagnostic(diagnostic, "VAS-LEX-0009",
                      "audio script is not valid UTF-8", 0u, 1u, 1u);
        return false;
    }

    try {
        std::vector<Token> tokens;
        tokens.reserve(std::min(kAudioScriptMaxTokens, source.size() / 2u + 1u));
        Lexer lexer(source, diagnostic);
        if (!lexer.scan(tokens)) return false;
        Parser parser(tokens, diagnostic);
        return parser.parse(output);
    } catch (const std::bad_alloc&) {
        output = AudioScriptProgram{};
        setDiagnostic(diagnostic, "VAS-RESOURCE-0001",
                      "unable to allocate bounded audio-script compiler storage",
                      0u, 1u, 1u);
        return false;
    }
}

QuantumAudioChainReport executeAudioScript(const AudioScriptProgram& program,
                                            AudioBuffer& audio) {
    QuantumAudioChainReport report;
    const bool hasMixedEngines = !program.workstationChain.empty()
        && program.workstationChain.size() != program.chain.size();
    if (program.name.empty() || program.chain.empty() || hasMixedEngines
        || program.chain.size() > quantumAudioPlugins().size()) {
        report.before = measure(audio);
        report.after = report.before;
        report.message = hasMixedEngines
            ? "script contains non-Quantum modules; use executeUnifiedAudioScript"
            : "audio script is not a valid Quantum-only plan";
        return report;
    }
    return processQuantumAudioChain(program.chain, audio);
}

AudioWorkstationReport executeUnifiedAudioScript(
    const AudioScriptProgram& program, AudioBuffer& audio,
    const AudioWorkstationOptions& options) {
    AudioWorkstationReport report;
    if (program.name.empty() || program.workstationChain.size() > kAudioScriptMaxSteps) {
        report.message = "audio script is not a valid unified workstation plan";
        report.failedStage = "script-validation";
        return report;
    }

    std::vector<AudioWorkstationStep> legacySteps;
    const std::vector<AudioWorkstationStep>* selected = &program.workstationChain;
    if (selected->empty() && !program.chain.empty()) {
        legacySteps.reserve(program.chain.size());
        for (const auto& step : program.chain) {
            AudioWorkstationStep unified;
            unified.engine = AudioWorkstationEngine::Quantum;
            unified.moduleId = step.pluginId;
            unified.parameters = {step.parameters.amount, step.parameters.tone,
                                  step.parameters.rate, step.parameters.mix, 0.0};
            legacySteps.push_back(std::move(unified));
        }
        selected = &legacySteps;
    }
    if (selected->empty() || selected->size() > kAudioScriptMaxSteps) {
        report.message = "audio script must contain 1..512 valid workstation steps";
        report.failedStage = "script-validation";
        return report;
    }
    return processAudioWorkstationChain(*selected, audio, options);
}

} // namespace ventu
