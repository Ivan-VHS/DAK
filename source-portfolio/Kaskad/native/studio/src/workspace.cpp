#include "kaskad_studio/studio_core.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <system_error>

namespace kaskad::studio {
namespace {

bool is_allowed_extension(const std::string &extension) noexcept
{
    static constexpr std::array<const char *, 41> allowed{{
        ".rpr", ".ka", ".md", ".markdown", ".json", ".jsonl",
        ".schema", ".c", ".h", ".cpp", ".hpp", ".cc", ".txt",
        ".yml", ".yaml", ".toml", ".cmake", ".sh", ".ps1",
        ".rs", ".asm", ".s", ".xml", ".csv", ".ini", ".bat",
        ".rc", ".plist", ".swift", ".m", ".mm", ".sql", ".html",
        ".css", ".py", ".js", ".ts", ".tsx", ".jsx", ".cxx", ".hxx"
    }};
    for (const char *candidate : allowed) if (extension == candidate) return true;
    return false;
}

} // namespace

bool is_ignored_directory(const std::string &name) noexcept
{
    static constexpr std::array<const char *, 15> ignored{{
        ".git", ".svn", ".hg", "build", "build-core", "target",
        "node_modules", ".venv", "venv", "__pycache__", "dist",
        ".cache", ".idea", ".vs", "vendor"
    }};
    return std::find_if(ignored.begin(), ignored.end(),
        [&name](const char *item) { return name == item; }) != ignored.end();
}

bool is_text_source_file(const std::filesystem::path &path) noexcept
{
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return is_allowed_extension(extension);
}

std::string path_to_utf8(const std::filesystem::path &path)
{
    const auto encoded = path.u8string();
    return std::string(encoded.begin(), encoded.end());
}

std::vector<FileEntry> enumerate_repository_files(
    const std::filesystem::path &root, std::size_t max_files, std::size_t max_depth)
{
    std::vector<FileEntry> files;
    std::error_code error;
    const auto absolute_root = std::filesystem::weakly_canonical(root, error);
    if (error || !std::filesystem::is_directory(absolute_root, error) || error) return files;

    std::filesystem::recursive_directory_iterator iterator(
        absolute_root, std::filesystem::directory_options::skip_permission_denied, error);
    const std::filesystem::recursive_directory_iterator end;
    for (; iterator != end && !error && files.size() < max_files; iterator.increment(error)) {
        const auto &entry = *iterator;
        const std::size_t depth = static_cast<std::size_t>(iterator.depth()) + 1u;
        std::error_code entry_error;

        if (entry.is_symlink(entry_error)) {
            if (entry.is_directory(entry_error)) iterator.disable_recursion_pending();
            continue;
        }
        if (entry.is_directory(entry_error)) {
            const std::string name = path_to_utf8(entry.path().filename());
            if (depth >= max_depth || is_ignored_directory(name)) iterator.disable_recursion_pending();
            continue;
        }
        if (entry_error || !entry.is_regular_file(entry_error) ||
            entry_error || !is_text_source_file(entry.path())) continue;

        const std::uintmax_t size = entry.file_size(entry_error);
        if (entry_error || size > 4u * 1024u * 1024u) continue;
        const auto relative = std::filesystem::relative(entry.path(), absolute_root, entry_error);
        if (entry_error) continue;
        files.push_back({entry.path(), path_to_utf8(relative), static_cast<std::uint64_t>(size)});
    }
    std::sort(files.begin(), files.end(),
        [](const FileEntry &left, const FileEntry &right) {
            return left.relative_path < right.relative_path;
        });
    return files;
}

} // namespace kaskad::studio
