#include "plugin_manager.hpp"
#include "appguard.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cctype>
#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <regex>
#include <string_view>
#include <system_error>
#include <utility>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace ventu {
void registerBuiltinPlugins(PluginManager& manager);

namespace {
namespace fs = std::filesystem;
constexpr std::uintmax_t kMaxManifestBytes = 64u * 1024u;
constexpr std::size_t kMaxManifests = 256u;

void appguardAudit(const vee_finding *finding, void *context) {
    (void)context;
    if (finding == nullptr || finding->decision == VEEELZEVUL_ALLOW) return;
    const char *decision = finding->decision == VEEELZEVUL_DENY ? "deny" :
                           finding->decision == VEEELZEVUL_QUARANTINE ? "quarantine" : "degrade";
    std::clog << "[AppGuard] " << decision << " L" << finding->level_id
              << " rule=" << finding->rule_id << " object=" << finding->object_id
              << " reason=" << finding->reason << '\n';
}


std::string normalized(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (const unsigned char ch : value) {
        if (ch >= 'A' && ch <= 'Z') result.push_back(static_cast<char>(ch - 'A' + 'a'));
        else result.push_back(static_cast<char>(ch));
    }
    return result;
}

bool validId(const std::string& id) {
    vee_guard guard{};
    vee_guard_init(&guard, static_cast<std::size_t>(kMaxManifestBytes),
                   kMaxManifests, 80u, 1024u, appguardAudit, nullptr);
    if (vee_guard_check_identifier(&guard, 511u, "M-11", "plugin-id",
                                   id.c_str()) != VEEELZEVUL_ALLOW) return false;
    if (id.empty() || id.size() > 80u) return false;
    if (id.front() == '-' || id.back() == '-') return false;
    bool previousDash = false;
    return std::all_of(id.begin(), id.end(), [&](unsigned char ch) {
        const bool dash = ch == '-';
        const bool valid = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || dash;
        if (!valid || (dash && previousDash)) return false;
        previousDash = dash;
        return true;
    });
}

bool validVersion(const std::string& version) {
    static const std::regex pattern(
        R"rx(^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-[0-9A-Za-z.-]+)?(\+[0-9A-Za-z.-]+)?$)rx");
    return std::regex_match(version, pattern);
}

// The native core accepts the portable manifest's plain-string subset. Escaped JSON
// strings and executable entrypoints are intentionally not interpreted by this loader.

struct JsonSpan {
    std::size_t begin{};
    std::size_t end{};
};

void skipJsonWhitespace(const std::string& json, std::size_t& position) {
    while (position < json.size()
           && (json[position] == ' ' || json[position] == '\t'
               || json[position] == '\r' || json[position] == '\n'))
        ++position;
}

/* The portable plugin-manifest contract accepts plain UTF-8 strings only. */
bool readPlainJsonString(const std::string& json, std::size_t& position,
                         std::string* value = nullptr) {
    if (position >= json.size() || json[position] != '"') return false;
    const std::size_t begin = ++position;
    while (position < json.size()) {
        const unsigned char ch = static_cast<unsigned char>(json[position]);
        if (ch == '\\') return false;
        if (ch < 0x20u) return false;
        if (ch == '"') {
            if (value) *value = json.substr(begin, position - begin);
            ++position;
            return true;
        }
        ++position;
    }
    return false;
}

bool skipJsonString(const std::string& json, std::size_t& position) {
    if (position >= json.size() || json[position] != '"') return false;
    ++position;
    while (position < json.size()) {
        const unsigned char ch = static_cast<unsigned char>(json[position]);
        if (ch == '\\') {
            if (position + 1u >= json.size()) return false;
            position += 2u;
            continue;
        }
        if (ch == '"') {
            ++position;
            return true;
        }
        if (ch < 0x20u) return false;
        ++position;
    }
    return false;
}

bool skipJsonValue(const std::string& json, std::size_t& position) {
    skipJsonWhitespace(json, position);
    if (position >= json.size()) return false;
    if (json[position] == '"') return skipJsonString(json, position);
    if (json[position] == '{' || json[position] == '[') {
        std::vector<char> closers;
        closers.push_back(json[position] == '{' ? '}' : ']');
        ++position;
        while (!closers.empty()) {
            if (position >= json.size()) return false;
            const char ch = json[position];
            if (ch == '"') {
                if (!skipJsonString(json, position)) return false;
                continue;
            }
            if (ch == '{' || ch == '[') {
                if (closers.size() >= 32u) return false;
                closers.push_back(ch == '{' ? '}' : ']');
                ++position;
                continue;
            }
            if (ch == '}' || ch == ']') {
                if (closers.back() != ch) return false;
                closers.pop_back();
            }
            ++position;
        }
        return true;
    }
    const std::size_t begin = position;
    while (position < json.size()) {
        const char ch = json[position];
        if (ch == ',' || ch == '}' || ch == ']' || ch == ' '
            || ch == '\t' || ch == '\r' || ch == '\n')
            break;
        ++position;
    }
    return position > begin;
}

/* Locate a field in the current object only; nested keys never shadow it. */
std::optional<JsonSpan> topLevelJsonValue(const std::string& json,
                                          const std::string& wantedKey) {
    std::size_t position = 0u;
    std::vector<std::string> seenKeys;
    std::optional<JsonSpan> found;
    skipJsonWhitespace(json, position);
    if (position >= json.size() || json[position++] != '{') return std::nullopt;
    for (;;) {
        skipJsonWhitespace(json, position);
        if (position >= json.size()) return std::nullopt;
        if (json[position] == '}') {
            ++position;
            skipJsonWhitespace(json, position);
            return position == json.size() ? found : std::nullopt;
        }
        std::string key;
        if (!readPlainJsonString(json, position, &key)) return std::nullopt;
        if (std::find(seenKeys.begin(), seenKeys.end(), key) != seenKeys.end())
            return std::nullopt;
        seenKeys.push_back(key);
        skipJsonWhitespace(json, position);
        if (position >= json.size() || json[position++] != ':') return std::nullopt;
        skipJsonWhitespace(json, position);
        const std::size_t valueBegin = position;
        if (!skipJsonValue(json, position)) return std::nullopt;
        if (key == wantedKey) found = JsonSpan{valueBegin, position};
        skipJsonWhitespace(json, position);
        if (position >= json.size()) return std::nullopt;
        if (json[position] == ',') {
            ++position;
            continue;
        }
        if (json[position] == '}') {
            ++position;
            skipJsonWhitespace(json, position);
            return position == json.size() ? found : std::nullopt;
        }
        return std::nullopt;
    }
}

std::optional<unsigned int> jsonUnsignedInteger(const std::string& json,
                                                const std::string& key) {
    const auto span = topLevelJsonValue(json, key);
    if (!span || span->begin >= span->end) return std::nullopt;
    unsigned int value = 0u;
    const char* begin = json.data() + span->begin;
    const char* end = json.data() + span->end;
    const auto parsed = std::from_chars(begin, end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return std::nullopt;
    return value;
}

std::optional<std::string> jsonString(const std::string& json, const std::string& key) {
    const auto span = topLevelJsonValue(json, key);
    if (!span || span->begin >= span->end || json[span->begin] != '"')
        return std::nullopt;
    std::size_t position = span->begin;
    std::string value;
    if (!readPlainJsonString(json, position, &value) || position != span->end)
        return std::nullopt;
    return value;
}

std::vector<std::string> jsonStringArray(const std::string& json, const std::string& key) {
    const auto span = topLevelJsonValue(json, key);
    if (!span || span->begin >= span->end || json[span->begin] != '[') return {};
    std::size_t position = span->begin + 1u;
    std::vector<std::string> result;
    for (;;) {
        skipJsonWhitespace(json, position);
        if (position >= span->end) return {};
        if (json[position] == ']') {
            ++position;
            return position == span->end ? result : std::vector<std::string>{};
        }
        std::string item;
        if (!readPlainJsonString(json, position, &item)) return {};
        result.push_back(std::move(item));
        skipJsonWhitespace(json, position);
        if (position >= span->end) return {};
        if (json[position] == ',') {
            ++position;
            continue;
        }
        if (json[position] == ']') {
            ++position;
            return position == span->end ? result : std::vector<std::string>{};
        }
        return {};
    }
}

bool validVentuHost(const std::string& json) {
    const auto span = topLevelJsonValue(json, "host");
    if (!span || span->begin >= span->end || json[span->begin] != '{')
        return false;
    const std::string hostObject = json.substr(span->begin, span->end - span->begin);
    const auto hostId = jsonString(hostObject, "id");
    return hostId && *hostId == "ventu";
}

bool validUtf8(const std::string& value) {
    for (std::size_t index = 0u; index < value.size();) {
        const auto lead = static_cast<unsigned char>(value[index]);
        std::size_t width = 0u;
        if (lead <= 0x7Fu) width = 1u;
        else if (lead >= 0xC2u && lead <= 0xDFu) width = 2u;
        else if (lead >= 0xE0u && lead <= 0xEFu) width = 3u;
        else if (lead >= 0xF0u && lead <= 0xF4u) width = 4u;
        else return false;
        if (width > value.size() - index) return false;
        for (std::size_t offset = 1u; offset < width; ++offset) {
            const auto next = static_cast<unsigned char>(value[index + offset]);
            if ((next & 0xC0u) != 0x80u) return false;
            if (offset == 1u) {
                if (lead == 0xE0u && next < 0xA0u) return false;
                if (lead == 0xEDu && next > 0x9Fu) return false;
                if (lead == 0xF0u && next < 0x90u) return false;
                if (lead == 0xF4u && next > 0x8Fu) return false;
            }
        }
        index += width;
    }
    return true;
}

bool readFileBounded(const fs::path& path, std::string& output) {
    std::string candidate;
    candidate.reserve(static_cast<std::size_t>(kMaxManifestBytes));
#if defined(_WIN32)
    HANDLE handle = CreateFileW(
        path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION metadata{};
    LARGE_INTEGER fileSize{};
    bool valid = GetFileInformationByHandle(handle, &metadata) != 0
        && GetFileSizeEx(handle, &fileSize) != 0
        && GetFileType(handle) == FILE_TYPE_DISK
        && (metadata.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == 0u
        && fileSize.QuadPart >= 0
        && static_cast<unsigned long long>(fileSize.QuadPart) <= kMaxManifestBytes;
    if (valid) {
        char buffer[4096];
        for (;;) {
            DWORD count = 0u;
            if (!ReadFile(handle, buffer, static_cast<DWORD>(sizeof buffer), &count, nullptr)) {
                valid = false;
                break;
            }
            if (count == 0u) break;
            if (candidate.size() > kMaxManifestBytes - static_cast<std::uintmax_t>(count)) {
                valid = false;
                break;
            }
            candidate.append(buffer, static_cast<std::size_t>(count));
        }
    }
    CloseHandle(handle);
    if (!valid) return false;
#else
    struct stat metadata{};
    const int flags = O_RDONLY
#ifdef O_CLOEXEC
        | O_CLOEXEC
#endif
#ifdef O_NOFOLLOW
        | O_NOFOLLOW
#endif
#ifdef O_NONBLOCK
        | O_NONBLOCK
#endif
        ;
    const int descriptor = ::open(path.c_str(), flags);
    if (descriptor < 0) return false;
    bool valid = ::fstat(descriptor, &metadata) == 0
        && S_ISREG(metadata.st_mode)
        && metadata.st_size >= 0
        && static_cast<std::uintmax_t>(metadata.st_size) <= kMaxManifestBytes;
    if (valid) {
        char buffer[4096];
        for (;;) {
            const auto count = ::read(descriptor, buffer, sizeof buffer);
            if (count < 0) {
                if (errno == EINTR) continue;
                valid = false;
                break;
            }
            if (count == 0) break;
            const auto bytes = static_cast<std::size_t>(count);
            if (candidate.size() > kMaxManifestBytes - bytes) {
                valid = false;
                break;
            }
            candidate.append(buffer, bytes);
        }
    }
    ::close(descriptor);
    if (!valid) return false;
#endif
    if (!validUtf8(candidate)) return false;
    output.swap(candidate);
    return true;
}
} // namespace

PluginManager::PluginManager() {
    registerBuiltinPlugins(*this);
}

PluginManager::~PluginManager() {
    // Lifecycle callbacks may register plugins and reallocate entries_.
    for (std::size_t index = 0u; index < entries_.size(); ++index) {
        std::string id;
        PluginLifecycle shutdown;
        PluginContext context;
        try {
            if (!entries_[index].initialized) continue;
            id = entries_[index].descriptor.id;
            shutdown = entries_[index].onShutdown;
            context = entries_[index].lifecycleContext;
        } catch (...) {
            continue;
        }
        try {
            if (shutdown) shutdown(context);
        } catch (...) {
            // Destruction must remain noexcept; explicit shutdown exposes failures.
        }
        const auto key = normalized(id);
        const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
            return normalized(entry.descriptor.id) == key;
        });
        if (found != entries_.end()) {
            found->initialized = false;
            found->initializing = false;
            found->stopping = false;
        }
    }
}

bool PluginManager::registerPlugin(PluginDescriptor descriptor, PluginHandler handler,
                                   bool enabledByDefault, PluginLifecycle onInitialize,
                                   PluginLifecycle onShutdown) {
    if (!validId(descriptor.id) || descriptor.name.empty()
        || !validVersion(descriptor.version) || descriptor.apiVersion != kPluginApiVersion
        || descriptor.operation.empty() || !handler) return false;
    const std::string id = normalized(descriptor.id);
    const bool duplicate = std::any_of(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return normalized(entry.descriptor.id) == id
            || normalized(entry.descriptor.name) == normalized(descriptor.name);
    });
    if (duplicate) return false;
    descriptor.id = id;
    descriptor.source = descriptor.source.empty() ? "sdk" : descriptor.source;
    Entry entry;
    entry.descriptor = std::move(descriptor);
    entry.handler = std::move(handler);
    entry.onInitialize = std::move(onInitialize);
    entry.onShutdown = std::move(onShutdown);
    entry.enabled = enabledByDefault;
    entries_.push_back(std::move(entry));
    return true;
}

std::size_t PluginManager::discoverManifests(const fs::path& directory,
                                             std::vector<std::string>* diagnostics) {
    std::error_code ec;
    if (directory.empty() || !fs::is_directory(directory, ec) || ec) {
        if (diagnostics) diagnostics->push_back("plugin directory is unavailable: " + directory.string());
        return 0u;
    }

    std::vector<fs::path> manifests;
    fs::recursive_directory_iterator it(
        directory, fs::directory_options::skip_permission_denied, ec), end;
    while (!ec && it != end && manifests.size() < kMaxManifests) {
        const auto path = it->path();
        std::error_code itemError;
        if (it->is_symlink(itemError)) {
            if (it->is_directory(itemError)) it.disable_recursion_pending();
        } else if (!itemError && it->is_regular_file(itemError)
                   && path.filename() == "plugin.json") {
            manifests.push_back(path);
        }
        it.increment(ec);
        if (ec) ec.clear();
    }
    std::sort(manifests.begin(), manifests.end());

    std::size_t discovered = 0u;
    for (const auto& path : manifests) {
        std::string json;
        if (!readFileBounded(path, json)) {
            if (diagnostics) diagnostics->push_back("manifest unreadable or larger than 64 KiB: " + path.string());
            continue;
        }
        const auto schema = jsonString(json, "schema");
        const auto id = jsonString(json, "id");
        const auto name = jsonString(json, "name");
        const auto version = jsonString(json, "version");
        const auto domain = jsonString(json, "domain");
        const auto description = jsonString(json, "description");
        const auto entrypoint = jsonString(json, "entrypoint");
        const auto apiVersion = jsonUnsignedInteger(json, "api_version");
        const bool hostValid = validVentuHost(json);
        if (!schema || *schema != kPluginManifestSchema || !id || !name || !version
            || !domain || !description || !entrypoint || !hostValid || !apiVersion) {
            if (diagnostics) {
                diagnostics->push_back(
                    "manifest fields invalid schema=" + std::to_string(static_cast<bool>(schema))
                    + " id=" + std::to_string(static_cast<bool>(id))
                    + " name=" + std::to_string(static_cast<bool>(name))
                    + " version=" + std::to_string(static_cast<bool>(version))
                    + " domain=" + std::to_string(static_cast<bool>(domain))
                    + " description=" + std::to_string(static_cast<bool>(description))
                    + " entrypoint=" + std::to_string(static_cast<bool>(entrypoint))
                    + " host=" + std::to_string(hostValid)
                    + " api_version=" + std::to_string(static_cast<bool>(apiVersion))
                    + ": " + path.string());
            }
            continue;
        }
        const auto capabilities = jsonStringArray(json, "capabilities");
        if (!validId(*id) || name->empty() || domain->empty() || description->empty()
            || !validVersion(*version) || *apiVersion != kPluginApiVersion
            || capabilities.size() > 32u) {
            if (diagnostics) diagnostics->push_back("invalid ID, version, API or capabilities: " + path.string());
            continue;
        }
        const bool duplicate = std::any_of(entries_.begin(), entries_.end(), [&](const Entry& entry) {
            return normalized(entry.descriptor.id) == normalized(*id)
                || normalized(entry.descriptor.name) == normalized(*name);
        });
        if (duplicate) {
            if (diagnostics) diagnostics->push_back("duplicate plugin identity: " + *id);
            continue;
        }

        PluginDescriptor descriptor;
        descriptor.id = normalized(*id);
        descriptor.name = *name;
        descriptor.domain = *domain;
        descriptor.version = *version;
        descriptor.description = *description;
        descriptor.operation = "manifest-only";
        descriptor.capabilities = capabilities;
        descriptor.apiVersion = *apiVersion;
        descriptor.source = "manifest";
        descriptor.manifestPath = path.string();
        descriptor.entrypoint = *entrypoint;

        Entry entry;
        entry.descriptor = std::move(descriptor);
        entry.enabled = false;
        entries_.push_back(std::move(entry));
        ++discovered;
    }
    return discovered;
}

bool PluginManager::attachHandler(const std::string& idOrName, PluginHandler handler,
                                  PluginLifecycle onInitialize, PluginLifecycle onShutdown) {
    if (!handler) return false;
    const auto key = normalized(idOrName);
    const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return normalized(entry.descriptor.id) == key
            || normalized(entry.descriptor.name) == key;
    });
    if (found == entries_.end() || found->handler) return false;
    found->handler = std::move(handler);
    found->onInitialize = std::move(onInitialize);
    found->onShutdown = std::move(onShutdown);
    found->lastError.clear();
    return true;
}

bool PluginManager::hotSwapHandler(const std::string& idOrName, PluginHandler handler,
                                   PluginLifecycle onInitialize, PluginLifecycle onShutdown) {
    if (!handler) return false;
    const auto key = normalized(idOrName);
    const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return normalized(entry.descriptor.id) == key
            || normalized(entry.descriptor.name) == key;
    });
    // A running/initialised handler is never replaced underneath an active dispatch.
    if (found == entries_.end() || !found->handler || found->enabled || found->initialized)
        return false;
    found->handler = std::move(handler);
    found->onInitialize = std::move(onInitialize);
    found->onShutdown = std::move(onShutdown);
    found->lastError.clear();
    return true;
}

std::vector<PluginDescriptor> PluginManager::plugins() const {
    std::vector<PluginDescriptor> result;
    result.reserve(entries_.size());
    for (const auto& entry : entries_) result.push_back(entry.descriptor);
    return result;
}

std::vector<PluginStatus> PluginManager::statuses() const {
    std::vector<PluginStatus> result;
    result.reserve(entries_.size());
    for (const auto& entry : entries_) {
        result.push_back({
            entry.descriptor,
            entry.enabled,
            entry.initialized,
            static_cast<bool>(entry.handler),
            entry.lastError,
            entry.invocations,
            entry.successes,
            entry.failures,
            entry.deadlineExceeded,
            entry.lastDurationMs,
            entry.maxDurationMs,
            entry.lastExecutionId,
            entry.lastStatus,
        });
    }
    return result;
}

PluginHealth PluginManager::health() const noexcept {
    PluginHealth result;
    result.registered = entries_.size();
    result.ready = !entries_.empty();
    for (const auto& entry : entries_) {
        if (entry.enabled) ++result.enabled;
        if (entry.initialized) ++result.initialized;
        if (entry.handler) ++result.handlerAttached;
        if (entry.enabled && !entry.handler) result.ready = false;
    }
    return result;
}

const PluginDescriptor* PluginManager::find(const std::string& idOrName) const noexcept {
    const auto key = normalized(idOrName);
    const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return normalized(entry.descriptor.id) == key
            || normalized(entry.descriptor.name) == key;
    });
    return found == entries_.end() ? nullptr : &found->descriptor;
}

bool PluginManager::isEnabled(const std::string& idOrName) const noexcept {
    const auto key = normalized(idOrName);
    const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return normalized(entry.descriptor.id) == key
            || normalized(entry.descriptor.name) == key;
    });
    return found != entries_.end() && found->enabled;
}

bool PluginManager::shutdownPlugin(const std::string& idOrName) noexcept {
    std::string key;
    try {
        key = normalized(idOrName);
        auto findEntry = [&]() {
            return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
                return normalized(entry.descriptor.id) == key
                    || normalized(entry.descriptor.name) == key;
            });
        };
        auto found = findEntry();
        if (found == entries_.end()) return false;
        if (found->initializing || found->stopping) return false;
        if (!found->initialized) return true;

        const PluginLifecycle callback = found->onShutdown;
        const PluginContext callbackContext = found->lifecycleContext;
        found->stopping = true;
        try {
            if (callback) callback(callbackContext);
        } catch (const std::exception& error) {
            found = findEntry();
            if (found != entries_.end()) {
                found->stopping = false;
                found->lastError = error.what();
            }
            return false;
        } catch (...) {
            found = findEntry();
            if (found != entries_.end()) {
                found->stopping = false;
                found->lastError = "unknown shutdown exception";
            }
            return false;
        }

        // The callback may register another plugin and invalidate the vector iterator.
        found = findEntry();
        if (found == entries_.end()) return false;
        found->stopping = false;
        found->initialized = false;
        found->lifecycleContext = PluginContext{};
        found->lastError.clear();
        return true;
    } catch (...) {
        try {
            const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
                return normalized(entry.descriptor.id) == key
                    || normalized(entry.descriptor.name) == key;
            });
            if (found != entries_.end()) {
                found->stopping = false;
                found->lastError = "unknown shutdown failure";
            }
        } catch (...) {
            // Preserve the noexcept lifecycle boundary.
        }
        return false;
    }
}

bool PluginManager::setEnabled(const std::string& idOrName, bool enabled) noexcept {
    try {
        const auto key = normalized(idOrName);
        auto findEntry = [&]() {
            return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
                return normalized(entry.descriptor.id) == key
                    || normalized(entry.descriptor.name) == key;
            });
        };
        auto found = findEntry();
        if (found == entries_.end() || found->initializing || found->stopping) return false;
        if (enabled && !found->handler) return false;
        const std::string stableId = found->descriptor.id;
        if (!enabled && found->initialized && !shutdownPlugin(stableId)) return false;
        found = findEntry();
        if (found == entries_.end() || found->initializing || found->stopping) return false;
        found->enabled = enabled;
        return true;
    } catch (...) {
        return false;
    }
}

bool PluginManager::initializePlugin(const std::string& idOrName,
                                     const PluginContext& context) noexcept {
    std::string key;
    try {
        key = normalized(idOrName);
        auto findEntry = [&]() {
            return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
                return normalized(entry.descriptor.id) == key
                    || normalized(entry.descriptor.name) == key;
            });
        };
        auto found = findEntry();
        if (found == entries_.end() || !found->enabled || !found->handler
            || found->stopping || found->initializing) return false;
        if (found->initialized) return true;

        const PluginLifecycle initialize = found->onInitialize;
        const PluginContext callbackContext = context;
        found->lifecycleContext = callbackContext;
        found->initializing = true;
        if (initialize) initialize(callbackContext);

        found = findEntry();
        if (found == entries_.end()) return false;
        found->initializing = false;
        if (!found->enabled || !found->handler || found->stopping) {
            found->lastError = "plugin state changed during initialization";
            return false;
        }
        found->initialized = true;
        found->lastError.clear();
        return true;
    } catch (const std::exception& error) {
        try {
            const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
                return normalized(entry.descriptor.id) == key
                    || normalized(entry.descriptor.name) == key;
            });
            if (found != entries_.end()) {
                found->initializing = false;
                found->initialized = false;
                found->lastError = error.what();
            }
        } catch (...) {
            // Preserve the noexcept lifecycle boundary even if error reporting allocates.
        }
        return false;
    } catch (...) {
        try {
            const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
                return normalized(entry.descriptor.id) == key
                    || normalized(entry.descriptor.name) == key;
            });
            if (found != entries_.end()) {
                found->initializing = false;
                found->initialized = false;
                found->lastError = "unknown initialization exception";
            }
        } catch (...) {
            // Preserve the noexcept lifecycle boundary even if error reporting allocates.
        }
        return false;
    }
}

PluginResult PluginManager::execute(const std::string& idOrName,
                                    const PluginContext& context) {
    const auto started = std::chrono::steady_clock::now();
    const auto key = normalized(idOrName);
    auto findEntry = [&]() {
        return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
            return normalized(entry.descriptor.id) == key
                || normalized(entry.descriptor.name) == key;
        });
    };

    auto found = findEntry();
    if (found == entries_.end()) return {false, "Unknown plugin: " + idOrName, {}};
    const std::string stableId = found->descriptor.id;
    const std::string displayName = found->descriptor.name;
    const std::uint64_t nextInvocationNumber = found->invocations + 1u;
    if (!found->enabled) return {false, "Plugin is disabled: " + displayName, {}};
    if (!found->handler) {
        return {false, "Plugin is discovered but has no reviewed SDK handler: " + displayName, {}};
    }
    if (context.executionPolicy.maxEstimatedOutputBytes == 0u ||
        context.executionPolicy.softDeadlineMs == 0u) {
        return {false, "Plugin execution policy must define positive output and time budgets: "
                       + displayName, {}};
    }
    if (!found->initialized && !initializePlugin(stableId, context)) {
        found = findEntry();
        const std::string detail = found != entries_.end() ? found->lastError : std::string{};
        return {false, "Plugin initialization failed: " + displayName, {detail}};
    }

    // A lifecycle callback may have reallocated entries_; retain only stable copies.
    found = findEntry();
    if (found == entries_.end() || !found->enabled || !found->initialized || !found->handler) {
        return {false, "Plugin state changed before dispatch: " + displayName, {}};
    }
    PluginHandler handler = found->handler;

    PluginResult result;
    try {
        result = handler(context);
    } catch (const std::exception& error) {
        result.success = false;
        result.summary = "Plugin failed: " + displayName + ": " + error.what();
        result.details.push_back(error.what());
    } catch (...) {
        result.success = false;
        result.summary = "Plugin failed with an unknown exception: " + displayName;
        result.details.push_back("unknown handler exception");
    }

    const auto elapsed = std::chrono::steady_clock::now() - started;
    const auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
    result.durationMs = duration < 0 ? 0u : static_cast<std::uint64_t>(duration);
    if (result.executionId.empty()) {
        result.executionId = context.correlationId.empty()
            ? stableId + ":" + std::to_string(nextInvocationNumber)
            : context.correlationId;
    }
    if (result.estimatedOutputBytes == 0u) {
        std::uint64_t estimate = static_cast<std::uint64_t>(result.summary.size());
        for (const auto& detail : result.details) {
            const auto bytes = static_cast<std::uint64_t>(detail.size());
            estimate = bytes > UINT64_MAX - estimate ? UINT64_MAX : estimate + bytes;
        }
        result.estimatedOutputBytes = estimate;
    }

    if (result.estimatedOutputBytes > context.executionPolicy.maxEstimatedOutputBytes) {
        result.success = false;
        result.summary = "Plugin output budget exceeded: " + displayName;
        result.details.push_back("estimated output bytes exceed the configured maximum");
    }
    result.deadlineExceeded = result.durationMs > context.executionPolicy.softDeadlineMs;
    if (result.deadlineExceeded) {
        result.details.push_back("soft execution deadline exceeded; execution was observed, not forcibly cancelled");
    }

    // Re-find after the handler: callbacks are allowed to register plugins and
    // may have invalidated every vector iterator/reference held before dispatch.
    found = findEntry();
    if (found != entries_.end()) {
        ++found->invocations;
        if (result.success) ++found->successes;
        else ++found->failures;
        if (result.deadlineExceeded) ++found->deadlineExceeded;
        found->lastDurationMs = result.durationMs;
        found->maxDurationMs = std::max(found->maxDurationMs, result.durationMs);
        found->lastExecutionId = result.executionId;
        found->lastStatus = result.deadlineExceeded ? "deadline_exceeded"
            : (result.success ? "succeeded" : "failed");
        if (result.success) found->lastError.clear();
        else found->lastError = result.summary;
    }
    return result;
}

} // namespace ventu
