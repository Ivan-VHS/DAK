#include "production_concept_catalog.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
} // namespace

int main() {
    const auto& concepts = ventu::productionConceptCatalog();
    std::string error;

    require(concepts.size() == 133u, "catalogue must preserve all 133 workbook concepts");
    require(ventu::validateProductionConceptCatalog(&error), "catalogue must validate: error string should be empty");
    require(error.empty(), "successful validation must clear the diagnostic");

    std::size_t familyCount = 0u;
    std::size_t implementedCount = 0u;
    std::size_t partialCount = 0u;
    std::size_t catalogOnlyCount = 0u;
    std::string previousFamily;
    for (const auto& entry : concepts) {
        if (entry.family != previousFamily) {
            ++familyCount;
            previousFamily = entry.family;
        }
        switch (entry.status) {
        case ventu::ProductionConceptStatus::Implemented: ++implementedCount; break;
        case ventu::ProductionConceptStatus::PartiallyCovered: ++partialCount; break;
        case ventu::ProductionConceptStatus::CatalogOnly: ++catalogOnlyCount; break;
        }
    }

    require(familyCount == 12u, "catalogue must contain the 12 workbook families");
    require(implementedCount == 5u, "only five entries have exact native implementation evidence");
    require(partialCount == 4u, "four entries have bounded partial coverage");
    require(catalogOnlyCount == 124u, "remaining entries must stay explicitly catalog-only");

    const auto* lufs = ventu::findProductionConcept("МАСТЕРИНГ-01");
    require(lufs != nullptr && lufs->name == "LUFS Meter K-Weight",
            "lookup by stable concept code must find LUFS meter");
    require(lufs->status == ventu::ProductionConceptStatus::Implemented,
            "LUFS must report its verified implementation status");

    const auto* swing = ventu::findProductionConcept("МИКРОГУМ-04");
    require(swing != nullptr && swing->status == ventu::ProductionConceptStatus::PartiallyCovered,
            "swing must report bounded partial coverage, not full implementation");
    const auto* namedSwing = ventu::findProductionConcept("Swing Groove Shaper");
    require(namedSwing != nullptr && namedSwing->code == "МИКРОГУМ-04",
            "lookup must also accept an exact display name");
    require(ventu::findProductionConcept("../MASTERING-01") == nullptr,
            "invalid path-like identifiers must be rejected");

    std::cout << "Ventu production concept catalogue tests passed.\n";
    return EXIT_SUCCESS;
}
