#include "project_quality.hpp"

#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <cstdio>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

ventu::ProjectQualityProfile profile() {
    ventu::ProjectQualityProfile value;
    value.specializationId = "offline-sample-generation";
    value.scope = {"seeded procedural audio generation", "bounded PCM16 WAV editing", "offline DSP rendering"};
    value.exclusions = {"real-time DAW hosting", "automatic genre recognition", "unlicensed source redistribution"};
    value.audience = ventu::QualityAudience::Producer;
    value.tone = ventu::QualityTone::Respectful;
    value.urgency = ventu::QualityUrgency::Informational;
    value.consentRequired = true;
    value.uncertaintyExplicit = true;
    value.canonicalName = "VentuSample";
    value.slug = "ventusample";
    value.valueProposition = "Create reproducible audio assets from explicit seeds and bounded offline processing.";
    value.claims.push_back({
        "seeded-render",
        "A fixed seed and parameter set produce reproducible source material.",
        {"src/generator.cpp", "tests/test_generator.cpp"}
    });
    value.formulas.push_back({
        "audio.rms.v1", "normalized_amplitude", ventu::FormulaPrecision::Binary64,
        ventu::RoundingMode::NearestEven, 1e-12, 1e-10, true
    });
    return value;
}

void aliases_are_complete() {
    require(ventu::qualityConceptCount() == 6u, "six independent quality dimensions are required");
    require(ventu::validateQualityConcepts(), "all concept aliases should be valid");
    for (std::size_t i = 0; i < ventu::qualityConceptCount(); ++i) {
        require(ventu::qualityConceptAt(i).aliasCount == 20u, "every concept needs twenty synonyms");
    }
}

void profile_requires_scope_policy_and_evidence() {
    auto value = profile();
    std::string error;
    require(ventu::validateProjectQualityProfile(value, error), "valid profile should pass");
    require(ventu::validateProjectQualityProfile(ventu::defaultProjectQualityProfile(), error),
            "checked-in default profile should pass");
    require(ventu::qualitySlugRegistryValid({"ventusample", "reaper", "oplague"}),
            "unique project slugs should pass");
    require(!ventu::qualitySlugRegistryValid({"ventusample", "ventusample"}),
            "duplicate project slugs should fail");

    value.exclusions.clear();
    require(!ventu::validateProjectQualityProfile(value, error), "explicit exclusions are required");

    value = profile();
    value.exclusions = {"seeded procedural generation"};
    require(!ventu::validateProjectQualityProfile(value, error), "scope and exclusions must be disjoint");

    value = profile();
    value.consentRequired = false;
    require(!ventu::validateProjectQualityProfile(value, error), "consequential actions require consent");

    value = profile();
    value.claims.front().evidenceRefs.clear();
    require(!ventu::validateProjectQualityProfile(value, error), "marketing claims require evidence");
}

void formula_checks_are_finite_and_bounded() {
    ventu::FormulaContract formula{
        "audio.rms.v1", "normalized_amplitude", ventu::FormulaPrecision::Binary64,
        ventu::RoundingMode::NearestEven, 1e-12, 1e-10, true
    };
    double error = 0.0;
    require(ventu::formulaMatches(formula, 0.5, 0.5 + 1e-11, &error), "within tolerance should pass");
    require(error > 0.0 && error < 1e-10, "absolute error should be reported");
    require(!ventu::formulaMatches(formula, NAN, 0.5), "NaN must be rejected");
    require(!ventu::formulaMatches(formula, INFINITY, 0.5), "infinity must be rejected");
    formula.precision = ventu::FormulaPrecision::Binary32;
    require(!ventu::formulaMatches(formula, 0.1, 0.1), "binary32 rejects a value not exactly representable as float");
    require(!ventu::formulaMatches(formula, 0.5, 0.1), "binary32 also validates expected precision");
    formula.precision = ventu::FormulaPrecision::Decimal128;
    require(!ventu::formulaMatches(formula, 0.5, 0.5), "double comparator must not claim decimal128 support");
    formula.precision = ventu::FormulaPrecision::ExactInteger;
    formula.absoluteTolerance = 0.0;
    formula.relativeTolerance = 0.0;
    require(ventu::formulaMatches(formula, 11.0, 11.0), "exact integer input is accepted");
    require(!ventu::formulaMatches(formula, 11.5, 11.0), "fractional exact-integer input is rejected");
    formula.precision = ventu::FormulaPrecision::Binary64;
    formula.absoluteTolerance = -1.0;
    require(!ventu::formulaMatches(formula, 0.5, 0.5), "negative tolerance must be rejected");
}

void recognition_is_never_guessed() {
    auto value = profile();
    std::string error;
    require(!value.recognition.has_value(), "unmeasured recognition is explicit");
    value.recognition = ventu::RecognitionEvidence{"survey-q4", 80u, 21u, 0.4};
    require(ventu::validateProjectQualityProfile(value, error), "properly sourced recognition should pass");
    value.recognition->sourceId.clear();
    require(!ventu::validateProjectQualityProfile(value, error), "recognition needs a source");
}
} // namespace

int main()
{
    try {
        aliases_are_complete();
            profile_requires_scope_policy_and_evidence();
            formula_checks_are_finite_and_bounded();
            recognition_is_never_guessed();
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "project quality test failed: %s\\n", error.what());
        return 1;
    }
}
