#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

enum class ProductionConceptStatus : std::uint8_t {
    Implemented,
    PartiallyCovered,
    CatalogOnly
};

struct ProductionConcept {
    std::string code;
    std::string name;
    std::string family;
    ProductionConceptStatus status{ProductionConceptStatus::CatalogOnly};
    std::string implementationEvidence;
};

/* The 133-item concept catalogue from the 66-sheet VentuSample GDD. */
const std::vector<ProductionConcept>& productionConceptCatalog();

/* Matches an exact concept code or display name. Invalid IDs are rejected. */
const ProductionConcept* findProductionConcept(std::string_view codeOrName);

std::string_view productionConceptStatusName(ProductionConceptStatus status) noexcept;

/* Checks count, UTF-8 IDs, unique names/codes and stable hash collisions. */
bool validateProductionConceptCatalog(std::string* error = nullptr);

} // namespace ventu
