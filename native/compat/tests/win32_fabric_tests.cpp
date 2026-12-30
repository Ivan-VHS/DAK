#include "duckos/compat/win32_fabric.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void test_catalog_uses_shared_intent_ids() {
    using duckos::compat::Win32L0Intent;
    expect(static_cast<unsigned>(Win32L0Intent::process_create) == 1U,
           "process_create ID must match Reaper's wire contract");
    expect(static_cast<unsigned>(Win32L0Intent::string_convert_encoding) == 24U,
           "string_convert_encoding ID must match Reaper's wire contract");
    expect(duckos::compat::win32_intent_for_symbol("KERNEL32.DLL", "CreateFileW") ==
               Win32L0Intent::file_open,
           "catalog should match DLL and export names case-insensitively");
    expect(duckos::compat::win32_intent_for_symbol("unknown.dll", "CreateFileW") ==
               Win32L0Intent::none,
           "unknown modules must not be mapped");
}

void test_plan_keeps_unmapped_and_ordinal_imports_visible() {
    using namespace duckos::compat;
    PeImageInfo image;
    image.imported_symbols.push_back({"KERNEL32.dll", "CreateFileW", false, 0});
    image.imported_symbols.push_back({"custom.dll", "VendorEntry", false, 0});
    image.imported_symbols.push_back({"ordinal.dll", "#17", true, 17});

    const auto plan = build_win32_intent_plan(image);
    expect(plan.version == 1, "plan version should be stable");
    expect(plan.declarations.size() == 3, "all import records must be retained");
    expect(plan.mapped_count == 1, "one known export should map");
    expect(plan.unmapped_count == 2, "unknown and ordinal exports should remain unmapped");
    expect(!plan.materializable, "preview must not claim runtime materialization");
    expect(plan.declarations[0].intent == Win32L0Intent::file_open,
           "known export was assigned the wrong L0 intent");
    expect(plan.declarations[0].module_index == 0 && plan.declarations[0].thunk_index == 0,
           "PE import slot identity was not copied into the plan");
    expect(plan.declarations[2].by_ordinal && plan.declarations[2].ordinal == 17,
           "ordinal import information was lost");
}

} // namespace

int main() {
    try {
        test_catalog_uses_shared_intent_ids();
        test_plan_keeps_unmapped_and_ordinal_imports_visible();
        std::cout << "DAK Win32 Fabric tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}
