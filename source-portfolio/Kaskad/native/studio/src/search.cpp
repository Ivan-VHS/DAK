#include "kaskad_studio/studio_core.hpp"
#include "kaskad/research_search.h"

#include <array>

namespace kaskad::studio {

std::vector<SearchHit> search_repository_roots(
    const std::vector<std::pair<std::string, std::filesystem::path>> &roots,
    const std::string &query, std::size_t max_files, std::size_t max_hits)
{
    std::vector<SearchHit> results;
    if (query.empty() || query.size() >= KASKAD_SEARCH_QUERY_CAP ||
        max_files == 0u || max_hits == 0u) return results;

    std::size_t scanned_files = 0u;
    std::array<kaskad_search_hit, 8> file_hits{};
    for (const auto &repository : roots) {
        if (scanned_files >= max_files || results.size() >= max_hits) break;
        const auto files = enumerate_repository_files(repository.second, max_files - scanned_files);
        for (const FileEntry &file : files) {
            if (scanned_files >= max_files || results.size() >= max_hits) return results;
            ++scanned_files;
            const std::string path = path_to_utf8(file.absolute_path);
            if (path.empty() || path.size() >= KASKAD_SEARCH_PATH_CAP) continue;

            kaskad_search_summary summary{};
            std::array<char, 256> error{};
            const auto status = kaskad_search_file(path.c_str(), query.c_str(),
                file_hits.data(), file_hits.size(), &summary, error.data(), error.size());
            if (status != KASKAD_SEARCH_OK && status != KASKAD_SEARCH_BUFFER_TOO_SMALL) continue;

            for (std::size_t index = 0u;
                 index < summary.stored_hits && results.size() < max_hits; ++index) {
                const auto &hit = file_hits[index];
                results.push_back({repository.first, file.relative_path,
                                   hit.line_number, hit.snippet});
            }
        }
    }
    return results;
}

} // namespace kaskad::studio
