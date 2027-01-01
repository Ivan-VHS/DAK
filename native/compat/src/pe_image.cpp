#include "duckos/compat/pe_image.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <system_error>
#include <utility>

namespace duckos::compat {
namespace {

constexpr std::uint64_t max_image_size = 512ULL * 1024ULL * 1024ULL;
constexpr std::uint16_t machine_i386 = 0x014c;
constexpr std::uint16_t machine_amd64 = 0x8664;
constexpr std::uint16_t machine_arm64 = 0xaa64;
constexpr std::uint16_t optional_pe32 = 0x010b;
constexpr std::uint16_t optional_pe32_plus = 0x020b;
constexpr std::uint32_t export_directory_index = 0;
constexpr std::uint32_t import_directory_index = 1;
constexpr std::uint64_t max_export_entries = 16384;
constexpr std::uint32_t relocation_directory_index = 5;

struct Section {
    std::uint32_t virtual_address{};
    std::uint32_t virtual_size{};
    std::uint32_t raw_offset{};
    std::uint32_t raw_size{};
};

class ImageBytes {
public:
    explicit ImageBytes(const std::filesystem::path& file) {
        std::ifstream input(file, std::ios::binary | std::ios::ate);
        if (!input) {
            throw PeFormatError("cannot open file: " + file.string());
        }

        const auto end = input.tellg();
        if (end < 0) {
            throw PeFormatError("cannot determine file size: " + file.string());
        }
        const auto size = static_cast<std::uint64_t>(end);
        if (size < 64 || size > max_image_size) {
            throw PeFormatError("file size is outside the supported PE inspection range");
        }

        bytes_.resize(static_cast<std::size_t>(size));
        input.seekg(0, std::ios::beg);
        if (!input.read(reinterpret_cast<char*>(bytes_.data()), static_cast<std::streamsize>(bytes_.size()))) {
            throw PeFormatError("failed to read complete file: " + file.string());
        }
    }

    std::size_t size() const noexcept { return bytes_.size(); }

    void require(std::uint64_t offset, std::uint64_t length, const char* what) const {
        if (offset > bytes_.size() || length > bytes_.size() - offset) {
            throw PeFormatError(std::string("truncated PE image while reading ") + what);
        }
    }

    std::uint16_t u16(std::uint64_t offset, const char* what) const {
        require(offset, 2, what);
        return static_cast<std::uint16_t>(bytes_[offset]) |
               (static_cast<std::uint16_t>(bytes_[offset + 1]) << 8U);
    }

    std::uint32_t u32(std::uint64_t offset, const char* what) const {
        require(offset, 4, what);
        return static_cast<std::uint32_t>(bytes_[offset]) |
               (static_cast<std::uint32_t>(bytes_[offset + 1]) << 8U) |
               (static_cast<std::uint32_t>(bytes_[offset + 2]) << 16U) |
               (static_cast<std::uint32_t>(bytes_[offset + 3]) << 24U);
    }

    std::uint64_t u64(std::uint64_t offset, const char* what) const {
        require(offset, 8, what);
        std::uint64_t value = 0;
        for (unsigned i = 0; i < 8; ++i) {
            value |= static_cast<std::uint64_t>(bytes_[offset + i]) << (i * 8U);
        }
        return value;
    }

    std::string c_string(std::uint64_t offset, std::size_t limit, const char* what) const {
        require(offset, 1, what);
        const auto available = std::min<std::uint64_t>(limit, bytes_.size() - offset);
        std::string value;
        value.reserve(static_cast<std::size_t>(std::min<std::uint64_t>(available, 128)));
        for (std::uint64_t i = 0; i < available; ++i) {
            const char ch = static_cast<char>(bytes_[offset + i]);
            if (ch == '\0') {
                return value;
            }
            value.push_back(ch);
        }
        throw PeFormatError(std::string("unterminated string in PE image: ") + what);
    }

private:
    std::vector<std::uint8_t> bytes_;
};

std::uint64_t checked_add(std::uint64_t left, std::uint64_t right, const char* what) {
    if (right > std::numeric_limits<std::uint64_t>::max() - left) {
        throw PeFormatError(std::string("integer overflow while reading ") + what);
    }
    return left + right;
}

std::uint64_t rva_to_offset(const ImageBytes& image,
                            std::uint32_t rva,
                            const std::vector<Section>& sections,
                            std::uint32_t size_of_headers,
                            const char* what) {
    if (rva < size_of_headers) {
        image.require(rva, 1, what);
        return rva;
    }

    for (const auto& section : sections) {
        const auto mapped_size = std::max(section.virtual_size, section.raw_size);
        const std::uint64_t start = section.virtual_address;
        const std::uint64_t end = start + mapped_size;
        if (rva >= start && static_cast<std::uint64_t>(rva) < end) {
            const auto delta = static_cast<std::uint64_t>(rva) - start;
            if (delta >= section.raw_size) {
                throw PeFormatError(std::string("RVA points to uninitialized section data: ") + what);
            }
            const auto offset = checked_add(section.raw_offset, delta, what);
            image.require(offset, 1, what);
            return offset;
        }
    }

    throw PeFormatError(std::string("RVA is not mapped by any PE section: ") + what);
}

PeArchitecture architecture_from_machine(std::uint16_t machine) noexcept {
    switch (machine) {
    case machine_i386: return PeArchitecture::x86;
    case machine_amd64: return PeArchitecture::x86_64;
    case machine_arm64: return PeArchitecture::arm64;
    default: return PeArchitecture::unknown;
    }
}

PeSubsystem subsystem_from_value(std::uint16_t value) noexcept {
    switch (value) {
    case 1: return PeSubsystem::native;
    case 2: return PeSubsystem::windows_gui;
    case 3: return PeSubsystem::windows_console;
    case 7: return PeSubsystem::posix_console;
    case 10: return PeSubsystem::efi_application;
    default: return PeSubsystem::unknown;
    }
}

} // namespace

PeImageInfo inspect_pe(const std::filesystem::path& file) {
    ImageBytes image(file);
    if (image.u16(0, "DOS signature") != 0x5a4d) {
        throw PeFormatError("file does not have an MZ DOS signature");
    }

    const auto pe_offset = image.u32(0x3c, "e_lfanew");
    image.require(pe_offset, 24, "PE and COFF headers");
    if (image.u32(pe_offset, "PE signature") != 0x00004550) {
        throw PeFormatError("MZ file does not contain a valid PE signature");
    }

    const auto coff = static_cast<std::uint64_t>(pe_offset) + 4;
    const auto machine = image.u16(coff, "COFF machine");
    const auto section_count = image.u16(coff + 2, "section count");
    const auto optional_size = image.u16(coff + 16, "optional-header size");
    const auto characteristics = image.u16(coff + 18, "COFF characteristics");
    if (section_count > 96) {
        throw PeFormatError("PE image declares more than 96 sections");
    }

    const auto optional = coff + 20;
    image.require(optional, optional_size, "optional header");
    const auto magic = image.u16(optional, "optional-header magic");
    PeKind kind;
    std::uint32_t directory_count_offset;
    std::uint32_t directory_table_offset;
    if (magic == optional_pe32) {
        kind = PeKind::pe32;
        directory_count_offset = 92;
        directory_table_offset = 96;
    } else if (magic == optional_pe32_plus) {
        kind = PeKind::pe32_plus;
        directory_count_offset = 108;
        directory_table_offset = 112;
    } else {
        throw PeFormatError("unsupported PE optional-header magic");
    }

    const auto architecture = architecture_from_machine(machine);
    if ((architecture == PeArchitecture::x86 && kind != PeKind::pe32) ||
        ((architecture == PeArchitecture::x86_64 || architecture == PeArchitecture::arm64) && kind != PeKind::pe32_plus)) {
        throw PeFormatError("COFF machine and optional-header bitness do not match");
    }

    if (optional_size < 70 || optional_size < directory_count_offset + 4) {
        throw PeFormatError("optional header is too short");
    }

    const auto entry_point = image.u32(optional + 16, "entry point RVA");
    const auto image_size = image.u32(optional + 56, "SizeOfImage");
    const auto size_of_headers = image.u32(optional + 60, "SizeOfHeaders");
    const auto subsystem = image.u16(optional + 68, "subsystem");
    const auto directory_count = image.u32(optional + directory_count_offset, "data-directory count");

    const auto section_table = optional + optional_size;
    image.require(section_table, static_cast<std::uint64_t>(section_count) * 40, "section table");
    std::vector<Section> sections;
    sections.reserve(section_count);
    for (std::uint16_t i = 0; i < section_count; ++i) {
        const auto offset = section_table + static_cast<std::uint64_t>(i) * 40;
        sections.push_back(Section{
            image.u32(offset + 12, "section virtual address"),
            image.u32(offset + 8, "section virtual size"),
            image.u32(offset + 20, "section raw offset"),
            image.u32(offset + 16, "section raw size")
        });
    }

    const auto directory_offset = optional + directory_table_offset;
    const auto read_directory = [&](std::uint32_t index) -> std::pair<std::uint32_t, std::uint32_t> {
        if (index >= directory_count || directory_offset + (static_cast<std::uint64_t>(index) + 1) * 8 > optional + optional_size) {
            return {0, 0};
        }
        const auto offset = directory_offset + static_cast<std::uint64_t>(index) * 8;
        return {image.u32(offset, "data-directory RVA"), image.u32(offset + 4, "data-directory size")};
    };

    PeImageInfo info;
    info.file = file;
    info.architecture = architecture;
    info.kind = kind;
    info.subsystem = subsystem_from_value(subsystem);
    info.image_size = image_size;
    info.entry_point_rva = entry_point;
    info.is_dll = (characteristics & 0x2000U) != 0;
    info.has_relocations = read_directory(relocation_directory_index).first != 0;

    const auto [import_rva, import_size] = read_directory(import_directory_index);
    if (import_rva != 0 && import_size != 0) {
        constexpr std::uint64_t max_import_descriptors = 4096;
        constexpr std::uint64_t max_import_symbols = 8192;
        const auto import_offset = rva_to_offset(image, import_rva, sections, size_of_headers, "import directory");
        const auto declared_descriptor_count = import_size / 20;
        if (declared_descriptor_count > max_import_descriptors) {
            throw PeFormatError("PE image imports more than 4096 modules");
        }
        const auto descriptor_count = declared_descriptor_count;
        std::uint64_t total_symbols = 0;
        for (std::uint64_t i = 0; i < descriptor_count; ++i) {
            const auto descriptor = import_offset + i * 20;
            image.require(descriptor, 20, "import descriptor");
            const auto original_thunk = image.u32(descriptor, "OriginalFirstThunk");
            const auto time_date_stamp = image.u32(descriptor + 4, "import timestamp");
            const auto forwarder_chain = image.u32(descriptor + 8, "import forwarder chain");
            const auto name_rva = image.u32(descriptor + 12, "import module name RVA");
            const auto first_thunk = image.u32(descriptor + 16, "FirstThunk");
            if (original_thunk == 0 && time_date_stamp == 0 && forwarder_chain == 0 && name_rva == 0 && first_thunk == 0) {
                break;
            }
            if (name_rva == 0) {
                throw PeFormatError("import descriptor has no module name");
            }
            const auto name_offset = rva_to_offset(image, name_rva, sections, size_of_headers, "import module name");
            auto module = image.c_string(name_offset, 260, "import module name");
            if (module.empty()) {
                throw PeFormatError("import descriptor contains an empty module name");
            }
            info.imports.push_back(module);

            const std::uint32_t lookup_rva = original_thunk != 0 ? original_thunk : first_thunk;
            if (lookup_rva == 0) {
                throw PeFormatError("import descriptor has no lookup or address table");
            }
            const std::uint64_t entry_width = kind == PeKind::pe32_plus ? 8U : 4U;
            const std::uint64_t ordinal_flag = kind == PeKind::pe32_plus
                ? UINT64_C(0x8000000000000000)
                : UINT64_C(0x80000000);
            bool terminated = false;
            for (std::uint64_t index = 0; index < max_import_symbols; ++index) {
                const auto slot_rva = static_cast<std::uint64_t>(lookup_rva) + index * entry_width;
                if (slot_rva > std::numeric_limits<std::uint32_t>::max()) {
                    throw PeFormatError("import thunk table RVA overflows 32 bits");
                }
                const auto slot_offset = rva_to_offset(
                    image, static_cast<std::uint32_t>(slot_rva), sections, size_of_headers, "import thunk"
                );
                const auto slot_end_rva = slot_rva + entry_width - 1U;
                if (slot_end_rva > std::numeric_limits<std::uint32_t>::max()) {
                    throw PeFormatError("import thunk entry crosses the PE RVA limit");
                }
                const auto slot_last_offset = rva_to_offset(
                    image, static_cast<std::uint32_t>(slot_end_rva), sections, size_of_headers, "import thunk entry"
                );
                if (slot_last_offset != slot_offset + entry_width - 1U) {
                    throw PeFormatError("import thunk entry is not stored contiguously in one PE section");
                }
                const std::uint64_t thunk = kind == PeKind::pe32_plus
                    ? image.u64(slot_offset, "PE32+ import thunk")
                    : image.u32(slot_offset, "PE32 import thunk");
                if (thunk == 0) {
                    terminated = true;
                    break;
                }
                if (++total_symbols > max_import_symbols) {
                    throw PeFormatError("PE image imports more than 8192 symbols");
                }

                PeImportSymbol imported;
                imported.module = module;
                imported.module_index = static_cast<std::uint32_t>(i);
                imported.thunk_index = static_cast<std::uint32_t>(index);
                if ((thunk & ordinal_flag) != 0) {
                    imported.by_ordinal = true;
                    imported.ordinal = static_cast<std::uint16_t>(thunk & UINT64_C(0xffff));
                    imported.name = "#" + std::to_string(imported.ordinal);
                } else {
                    if (thunk > std::numeric_limits<std::uint32_t>::max()) {
                        throw PeFormatError("import-by-name RVA is outside the PE32 RVA range");
                    }
                    const auto hint_name_offset = rva_to_offset(
                        image, static_cast<std::uint32_t>(thunk), sections, size_of_headers, "import-by-name"
                    );
                    image.require(hint_name_offset, 3, "import-by-name hint and symbol");
                    imported.name = image.c_string(hint_name_offset + 2U, 512, "import symbol name");
                    if (imported.name.empty()) {
                        throw PeFormatError("import-by-name entry contains an empty symbol name");
                    }
                }
                info.imported_symbols.push_back(std::move(imported));
            }
            if (!terminated) {
                throw PeFormatError("import thunk table has no terminator within the supported bound");
            }
        }
    }


    const auto [export_rva, export_size] = read_directory(export_directory_index);
    if (export_rva != 0 || export_size != 0) {
        if (export_rva == 0 || export_size < 40) {
            throw PeFormatError("export directory is incomplete");
        }

        const auto export_offset = rva_to_offset(
            image, export_rva, sections, size_of_headers, "export directory");
        image.require(export_offset, 40, "export directory");

        const auto ordinal_base = image.u32(export_offset + 16, "export ordinal base");
        const auto function_count = image.u32(export_offset + 20, "export function count");
        const auto name_count = image.u32(export_offset + 24, "export name count");
        const auto functions_rva = image.u32(export_offset + 28, "export address table RVA");
        const auto names_rva = image.u32(export_offset + 32, "export name table RVA");
        const auto ordinals_rva = image.u32(export_offset + 36, "export ordinal table RVA");

        if (function_count > max_export_entries || name_count > function_count
            || name_count > max_export_entries) {
            throw PeFormatError("export directory exceeds the supported symbol limit");
        }
        if ((function_count != 0 && functions_rva == 0)
            || (name_count != 0 && (names_rva == 0 || ordinals_rva == 0))) {
            throw PeFormatError("export directory contains a missing address table");
        }

        std::vector<PeExport> exports(function_count);
        for (std::uint32_t index = 0; index < function_count; ++index) {
            const auto entry_rva = static_cast<std::uint64_t>(functions_rva)
                + static_cast<std::uint64_t>(index) * 4;
            if (entry_rva > UINT32_MAX) {
                throw PeFormatError("export address table RVA overflows");
            }
            const auto entry_offset = rva_to_offset(
                image, static_cast<std::uint32_t>(entry_rva),
                sections, size_of_headers, "export address entry");
            const auto function_rva = image.u32(entry_offset, "export function RVA");
            if (function_rva == 0) continue;

            const auto ordinal = static_cast<std::uint64_t>(ordinal_base) + index;
            if (ordinal > UINT32_MAX) {
                throw PeFormatError("export ordinal overflows");
            }
            auto& symbol = exports[index];
            symbol.ordinal = static_cast<std::uint32_t>(ordinal);
            symbol.rva = function_rva;
            const auto export_end = static_cast<std::uint64_t>(export_rva) + export_size;
            symbol.forwarded = function_rva >= export_rva
                && static_cast<std::uint64_t>(function_rva) < export_end;
            if (symbol.forwarded) {
                const auto forwarder_offset = rva_to_offset(
                    image, function_rva, sections, size_of_headers, "forwarded export");
                symbol.forwarder = image.c_string(forwarder_offset, 260, "forwarded export");
                if (symbol.forwarder.empty()) {
                    throw PeFormatError("export forwarder has an empty target");
                }
            } else {
                (void)rva_to_offset(
                    image, function_rva, sections, size_of_headers, "export function");
            }
        }

        for (std::uint32_t index = 0; index < name_count; ++index) {
            const auto name_entry_rva = static_cast<std::uint64_t>(names_rva)
                + static_cast<std::uint64_t>(index) * 4;
            const auto ordinal_entry_rva = static_cast<std::uint64_t>(ordinals_rva)
                + static_cast<std::uint64_t>(index) * 2;
            if (name_entry_rva > UINT32_MAX || ordinal_entry_rva > UINT32_MAX) {
                throw PeFormatError("export name table RVA overflows");
            }
            const auto name_entry_offset = rva_to_offset(
                image, static_cast<std::uint32_t>(name_entry_rva),
                sections, size_of_headers, "export name entry");
            const auto ordinal_entry_offset = rva_to_offset(
                image, static_cast<std::uint32_t>(ordinal_entry_rva),
                sections, size_of_headers, "export ordinal entry");
            const auto name_rva = image.u32(name_entry_offset, "export name RVA");
            const auto function_index = image.u16(ordinal_entry_offset, "export name ordinal");
            if (function_index >= function_count) {
                throw PeFormatError("export name ordinal is outside the function table");
            }
            const auto name_offset = rva_to_offset(
                image, name_rva, sections, size_of_headers, "export symbol name");
            auto name = image.c_string(name_offset, 512, "export symbol name");
            if (name.empty()) {
                throw PeFormatError("export symbol name is empty");
            }
            auto& symbol = exports[function_index];
            if (symbol.rva == 0) {
                throw PeFormatError("named export refers to an empty function slot");
            }
            if (!symbol.name.empty()) {
                throw PeFormatError("multiple names for one export ordinal are not supported");
            }
            symbol.name = std::move(name);
        }

        for (auto& symbol : exports) {
            if (symbol.rva != 0) info.exports.push_back(std::move(symbol));
        }
    }

    std::sort(info.imports.begin(), info.imports.end());
    info.imports.erase(std::unique(info.imports.begin(), info.imports.end()), info.imports.end());
    std::sort(info.imported_symbols.begin(), info.imported_symbols.end(),
        [](const PeImportSymbol& left, const PeImportSymbol& right) {
            if (left.module_index != right.module_index) return left.module_index < right.module_index;
            return left.thunk_index < right.thunk_index;
        });
    return info;
}

const char* to_string(PeArchitecture architecture) noexcept {
    switch (architecture) {
    case PeArchitecture::x86: return "x86";
    case PeArchitecture::x86_64: return "x86_64";
    case PeArchitecture::arm64: return "arm64";
    default: return "unknown";
    }
}

const char* to_string(PeKind kind) noexcept {
    return kind == PeKind::pe32 ? "PE32" : "PE32+";
}

const char* to_string(PeSubsystem subsystem) noexcept {
    switch (subsystem) {
    case PeSubsystem::native: return "native";
    case PeSubsystem::windows_gui: return "windows-gui";
    case PeSubsystem::windows_console: return "windows-console";
    case PeSubsystem::posix_console: return "posix-console";
    case PeSubsystem::efi_application: return "efi-application";
    default: return "unknown";
    }
}

} // namespace duckos::compat
