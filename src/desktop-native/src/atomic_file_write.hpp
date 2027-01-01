#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace dak::io {
namespace detail {

inline std::atomic<std::uint64_t>& atomic_write_sequence() noexcept
{
    static std::atomic<std::uint64_t> sequence{0};
    return sequence;
}

#ifndef _WIN32

inline int directory_open_flags() noexcept
{
    int flags = O_RDONLY;
#ifdef O_DIRECTORY
    flags |= O_DIRECTORY;
#endif
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    return flags;
}

inline int open_parent_directory(
    const std::filesystem::path& directory,
    std::error_code& error
) noexcept
{
    int current_fd = ::open(directory.is_absolute() ? "/" : ".", directory_open_flags());
    if (current_fd < 0) {
        error = std::error_code(errno, std::generic_category());
        return -1;
    }

    try {
        const std::filesystem::path relative = directory.is_absolute()
            ? directory.relative_path()
            : directory;
        for (const auto& component : relative) {
            const std::string name = component.native();
            if (name.empty() || name == ".") {
                continue;
            }
            if (name == ".." || name.find('/') != std::string::npos) {
                (void)::close(current_fd);
                error = std::make_error_code(std::errc::permission_denied);
                return -1;
            }

            const int next_fd = ::openat(current_fd, name.c_str(), directory_open_flags());
            if (next_fd < 0) {
                const int saved_errno = errno;
                (void)::close(current_fd);
                error = std::error_code(saved_errno, std::generic_category());
                return -1;
            }
            (void)::close(current_fd);
            current_fd = next_fd;
        }
    } catch (...) {
        (void)::close(current_fd);
        error = std::make_error_code(std::errc::invalid_argument);
        return -1;
    }
    return current_fd;
}

inline bool write_all(int fd, const char* data, std::size_t size) noexcept
{
    std::size_t offset = 0;
    while (offset < size) {
        const std::size_t remaining = size - offset;
        const std::size_t chunk = remaining > 1024u * 1024u
            ? 1024u * 1024u
            : remaining;
        const ssize_t written = ::write(fd, data + offset, chunk);
        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (written == 0) {
            errno = EIO;
            return false;
        }
        offset += static_cast<std::size_t>(written);
    }
    return true;
}

#endif

} // namespace detail

/*
 * Replace exactly the requested regular file using a same-directory temporary.
 * POSIX builds walk every parent component with O_NOFOLLOW, reject ".." and
 * symlink/non-regular targets, use O_EXCL for the temporary, fsync the file,
 * renameat it into place and fsync the parent directory. New files are 0600;
 * an existing user's regular file keeps its permission bits.
 *
 * Windows uses CREATE_NEW, FlushFileBuffers and write-through replacement.
 * The path is an explicit operator choice; the helper does not guess intent.
 */
inline bool atomic_write(
    const std::filesystem::path& target,
    const std::string& bytes,
    std::error_code& error
) noexcept
{
    error.clear();
    try {
        const std::filesystem::path filename_path = target.filename();
        if (filename_path.empty() || filename_path == "." || filename_path == ".." ||
            filename_path.has_parent_path()) {
            error = std::make_error_code(std::errc::invalid_argument);
            return false;
        }

        std::filesystem::path directory = target.parent_path();
        if (directory.empty()) {
            directory = ".";
        }

#ifdef _WIN32
        for (const auto& component : directory) {
            if (component == "..") {
                error = std::make_error_code(std::errc::permission_denied);
                return false;
            }
        }
        const std::filesystem::path absolute_directory =
            std::filesystem::absolute(directory).lexically_normal();
        HANDLE directory_handle = ::CreateFileW(
            absolute_directory.c_str(),
            FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
            nullptr
        );
        if (directory_handle == INVALID_HANDLE_VALUE) {
            error = std::error_code(static_cast<int>(::GetLastError()), std::system_category());
            return false;
        }

        BY_HANDLE_FILE_INFORMATION directory_info{};
        const BOOL directory_info_ok =
            ::GetFileInformationByHandle(directory_handle, &directory_info);
        if (!directory_info_ok ||
            (directory_info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0u ||
            (directory_info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) {
            const DWORD code = directory_info_ok ? ERROR_ACCESS_DENIED : ::GetLastError();
            (void)::CloseHandle(directory_handle);
            error = std::error_code(static_cast<int>(code), std::system_category());
            return false;
        }

        const std::filesystem::path absolute_target = absolute_directory / filename_path;
        const std::uint64_t sequence =
            detail::atomic_write_sequence().fetch_add(1, std::memory_order_relaxed);
        const std::filesystem::path temporary_path = absolute_directory /
            (L".dak-atomic-" + std::to_wstring(::GetCurrentProcessId()) + L"-" +
             std::to_wstring(sequence) + L".tmp");

        const DWORD target_attributes = ::GetFileAttributesW(absolute_target.c_str());
        const bool target_exists = target_attributes != INVALID_FILE_ATTRIBUTES;
        if (target_exists &&
            ((target_attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u ||
             (target_attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u)) {
            (void)::CloseHandle(directory_handle);
            error = std::make_error_code(std::errc::permission_denied);
            return false;
        }
        if (!target_exists) {
            const DWORD code = ::GetLastError();
            if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) {
                (void)::CloseHandle(directory_handle);
                error = std::error_code(static_cast<int>(code), std::system_category());
                return false;
            }
        }

        HANDLE file = ::CreateFileW(
            temporary_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
            FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_WRITE_THROUGH | FILE_FLAG_OPEN_REPARSE_POINT,
            nullptr
        );
        if (file == INVALID_HANDLE_VALUE) {
            const DWORD code = ::GetLastError();
            (void)::CloseHandle(directory_handle);
            error = std::error_code(static_cast<int>(code), std::system_category());
            return false;
        }

        bool write_ok = true;
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            const std::size_t remaining = bytes.size() - offset;
            const DWORD chunk = remaining > static_cast<std::size_t>(MAXDWORD)
                ? MAXDWORD
                : static_cast<DWORD>(remaining);
            DWORD written = 0;
            if (!::WriteFile(file, bytes.data() + offset, chunk, &written, nullptr) ||
                written == 0) {
                write_ok = false;
                break;
            }
            offset += static_cast<std::size_t>(written);
        }
        if (write_ok && !::FlushFileBuffers(file)) {
            write_ok = false;
        }
        const DWORD write_error = write_ok ? ERROR_SUCCESS : ::GetLastError();
        (void)::CloseHandle(file);

        if (!write_ok) {
            (void)::DeleteFileW(temporary_path.c_str());
            (void)::CloseHandle(directory_handle);
            error = write_error != ERROR_SUCCESS
                ? std::error_code(static_cast<int>(write_error), std::system_category())
                : std::make_error_code(std::errc::io_error);
            return false;
        }

        BOOL committed = FALSE;
        if (target_exists) {
            committed = ::ReplaceFileW(
                absolute_target.c_str(), temporary_path.c_str(), nullptr,
                REPLACEFILE_WRITE_THROUGH, nullptr, nullptr
            );
            if (!committed && ::GetLastError() == ERROR_FILE_NOT_FOUND) {
                committed = ::MoveFileExW(
                    temporary_path.c_str(), absolute_target.c_str(), MOVEFILE_WRITE_THROUGH
                );
            }
        } else {
            committed = ::MoveFileExW(
                temporary_path.c_str(), absolute_target.c_str(), MOVEFILE_WRITE_THROUGH
            );
        }

        const DWORD commit_error = committed ? ERROR_SUCCESS : ::GetLastError();
        if (!committed) {
            (void)::DeleteFileW(temporary_path.c_str());
        }
        (void)::CloseHandle(directory_handle);
        if (!committed) {
            error = std::error_code(static_cast<int>(commit_error), std::system_category());
            return false;
        }
        return true;
#else
        const std::string filename = filename_path.native();
        if (filename.find('\\') != std::string::npos) {
            error = std::make_error_code(std::errc::invalid_argument);
            return false;
        }
        const int directory_fd = detail::open_parent_directory(directory, error);
        if (directory_fd < 0) {
            return false;
        }

        struct stat existing_info{};
        mode_t target_mode = static_cast<mode_t>(0600);
        if (::fstatat(directory_fd, filename.c_str(), &existing_info, AT_SYMLINK_NOFOLLOW) == 0) {
            if (!S_ISREG(existing_info.st_mode) || existing_info.st_uid != ::geteuid()) {
                (void)::close(directory_fd);
                error = std::make_error_code(std::errc::permission_denied);
                return false;
            }
            target_mode = static_cast<mode_t>(existing_info.st_mode & 0777);
        } else if (errno != ENOENT) {
            const int saved_errno = errno;
            (void)::close(directory_fd);
            error = std::error_code(saved_errno, std::generic_category());
            return false;
        }

        std::string temporary_name;
        int temporary_fd = -1;
        for (unsigned int attempt = 0; attempt < 64u; ++attempt) {
            const std::uint64_t sequence =
                detail::atomic_write_sequence().fetch_add(1, std::memory_order_relaxed);
            temporary_name = ".dak-atomic-" +
                std::to_string(static_cast<unsigned long long>(::getpid())) + "-" +
                std::to_string(static_cast<unsigned long long>(sequence)) + ".tmp";

            int flags = O_WRONLY | O_CREAT | O_EXCL;
#ifdef O_CLOEXEC
            flags |= O_CLOEXEC;
#endif
#ifdef O_NOFOLLOW
            flags |= O_NOFOLLOW;
#endif
            temporary_fd = ::openat(directory_fd, temporary_name.c_str(), flags, 0600);
            if (temporary_fd >= 0) {
                break;
            }
            if (errno != EEXIST) {
                const int saved_errno = errno;
                (void)::close(directory_fd);
                error = std::error_code(saved_errno, std::generic_category());
                return false;
            }
        }
        if (temporary_fd < 0) {
            (void)::close(directory_fd);
            error = std::make_error_code(std::errc::file_exists);
            return false;
        }

        bool success = detail::write_all(temporary_fd, bytes.data(), bytes.size());
        if (success && ::fchmod(temporary_fd, target_mode) != 0) {
            success = false;
        }
        if (success && ::fsync(temporary_fd) != 0) {
            success = false;
        }
        int saved_errno = success ? 0 : errno;
        if (::close(temporary_fd) != 0 && success) {
            success = false;
            saved_errno = errno;
        }

        if (success && ::renameat(
                directory_fd, temporary_name.c_str(), directory_fd, filename.c_str()
            ) != 0) {
            success = false;
            saved_errno = errno;
        }
        if (success && ::fsync(directory_fd) != 0) {
            success = false;
            saved_errno = errno;
        }
        if (!success) {
            (void)::unlinkat(directory_fd, temporary_name.c_str(), 0);
        }
        (void)::close(directory_fd);

        if (!success) {
            error = std::error_code(saved_errno != 0 ? saved_errno : EIO, std::generic_category());
            return false;
        }
        return true;
#endif
    } catch (const std::filesystem::filesystem_error& exception) {
        error = exception.code();
        return false;
    } catch (...) {
        error = std::make_error_code(std::errc::io_error);
        return false;
    }
}

} // namespace dak::io
