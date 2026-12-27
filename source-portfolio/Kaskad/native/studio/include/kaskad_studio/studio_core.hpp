#ifndef KASKAD_STUDIO_CORE_HPP
#define KASKAD_STUDIO_CORE_HPP

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace kaskad::studio {

enum class BuildSystem { cmake, cargo };

struct Repository {
    const char *id;
    const char *name;
    const char *url;
    const char *description;
    BuildSystem build_system;
    bool has_native_cli;
};

struct FileEntry {
    std::filesystem::path absolute_path;
    std::string relative_path;
    std::uint64_t size_bytes;
};

struct SearchHit {
    std::string repository;
    std::string path;
    std::uint64_t line_number;
    std::string snippet;
};

const Repository *repository_catalog(std::size_t *count) noexcept;
const Repository *repository_by_id(const std::string &id) noexcept;
bool repository_catalog_valid() noexcept;
bool is_ignored_directory(const std::string &name) noexcept;
bool is_text_source_file(const std::filesystem::path &path) noexcept;
std::string path_to_utf8(const std::filesystem::path &path);

std::vector<FileEntry> enumerate_repository_files(
    const std::filesystem::path &root,
    std::size_t max_files = 12000u,
    std::size_t max_depth = 12u);

std::vector<SearchHit> search_repository_roots(
    const std::vector<std::pair<std::string, std::filesystem::path>> &roots,
    const std::string &query,
    std::size_t max_files = 5000u,
    std::size_t max_hits = 250u);

} // namespace kaskad::studio

#endif
