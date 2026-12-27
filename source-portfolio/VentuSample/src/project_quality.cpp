#include "project_quality.hpp"

#include <algorithm>
#include <cctype>
#include <array>
#include <cmath>
#include <cctype>
#include <iterator>
#include <set>
#include <sstream>
#include <string_view>
#include <utility>

namespace ventu {
namespace {

std::set<std::string> conceptTokens(std::string_view value)
{
    static const std::set<std::string> stopWords{
        "a", "an", "and", "as", "at", "by", "for", "from", "in", "into",
        "of", "on", "or", "the", "to", "with"
    };
    std::set<std::string> result;
    std::string token;
    const auto flush = [&]() {
        if (!token.empty() && !stopWords.contains(token)) result.insert(token);
        token.clear();
    };

    for (const unsigned char character : value) {
        if (std::isalnum(character) != 0 || character >= 0x80u) {
            token.push_back(static_cast<char>(character < 0x80u
                ? std::tolower(character) : character));
        } else {
            flush();
        }
    }
    flush();
    return result;
}

bool conceptsOverlap(std::string_view left, std::string_view right)
{
    const auto leftTokens = conceptTokens(left);
    const auto rightTokens = conceptTokens(right);
    if (leftTokens.empty() || rightTokens.empty()) return false;

    std::size_t shared = 0u;
    for (const auto& token : leftTokens) {
        if (rightTokens.contains(token)) ++shared;
    }

    const std::size_t smaller = std::min(leftTokens.size(), rightTokens.size());
    return shared >= 2u && shared * 4u >= smaller * 3u;
}

constexpr const char* specializationAliases[] = {
    "Профилизация", "Профильная направленность", "Профессиональная специализация",
    "Предметная специализация", "Отраслевая специализация", "Профессиональное профилирование",
    "Узкопрофильная ориентация", "Экспертная направленность", "Функциональная специализация",
    "Тематическая специализация", "Профильная дифференциация", "Предметная концентрация",
    "Профессиональная профилизация", "Специализированная направленность",
    "Компетентностная специализация", "Отраслевое профилирование", "Целевая специализация",
    "Углублённая профильная подготовка", "Экспертная специализация", "Системная профилизация"
};
constexpr const char* tactfulnessAliases[] = {
    "Деликатность", "Дипломатичность", "Корректность", "Учтивость", "Вежливость",
    "Обходительность", "Предупредительность", "Сдержанность", "Чуткость", "Уважительность",
    "Этичность", "Тактичное поведение", "Корректность взаимодействия", "Деликатность общения",
    "Чувство меры", "Коммуникативная гибкость", "Доброжелательность", "Ненавязчивость",
    "Внимательность к собеседнику", "Культура взаимодействия"
};
constexpr const char* formulaAliases[] = {
    "Математическая строгость формул и расчётов", "Вычислительная точность",
    "Формальная корректность математических выражений", "Расчётная обоснованность",
    "Алгоритмическая определённость", "Математическая выверенность",
    "Точность вычислительных операций", "Строгость математического аппарата",
    "Корректность расчётных зависимостей", "Формальная непротиворечивость",
    "Вычислительная надёжность", "Однозначность математической формализации",
    "Аналитическая точность", "Размерная согласованность формул", "Воспроизводимость расчётов",
    "Корректность вычислительных процедур", "Точность математического моделирования",
    "Методологическая строгость вычислений", "Проверяемость математических выражений",
    "Согласованность формул и расчётных моделей"
};
constexpr const char* namingAliases[] = {
    "Разработка названий", "Создание названий", "Формирование брендов", "Бренд-нейминг",
    "Создание брендовых имён", "Разработка фирменных наименований", "Проектирование названий",
    "Генерация названий", "Брендовая номинация", "Коммерческая номинация",
    "Разработка товарных знаков", "Формирование бренд-идентичности",
    "Создание вербальной идентичности", "Лингвистическое проектирование бренда",
    "Марочная номинация", "Разработка корпоративных имён", "Концептуализация названия",
    "Формирование имиджевого имени", "Создание рыночного наименования", "Стратегический нейминг"
};
constexpr const char* marketingAliases[] = {
    "Продвижение", "Рыночное позиционирование", "Коммерческое продвижение", "Бренд-менеджмент",
    "Рыночная коммуникация", "Рекламная деятельность", "Марочная стратегия", "Коммерческая стратегия",
    "Рыночное развитие", "Продвижение продукции", "Управление спросом", "Продвижение бренда",
    "Маркетинговое управление", "Рыночная аналитика", "Стратегическое продвижение",
    "Коммуникационный менеджмент", "Клиентское взаимодействие", "Формирование спроса",
    "Рыночная дифференциация", "Комплекс маркетинговых мероприятий"
};
constexpr const char* recognitionAliases[] = {
    "Известность", "Распознаваемость", "Идентифицируемость", "Узнаваемость бренда",
    "Брендовая заметность", "Рыночная известность", "Потребительская узнаваемость",
    "Визуальная идентифицируемость", "Марочная узнаваемость", "Информационная заметность",
    "Репутационная известность", "Устойчивое распознавание", "Брендовая идентификация",
    "Потребительское распознавание", "Медийная заметность", "Общественная известность",
    "Ассоциативная узнаваемость", "Визуальная запоминаемость", "Сила брендового присутствия",
    "Уровень распознавания бренда"
};

constexpr std::array<QualityConcept, 6> concepts{{
    {"specialization", "Специализация", "Профиль, подтверждённая область работы и явные исключения.",
     specializationAliases, std::size(specializationAliases)},
    {"tactfulness", "Тактичность", "Аудитория, уважительный тон, срочность, согласие и явная неопределённость.",
     tactfulnessAliases, std::size(tactfulnessAliases)},
    {"formula_technicality", "Техничность формул и расчётов",
     "Единицы, точность, округление, конечные значения, допуски и воспроизводимость.",
     formulaAliases, std::size(formulaAliases)},
    {"naming", "Нейминг", "Каноническое имя продукта и стабильный машиночитаемый идентификатор.",
     namingAliases, std::size(namingAliases)},
    {"marketing", "Маркетинг", "Публичные утверждения, связанные с проверяемыми свидетельствами.",
     marketingAliases, std::size(marketingAliases)},
    {"recognition", "Узнаваемость", "Измеряемый показатель с источником, периодом и объёмом выборки.",
     recognitionAliases, std::size(recognitionAliases)}
}};

bool text(const std::string& value, std::size_t limit) {
    return !value.empty() && value.size() <= limit &&
        value.find('\\0') == std::string::npos;
}

std::set<std::string> normalizedWords(const std::string& value) {
    std::istringstream input(value);
    std::set<std::string> words;
    std::string word;
    while (input >> word) {
        std::transform(word.begin(), word.end(), word.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        words.insert(std::move(word));
    }
    return words;
}

bool phrasesOverlap(const std::string& left, const std::string& right) {
    const auto leftWords = normalizedWords(left);
    const auto rightWords = normalizedWords(right);
    std::size_t common = 0u;
    for (const auto& word : leftWords) {
        if (rightWords.contains(word)) ++common;
    }
    const auto requiredCommon = std::min<std::size_t>(
        2u, std::min(leftWords.size(), rightWords.size()));
    return requiredCommon != 0u && common >= requiredCommon;
}

std::vector<std::string> semanticTokens(const std::string& value) {
    std::vector<std::string> tokens;
    std::string token;
    for (const unsigned char byte : value) {
        // Preserve UTF-8 bytes as word content; normalize ASCII case and separators.
        const bool wordCharacter =
            (byte >= 0x80u) ||
            (byte >= static_cast<unsigned char>('a') && byte <= static_cast<unsigned char>('z')) ||
            (byte >= static_cast<unsigned char>('A') && byte <= static_cast<unsigned char>('Z')) ||
            (byte >= static_cast<unsigned char>('0') && byte <= static_cast<unsigned char>('9'));
        if (wordCharacter) {
            token.push_back(byte < 0x80u
                ? static_cast<char>(std::tolower(byte))
                : static_cast<char>(byte));
        } else if (!token.empty()) {
            tokens.push_back(std::move(token));
            token.clear();
        }
    }
    if (!token.empty()) tokens.push_back(std::move(token));
    return tokens;
}

bool semanticOverlap(const std::string& left, const std::string& right) {
    const auto leftTokens = semanticTokens(left);
    const auto rightTokens = semanticTokens(right);
    if (leftTokens.size() < 2u || rightTokens.size() < 2u) return false;

    const auto* shorter = &leftTokens;
    const auto* longer = &rightTokens;
    if (shorter->size() > longer->size()) std::swap(shorter, longer);

    // An exclusion that merely adds qualifiers to a scoped capability is still
    // an overlap. Require every meaningful token from the shorter phrase so
    // generic shared words do not collapse unrelated concepts into one.
    for (const auto& token : *shorter) {
        if (std::find(longer->begin(), longer->end(), token) == longer->end()) {
            return false;
        }
    }
    return true;
}

bool formulaValid(const FormulaContract& formula) {
    const bool precisionValid =
        formula.precision == FormulaPrecision::Binary32 ||
        formula.precision == FormulaPrecision::Binary64 ||
        formula.precision == FormulaPrecision::Decimal128 ||
        formula.precision == FormulaPrecision::ExactInteger;
    const bool roundingValid =
        formula.rounding == RoundingMode::NearestEven ||
        formula.rounding == RoundingMode::TowardZero ||
        formula.rounding == RoundingMode::Down ||
        formula.rounding == RoundingMode::Up;
    const bool exactInteger = formula.precision == FormulaPrecision::ExactInteger;
    return text(formula.id, 96u) && text(formula.unit, 64u) &&
        precisionValid && roundingValid &&
        std::isfinite(formula.absoluteTolerance) && formula.absoluteTolerance >= 0.0 &&
        std::isfinite(formula.relativeTolerance) && formula.relativeTolerance >= 0.0 &&
        (!exactInteger || (formula.absoluteTolerance == 0.0 && formula.relativeTolerance == 0.0)) &&
        formula.deterministic;
}



} // namespace

std::size_t qualityConceptCount() noexcept { return concepts.size(); }

const QualityConcept& qualityConceptAt(std::size_t index) {
    return concepts.at(index);
}

bool validateQualityConcepts() noexcept {
    for (std::size_t i = 0; i < concepts.size(); ++i) {
        const auto& qualityConcept = concepts[i];
        if (!qualityConcept.id || !qualityConcept.label || !qualityConcept.definition ||
            qualityConcept.aliases == nullptr || qualityConcept.aliasCount != 20u) return false;
        for (std::size_t j = 0; j < i; ++j) {
            if (std::string_view(qualityConcept.id) == concepts[j].id) return false;
        }
        for (std::size_t j = 0; j < qualityConcept.aliasCount; ++j) {
            if (!qualityConcept.aliases[j] || std::string_view(qualityConcept.aliases[j]).empty()) return false;
            for (std::size_t k = 0; k < j; ++k) {
                if (std::string_view(qualityConcept.aliases[j]) == qualityConcept.aliases[k]) return false;
            }
        }
    }
    return true;
}

bool qualitySlugValid(const std::string& slug) noexcept {
    if (slug.empty() || slug.size() > 63u || slug.front() == '-' || slug.back() == '-') return false;
    bool previousHyphen = false;
    for (const unsigned char value : slug) {
        const bool hyphen = value == static_cast<unsigned char>('-');
        const bool alphaNumeric = (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9');
        if (!hyphen && !alphaNumeric) return false;
        if (hyphen && previousHyphen) return false;
        previousHyphen = hyphen;
    }
    return true;
}

bool qualitySlugRegistryValid(const std::vector<std::string>& slugs) noexcept {
    if (slugs.empty() || slugs.size() > 1024u) return false;
    for (std::size_t i = 0; i < slugs.size(); ++i) {
        if (!qualitySlugValid(slugs[i])) return false;
        for (std::size_t j = 0; j < i; ++j) {
            if (slugs[i] == slugs[j]) return false;
        }
    }
    return true;
}

ProjectQualityProfile defaultProjectQualityProfile() {
    ProjectQualityProfile profile;
    profile.specializationId = "offline-audio-generation-and-analysis";
    profile.scope = {
        "seeded procedural audio generation",
        "offline DSP processing and rendering",
        "audio buffer diagnostics",
        "versioned genre-parameter contracts"
    };
    profile.exclusions = {
        "real-time DAW hosting",
        "driver installation or modification",
        "unmeasured genre classification",
        "unverified claims of mastering compliance"
    };
    profile.audience = QualityAudience::Producer;
    profile.tone = QualityTone::Respectful;
    profile.urgency = QualityUrgency::Informational;
    profile.consentRequired = true;
    profile.uncertaintyExplicit = true;
    profile.canonicalName = "VentuSample";
    profile.slug = "ventusample";
    profile.valueProposition =
        "Generate and inspect audio assets through explicit parameter contracts and offline processing.";
    profile.claims = {
        { "audio-analysis-read-only",
          "Audio diagnostics inspect a supplied buffer without mutating it.",
          { "src/audio_diagnostics.cpp", "tests/test_audio_diagnostics.cpp" } },
        { "genre-parameters-validated",
          "Genre profiles validate parameter envelopes before strict-mode use.",
          { "src/genre_contract.cpp", "tests/test_genre_contract.cpp" } }
    };
    profile.formulas = {
        { "audio.rms.v1", "normalized_amplitude", FormulaPrecision::Binary64,
          RoundingMode::NearestEven, 1e-12, 1e-10, true },
        { "audio.peak.v1", "normalized_amplitude", FormulaPrecision::Binary64,
          RoundingMode::NearestEven, 0.0, 0.0, true }
    };
    return profile;
}

bool validateProjectQualityProfile(const ProjectQualityProfile& profile, std::string& error) {
    const auto reject = [&error](const char* message) { error = message; return false; };
    if (!text(profile.specializationId, 96u) || profile.scope.empty() || profile.exclusions.empty())
        return reject("specialization requires an id, explicit scope and exclusions");
    std::set<std::string> scopeIds;
    for (std::size_t index = 0; index < profile.scope.size(); ++index) {
        const auto& item = profile.scope[index];
        if (!text(item, 160u) || !scopeIds.insert(item).second)
            return reject("specialization scope entries must be non-empty and unique");
        for (std::size_t previous = 0; previous < index; ++previous) {
            if (semanticOverlap(item, profile.scope[previous])) {
                return reject("specialization scope entries must not restate the same capability");
            }
        }
    }
    std::set<std::string> exclusionIds;
    for (const auto& item : profile.exclusions) {
        if (!text(item, 160u) || !exclusionIds.insert(item).second)
            return reject("specialization exclusions must be non-empty and unique");
        const bool overlapsScope = std::any_of(
            profile.scope.begin(), profile.scope.end(),
            [&](const std::string& scopeItem) { return phrasesOverlap(scopeItem, item); });
        if (overlapsScope)
            return reject("specialization exclusions must be disjoint from scope");
    }
    const bool audienceValid =
        profile.audience == QualityAudience::EndUser ||
        profile.audience == QualityAudience::Operator ||
        profile.audience == QualityAudience::Developer ||
        profile.audience == QualityAudience::Producer;
    const bool toneValid = profile.tone == QualityTone::Respectful ||
                           profile.tone == QualityTone::Neutral;
    const bool urgencyValid =
        profile.urgency == QualityUrgency::Informational ||
        profile.urgency == QualityUrgency::Notice ||
        profile.urgency == QualityUrgency::Warning ||
        profile.urgency == QualityUrgency::Critical;
    if (!audienceValid || !toneValid || !urgencyValid ||
        !profile.consentRequired || !profile.uncertaintyExplicit)
        return reject("interaction policy requires a supported audience, tone, urgency, consent and explicit uncertainty");
    if (!text(profile.canonicalName, 128u) || !qualitySlugValid(profile.slug))
        return reject("canonical name or slug is invalid");
    if (!profile.claims.empty() && !text(profile.valueProposition, 512u))
        return reject("marketing value proposition is missing");
    std::set<std::string> claimIds;
    for (const auto& claim : profile.claims) {
        if (!text(claim.id, 96u) || !text(claim.statement, 512u) ||
            !claimIds.insert(claim.id).second || claim.evidenceRefs.empty())
            return reject("marketing claim requires a unique id, statement and evidence references");
        std::set<std::string> evidenceRefs;
        for (const auto& reference : claim.evidenceRefs) {
            if (!text(reference, 256u) || !evidenceRefs.insert(reference).second)
                return reject("marketing evidence references must be non-empty and unique");
        }
    }
    if (profile.formulas.empty() || profile.formulas.size() > 32u)
        return reject("one to 32 formula contracts are required");
    std::set<std::string> formulaIds;
    for (const auto& formula : profile.formulas) {
        if (!formulaValid(formula) || !formulaIds.insert(formula.id).second)
            return reject("formula requires unique id, valid precision and rounding, finite tolerances and deterministic policy");
    }
    if (profile.recognition) {
        const auto& recognition = *profile.recognition;
        if (!text(recognition.sourceId, 128u) || recognition.sampleCount == 0u ||
            recognition.windowDays == 0u || !std::isfinite(recognition.recognitionRate) ||
            recognition.recognitionRate < 0.0 || recognition.recognitionRate > 1.0)
            return reject("recognition requires source, positive sample/window and a rate in [0, 1]");
    }
    error.clear();
    return true;
}
bool formulaMatches(const FormulaContract& contract, double actual, double expected,
                    double* absoluteError) noexcept {
    if (absoluteError) *absoluteError = 0.0;
    if (!formulaValid(contract) || !std::isfinite(actual) || !std::isfinite(expected)) return false;
    if (contract.precision == FormulaPrecision::Decimal128) return false;
    if (contract.precision == FormulaPrecision::Binary32 &&
        (static_cast<double>(static_cast<float>(actual)) != actual ||
         static_cast<double>(static_cast<float>(expected)) != expected)) return false;
    if (contract.precision == FormulaPrecision::ExactInteger) {
        constexpr double exactLimit = 9007199254740991.0;
        if (std::trunc(actual) != actual || std::trunc(expected) != expected ||
            std::abs(actual) > exactLimit || std::abs(expected) > exactLimit) return false;
    }
    const long double error = std::fabs(static_cast<long double>(actual) -
                                        static_cast<long double>(expected));
    const long double scale = std::max(std::fabs(static_cast<long double>(actual)),
                                       std::fabs(static_cast<long double>(expected)));
    const long double limit = static_cast<long double>(contract.absoluteTolerance) +
                              static_cast<long double>(contract.relativeTolerance) * scale;
    if (!std::isfinite(error) || !std::isfinite(limit) || error > limit) return false;
    if (absoluteError) *absoluteError = static_cast<double>(error);
    return true;
}

} // namespace ventu
