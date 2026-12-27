#ifdef NDEBUG
#undef NDEBUG
#endif

#include "kaskad_studio/studio_core.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

int main()
{
    using namespace kaskad::studio;
    namespace fs = std::filesystem;

    std::size_t count = 0u;
    const Repository *catalog = repository_catalog(&count);
    assert(catalog != nullptr && repository_catalog_valid() && count == 8u);
    assert(repository_by_id("Kaskad") != nullptr);
    assert(repository_by_id("Reaper") != nullptr);
    assert(repository_by_id("missing") == nullptr);
    assert(is_ignored_directory(".git"));
    assert(is_ignored_directory("node_modules"));
    assert(!is_ignored_directory("docs"));
    assert(is_text_source_file(fs::path("claim_registry.json")));
    assert(is_text_source_file(fs::path("proof.rpr")));
    assert(!is_text_source_file(fs::path("diagram.png")));

    const fs::path root = fs::temp_directory_path() / "kaskad-studio-core-test";
    std::error_code error;
    fs::remove_all(root, error);
    fs::create_directories(root / "docs", error);
    fs::create_directories(root / ".git", error);
    fs::create_directories(root / "build", error);
    assert(!error);
    {
        std::ofstream source(root / "docs" / "claim.md", std::ios::binary);
        source << "# Kaskad claim\nA claim has a status and source reference.\n";
    }
    {
        std::ofstream ignored(root / ".git" / "config", std::ios::binary);
        ignored << "ignored";
    }
    {
        std::ofstream ignored(root / "build" / "output.rpr", std::ios::binary);
        ignored << "ignored";
    }
    {
        std::ofstream binary(root / "diagram.png", std::ios::binary);
        binary << "not a source";
    }

    const auto files = enumerate_repository_files(root, 100u, 8u);
    assert(files.size() == 1u);
    assert(files.front().relative_path == "docs/claim.md");

    const auto hits = search_repository_roots({{"Kaskad", root}}, "status", 100u, 20u);
    assert(hits.size() == 1u);
    assert(hits.front().repository == "Kaskad");
    assert(hits.front().path == "docs/claim.md");
    assert(hits.front().line_number == 2u);
    assert(hits.front().snippet.find("status") != std::string::npos);

    const auto bounded_hits = search_repository_roots({{"Kaskad", root}}, "status", 100u, 0u);
    assert(bounded_hits.empty());
    fs::remove_all(root, error);
    assert(!error);
    return 0;
}
