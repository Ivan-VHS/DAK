#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace ventu::portfolio {

enum class ProductKind : std::uint8_t {
    Application,
    Framework,
    Tool
};

enum class ProductStatus : std::uint8_t {
    SpecifiedNotImplemented
};

struct ProductDefinition {
    std::string_view id;
    std::string_view sourceLineId;
    std::string_view slug;
    std::string_view name;
    ProductKind kind;
    std::string_view sourceConcept;
    std::string_view responsibility;
    ProductStatus status;
};

inline constexpr std::size_t kProductCount = 44;

std::span<const ProductDefinition, kProductCount> catalog() noexcept;
const ProductDefinition* find(std::string_view productId) noexcept;
const ProductDefinition* findBySourceLine(std::string_view sourceLineId) noexcept;
bool validate(std::string* error = nullptr);

} // namespace ventu::portfolio
