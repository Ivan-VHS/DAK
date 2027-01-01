#include <jni.h>

#include <memento/rift.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::mutex g_store_mutex;

void throw_state_error(JNIEnv *env, const char *message)
{
    jclass exception = env->FindClass("java/lang/IllegalStateException");
    if (exception != nullptr) {
        env->ThrowNew(exception, message);
    }
}

void append_utf8(std::string &output, uint32_t codepoint)
{
    if (codepoint <= 0x7fu) {
        output.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7ffu) {
        output.push_back(static_cast<char>(0xc0u | (codepoint >> 6u)));
        output.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
    } else if (codepoint <= 0xffffu) {
        output.push_back(static_cast<char>(0xe0u | (codepoint >> 12u)));
        output.push_back(static_cast<char>(0x80u | ((codepoint >> 6u) & 0x3fu)));
        output.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
    } else {
        output.push_back(static_cast<char>(0xf0u | (codepoint >> 18u)));
        output.push_back(static_cast<char>(0x80u | ((codepoint >> 12u) & 0x3fu)));
        output.push_back(static_cast<char>(0x80u | ((codepoint >> 6u) & 0x3fu)));
        output.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
    }
}

bool from_java_string(JNIEnv *env, jstring value, std::string *output)
{
    if (value == nullptr || output == nullptr) {
        return false;
    }

    const jsize length = env->GetStringLength(value);
    const jchar *characters = env->GetStringChars(value, nullptr);
    if (characters == nullptr) {
        return false;
    }

    output->clear();
    output->reserve(static_cast<size_t>(length) * 3u);
    bool valid = true;
    for (jsize index = 0; index < length; ++index) {
        uint32_t codepoint = static_cast<uint32_t>(characters[index]);
        if (codepoint == 0u) {
            valid = false;
            break;
        }
        if (codepoint >= 0xd800u && codepoint <= 0xdbffu) {
            if (index + 1 >= length) {
                valid = false;
                break;
            }
            const uint32_t low = static_cast<uint32_t>(characters[index + 1]);
            if (low < 0xdc00u || low > 0xdfffu) {
                valid = false;
                break;
            }
            codepoint = 0x10000u +
                ((codepoint - 0xd800u) << 10u) + (low - 0xdc00u);
            ++index;
        } else if (codepoint >= 0xdc00u && codepoint <= 0xdfffu) {
            valid = false;
            break;
        }
        append_utf8(*output, codepoint);
    }

    env->ReleaseStringChars(value, characters);
    if (!valid) {
        output->clear();
    }
    return valid;
}

jstring to_java_string(JNIEnv *env, const std::string &input)
{
    std::vector<jchar> output;
    output.reserve(input.size());
    size_t index = 0u;

    while (index < input.size()) {
        const auto first = static_cast<uint8_t>(input[index]);
        uint32_t codepoint = 0u;
        size_t width = 0u;

        if (first <= 0x7fu) {
            codepoint = first;
            width = 1u;
        } else if ((first & 0xe0u) == 0xc0u) {
            codepoint = static_cast<uint32_t>(first & 0x1fu);
            width = 2u;
        } else if ((first & 0xf0u) == 0xe0u) {
            codepoint = static_cast<uint32_t>(first & 0x0fu);
            width = 3u;
        } else if ((first & 0xf8u) == 0xf0u) {
            codepoint = static_cast<uint32_t>(first & 0x07u);
            width = 4u;
        } else {
            throw_state_error(env, "MEMENTO_INVALID_UTF8_OUTPUT");
            return nullptr;
        }

        if (index + width > input.size()) {
            throw_state_error(env, "MEMENTO_INVALID_UTF8_OUTPUT");
            return nullptr;
        }
        for (size_t offset = 1u; offset < width; ++offset) {
            const auto continuation = static_cast<uint8_t>(input[index + offset]);
            if ((continuation & 0xc0u) != 0x80u) {
                throw_state_error(env, "MEMENTO_INVALID_UTF8_OUTPUT");
                return nullptr;
            }
            codepoint = (codepoint << 6u) | static_cast<uint32_t>(continuation & 0x3fu);
        }
        if ((width == 2u && codepoint < 0x80u) ||
            (width == 3u && codepoint < 0x800u) ||
            (width == 4u && codepoint < 0x10000u) ||
            codepoint > 0x10ffffu ||
            (codepoint >= 0xd800u && codepoint <= 0xdfffu)) {
            throw_state_error(env, "MEMENTO_INVALID_UTF8_OUTPUT");
            return nullptr;
        }

        if (codepoint <= 0xffffu) {
            output.push_back(static_cast<jchar>(codepoint));
        } else {
            const uint32_t supplementary = codepoint - 0x10000u;
            output.push_back(static_cast<jchar>(0xd800u + (supplementary >> 10u)));
            output.push_back(static_cast<jchar>(0xdc00u + (supplementary & 0x3ffu)));
        }
        index += width;
    }

    return env->NewString(output.data(), static_cast<jsize>(output.size()));
}

bool copy_to_field(char *target, size_t capacity, const std::string &value)
{
    if (target == nullptr || capacity == 0u || value.empty() ||
        value.size() >= capacity) {
        return false;
    }
    std::memcpy(target, value.data(), value.size());
    target[value.size()] = '\0';
    return true;
}

void append_json_string(std::ostringstream &json, const char *value)
{
    json << '"';
    if (value != nullptr) {
        const auto *cursor = reinterpret_cast<const unsigned char *>(value);
        while (*cursor != 0u) {
            const unsigned char character = *cursor++;
            switch (character) {
            case '"': json << "\\\""; break;
            case '\\': json << "\\\\"; break;
            case '\b': json << "\\b"; break;
            case '\f': json << "\\f"; break;
            case '\n': json << "\\n"; break;
            case '\r': json << "\\r"; break;
            case '\t': json << "\\t"; break;
            default:
                if (character < 0x20u) {
                    static constexpr char hex[] = "0123456789abcdef";
                    json << "\\u00" << hex[character >> 4u] << hex[character & 0x0fu];
                } else {
                    json << static_cast<char>(character);
                }
                break;
            }
        }
    }
    json << '"';
}

rift_result load_workspace(const std::string &path, rift_workspace *workspace)
{
    if (workspace == nullptr || path.empty() || path.size() >= 500u) {
        return RIFT_INVALID_ARGUMENT;
    }

    FILE *probe = std::fopen(path.c_str(), "rb");
    if (probe == nullptr) {
        if (errno == ENOENT) {
            rift_workspace_init(workspace);
            return RIFT_OK;
        }
        return RIFT_IO_ERROR;
    }
    (void)std::fclose(probe);
    return rift_workspace_load(path.c_str(), workspace);
}

rift_result save_workspace(const std::string &path, const rift_workspace *workspace)
{
    if (path.empty() || path.size() >= 500u) {
        return RIFT_INVALID_ARGUMENT;
    }
    const std::string stale_temporary = path + ".tmp";
    (void)std::remove(stale_temporary.c_str());
    return rift_workspace_save(path.c_str(), workspace);
}

std::string serialize_workspace(const rift_workspace &workspace)
{
    std::ostringstream json;
    json << "{\"revision\":" << workspace.revision << ",\"items\":[";
    for (size_t index = 0u; index < workspace.count; ++index) {
        if (index != 0u) {
            json << ',';
        }
        const rift_sticker &item = workspace.stickers[index];
        json << "{\"id\":";
        append_json_string(json, item.id);
        json << ",\"title\":";
        append_json_string(json, item.title);
        json << ",\"body\":";
        append_json_string(json, item.body);
        json << ",\"type\":" << static_cast<unsigned>(item.type)
             << ",\"status\":" << static_cast<unsigned>(item.status)
             << ",\"priority\":" << item.priority
             << ",\"createdMs\":" << item.created_ms
             << ",\"updatedMs\":" << item.updated_ms
             << ",\"dueEpochMs\":" << item.due_epoch_ms << '}';
    }
    json << "]}";
    return json.str();
}

} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_org_ivanvhs_dakanthem_NativeMementoPocket_nativeList(
    JNIEnv *env, jobject, jstring java_path)
{
    std::string path;
    if (!from_java_string(env, java_path, &path)) {
        throw_state_error(env, "MEMENTO_INVALID_STORE_PATH");
        return nullptr;
    }

    std::lock_guard<std::mutex> lock(g_store_mutex);
    rift_workspace workspace{};
    const rift_result result = load_workspace(path, &workspace);
    if (result != RIFT_OK) {
        throw_state_error(env, rift_result_name(result));
        return nullptr;
    }
    return to_java_string(env, serialize_workspace(workspace));
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeMementoPocket_nativeCreate(
    JNIEnv *env, jobject, jstring java_path, jstring java_id,
    jstring java_title, jstring java_body, jint type, jint priority,
    jlong due_epoch_ms, jlong now_ms)
{
    std::string path;
    std::string id;
    std::string title;
    std::string body;
    if (!from_java_string(env, java_path, &path) ||
        !from_java_string(env, java_id, &id) ||
        !from_java_string(env, java_title, &title) ||
        !from_java_string(env, java_body, &body) ||
        type < 0 || type > 2 || priority < 0 || priority > 10 ||
        due_epoch_ms < 0 || now_ms <= 0) {
        return static_cast<jint>(RIFT_INVALID_ARGUMENT);
    }

    std::lock_guard<std::mutex> lock(g_store_mutex);
    rift_workspace workspace{};
    rift_result result = load_workspace(path, &workspace);
    if (result != RIFT_OK) {
        return static_cast<jint>(result);
    }

    rift_sticker sticker{};
    if (!copy_to_field(sticker.id, sizeof(sticker.id), id) ||
        !copy_to_field(sticker.title, sizeof(sticker.title), title) ||
        (!body.empty() && body.size() >= sizeof(sticker.body))) {
        return static_cast<jint>(RIFT_INVALID_STICKER);
    }
    if (!body.empty()) {
        std::memcpy(sticker.body, body.data(), body.size());
        sticker.body[body.size()] = '\0';
    }
    sticker.type = static_cast<uint8_t>(type);
    sticker.status = static_cast<uint8_t>(RIFT_STATUS_ACTIVE);
    sticker.priority = static_cast<int>(priority);
    sticker.created_ms = static_cast<uint64_t>(now_ms);
    sticker.updated_ms = static_cast<uint64_t>(now_ms);
    sticker.due_epoch_ms = static_cast<uint64_t>(due_epoch_ms);
    sticker.mass = 1.0;

    result = rift_workspace_add(&workspace, &sticker);
    if (result != RIFT_OK) {
        return static_cast<jint>(result);
    }
    return static_cast<jint>(save_workspace(path, &workspace));
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeMementoPocket_nativeTransition(
    JNIEnv *env, jobject, jstring java_path, jstring java_id,
    jint target_status, jlong now_ms)
{
    std::string path;
    std::string id;
    if (!from_java_string(env, java_path, &path) ||
        !from_java_string(env, java_id, &id) ||
        target_status < 0 || target_status > 2 || now_ms <= 0) {
        return static_cast<jint>(RIFT_INVALID_ARGUMENT);
    }

    std::lock_guard<std::mutex> lock(g_store_mutex);
    rift_workspace workspace{};
    rift_result result = load_workspace(path, &workspace);
    if (result != RIFT_OK) {
        return static_cast<jint>(result);
    }
    result = rift_workspace_transition(
        &workspace,
        id.c_str(),
        static_cast<rift_status>(target_status),
        static_cast<uint64_t>(now_ms));
    if (result != RIFT_OK) {
        return static_cast<jint>(result);
    }
    return static_cast<jint>(save_workspace(path, &workspace));
}
