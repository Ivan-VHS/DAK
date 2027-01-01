#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace ventu {

enum class QualityDimension {
    Specialization,
    Tactfulness,
    FormulaTechnicality,
    Naming,
    Marketing,
    Recognition
};

struct QualityConcept {
    const char* id;
    const char* label;
    const char* definition;
    const char* const* aliases;
    std::size_t aliasCount;
};

enum class FormulaPrecision { Binary32, Binary64, Decimal128, ExactInteger };
enum class RoundingMode { NearestEven, TowardZero, Down, Up };
enum class QualityAudience { EndUser, Operator, Developer, Producer };
enum class QualityTone { Respectful, Neutral };
enum class QualityUrgency { Informational, Notice, Warning, Critical };

struct FormulaContract {
    std::string id;
    std::string unit;
    FormulaPrecision precision{FormulaPrecision::Binary64};
    RoundingMode rounding{RoundingMode::NearestEven};
    double absoluteTolerance{0.0};
    double relativeTolerance{0.0};
    bool deterministic{true};
};

struct MarketingClaim {
    std::string id;
    std::string statement;
    std::vector<std::string> evidenceRefs;
};

struct RecognitionEvidence {
    std::string sourceId;
    std::size_t sampleCount{0};
    unsigned windowDays{0};
    double recognitionRate{0.0};
};

struct ProjectQualityProfile {
    std::string specializationId;
    std::vector<std::string> scope;
    std::vector<std::string> exclusions;
    QualityAudience audience{QualityAudience::Producer};
    QualityTone tone{QualityTone::Respectful};
    QualityUrgency urgency{QualityUrgency::Informational};
    bool consentRequired{true};
    bool uncertaintyExplicit{true};
    std::string canonicalName;
    std::string slug;
    std::string valueProposition;
    std::vector<MarketingClaim> claims;
    std::vector<FormulaContract> formulas;
    std::optional<RecognitionEvidence> recognition;
};

std::size_t qualityConceptCount() noexcept;
const QualityConcept& qualityConceptAt(std::size_t index);
bool validateQualityConcepts() noexcept;
bool qualitySlugValid(const std::string& slug) noexcept;
bool qualitySlugRegistryValid(const std::vector<std::string>& slugs) noexcept;
ProjectQualityProfile defaultProjectQualityProfile();
bool validateProjectQualityProfile(const ProjectQualityProfile& profile, std::string& error);
bool formulaMatches(const FormulaContract& contract, double actual, double expected,
                    double* absoluteError = nullptr) noexcept;

} // namespace ventu
