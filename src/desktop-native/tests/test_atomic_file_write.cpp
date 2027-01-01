#include "atomic_file_write.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

static std::string read_file(const fs::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    return std::string(
        std::istreambuf_iterator<char>(stream),
        std::istreambuf_iterator<char>()
    );
}

int main()
{
    std::error_code error;
    const fs::path root = fs::temp_directory_path() / "dak-atomic-write-contract";
    fs::remove_all(root, error);
    error.clear();
    fs::create_directories(root, error);
    assert(!error);

    const fs::path target = root / "settings.json";
    assert(dak::io::atomic_write(target, "{\"version\":1}", error));
    assert(!error);
    assert(read_file(target) == "{\"version\":1}");

    assert(dak::io::atomic_write(target, "{\"version\":2}", error));
    assert(!error);
    assert(read_file(target) == "{\"version\":2}");

    const fs::path directory_target = root / "directory";
    fs::create_directory(directory_target, error);
    assert(!error);
    assert(!dak::io::atomic_write(directory_target, "no", error));
    assert(static_cast<bool>(error));

    const fs::path traversal_target = root / ".." / "outside.json";
    assert(!dak::io::atomic_write(traversal_target, "no", error));
    assert(static_cast<bool>(error));

#ifndef _WIN32
    const fs::path symlink_target = root / "settings-link.json";
    fs::create_symlink(target, symlink_target, error);
    if (!error) {
        assert(!dak::io::atomic_write(symlink_target, "must not follow", error));
        assert(static_cast<bool>(error));
        assert(read_file(target) == "{\"version\":2}");
    }

    const fs::path directory_link = root / "directory-link";
    fs::create_directory_symlink(root, directory_link, error);
    if (!error) {
        assert(!dak::io::atomic_write(directory_link / "other.json", "no", error));
        assert(static_cast<bool>(error));
    }
#endif

    fs::remove_all(root, error);
    std::cout << "atomic file write security: PASS\n";
    return 0;
}
