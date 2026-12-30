#include "verse_product_catalog.hpp"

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
}

int main() {
    std::string error;
    const auto products = ventu::portfolio::catalog();

    require(products.size() == 44, "catalog must contain 44 independently identified products");
    require(ventu::portfolio::validate(&error), "catalog contract must validate");
    require(error.empty(), "successful validation must clear diagnostics");

    const auto* first = ventu::portfolio::find("VentuSample-L01");
    require(first != nullptr, "first product must be discoverable by stable identity");
    require(first->name == "Sample Cable Studio", "first product name must remain stable");
    require(ventu::portfolio::find("VentuSample-L99") == nullptr,
            "unknown product identity must not resolve");

    const auto* chorus = ventu::portfolio::findBySourceLine("L21");
    require(chorus != nullptr && chorus->id == "VentuSample-L21",
            "repeated chorus line must map to one product identity");

    for (std::size_t index = 0; index < products.size(); ++index) {
        require(products[index].sourceLineId.size() == 3,
                "source line identifier must use the bounded Lxx form");
        require(products[index].status == ventu::portfolio::ProductStatus::SpecifiedNotImplemented,
                "catalogue state must not claim product implementation");
    }

    std::cout << "VentuSample verse product catalog tests passed.\n";
    return 0;
}
