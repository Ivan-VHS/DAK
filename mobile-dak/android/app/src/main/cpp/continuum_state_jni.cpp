#include <jni.h>

#include <dak/continuum_state.h>
#include <dak/repository_adapters.h>
#include <dak/ventusample_adapter.h>

#include <cstdint>
#include <limits>

namespace {

dak_global_state_store *store_from_handle(jlong handle)
{
    if (handle == 0) {
        return nullptr;
    }
    return reinterpret_cast<dak_global_state_store *>(static_cast<uintptr_t>(handle));
}

jlong handle_from_store(dak_global_state_store *store)
{
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(store));
}

void throw_state_error(JNIEnv *env, const char *message)
{
    jclass exception = env->FindClass("java/lang/IllegalStateException");
    if (exception != nullptr) {
        env->ThrowNew(exception, message);
    }
}

} // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeCreateState(
    JNIEnv *, jobject, jlong session_epoch)
{
    if (session_epoch <= 0) {
        return 0;
    }
    return handle_from_store(dak_global_state_create(static_cast<uint64_t>(session_epoch)));
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeDestroyState(
    JNIEnv *env, jobject, jlong handle)
{
    dak_global_state_store *store = store_from_handle(handle);
    if (store == nullptr) {
        return;
    }
    dak_global_state_destroy(store);
    (void)env;
}

extern "C" JNIEXPORT jobject JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeAcquireView(
    JNIEnv *env, jobject, jlong handle)
{
    dak_global_state_store *store = store_from_handle(handle);
    dak_global_state_view view{};
    if (store == nullptr ||
        dak_global_state_acquire(store, &view) != DAK_CONTINUUM_OK) {
        throw_state_error(env, "DAK_CONTINUUM_VIEW_UNAVAILABLE");
        return nullptr;
    }

    jobject buffer = env->NewDirectByteBuffer(
        const_cast<dak_global_state_v1 *>(view.snapshot),
        static_cast<jlong>(view.snapshot->struct_size));
    if (buffer == nullptr) {
        (void)dak_global_state_release(&view);
        return nullptr;
    }
    return buffer;
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeReleaseView(
    JNIEnv *env, jobject, jlong handle, jobject buffer)
{
    dak_global_state_store *store = store_from_handle(handle);
    const auto *snapshot = static_cast<const dak_global_state_v1 *>(
        env->GetDirectBufferAddress(buffer));
    if (store == nullptr || snapshot == nullptr ||
        dak_global_state_release_snapshot(store, snapshot) != DAK_CONTINUUM_OK) {
        throw_state_error(env, "DAK_CONTINUUM_VIEW_RELEASE_FAILED");
    }
}

extern "C" JNIEXPORT jlongArray JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeEvaluateK3Integer(
    JNIEnv *env, jobject, jlong handle, jstring canonical_word, jlong timestamp_ns)
{
    dak_global_state_store *store = store_from_handle(handle);
    if (store == nullptr || canonical_word == nullptr) {
        throw_state_error(env, "DAK_CONTINUUM_K3_INVALID_ARGUMENT");
        return nullptr;
    }

    const char *word = env->GetStringUTFChars(canonical_word, nullptr);
    if (word == nullptr) {
        return nullptr;
    }

    int64_t value = 0;
    const uint64_t timestamp = timestamp_ns > 0
        ? static_cast<uint64_t>(timestamp_ns)
        : UINT64_C(0);
    const dak_continuum_result status =
        dak_continuum_evaluate_k3_integer(store, word, timestamp, &value);
    env->ReleaseStringUTFChars(canonical_word, word);

    if (status != DAK_CONTINUUM_OK) {
        jclass exception = env->FindClass(
            status == DAK_CONTINUUM_OUT_OF_RANGE
                ? "java/lang/ArithmeticException"
                : "java/lang/IllegalArgumentException");
        if (exception != nullptr) {
            env->ThrowNew(exception, "K3 input is non-canonical or outside signed int64");
        }
        return nullptr;
    }

    const jlong result_values[2] = {
        static_cast<jlong>(value),
        static_cast<jlong>(dak_k3_depth_i64(value))
    };
    jlongArray result = env->NewLongArray(2);
    if (result == nullptr) {
        return nullptr;
    }
    env->SetLongArrayRegion(result, 0, 2, result_values);
    return result;
}


extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeEvaluateReaperI64(
    JNIEnv *env, jobject, jlong handle, jstring expression, jlong timestamp_ns)
{
    dak_global_state_store *store = store_from_handle(handle);
    if (store == nullptr || expression == nullptr) {
        throw_state_error(env, "DAK_CONTINUUM_REAPER_INVALID_ARGUMENT");
        return 0;
    }

    const jsize source_bytes = env->GetStringUTFLength(expression);
    if (source_bytes <= 0 || source_bytes > 4096) {
        jclass exception = env->FindClass("java/lang/IllegalArgumentException");
        if (exception != nullptr) {
            env->ThrowNew(exception, "Reaper expression must contain 1..4096 UTF-8 bytes");
        }
        return 0;
    }

    const char *source = env->GetStringUTFChars(expression, nullptr);
    if (source == nullptr) {
        return 0;
    }

    char diagnostic[256] = {0};
    int64_t value = 0;
    int32_t reaper_status = 0;
    const uint64_t timestamp = timestamp_ns > 0
        ? static_cast<uint64_t>(timestamp_ns)
        : UINT64_C(0);

    const dak_continuum_result status = dak_continuum_evaluate_reaper_i64(
        store,
        source,
        static_cast<uint64_t>(source_bytes),
        timestamp,
        &value,
        &reaper_status,
        diagnostic,
        sizeof(diagnostic));
    env->ReleaseStringUTFChars(expression, source);

    if (status != DAK_CONTINUUM_OK) {
        const char *message = diagnostic[0] != '\0'
            ? diagnostic
            : "Reaper rejected the bounded signed-i64 expression";
        jclass exception = env->FindClass(
            status == DAK_CONTINUUM_OUT_OF_RANGE
                ? "java/lang/ArithmeticException"
                : "java/lang/IllegalArgumentException");
        if (exception != nullptr) {
            env->ThrowNew(exception, message);
        }
        return 0;
    }

    return static_cast<jlong>(value);
}


extern "C" JNIEXPORT jlongArray JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeRenderVentuPreview(
    JNIEnv *env, jobject, jlong handle, jint style, jint bpm,
    jint bars, jint sample_rate, jint seed, jlong timestamp_ns)
{
    dak_global_state_store *store = store_from_handle(handle);
    if (store == nullptr) {
        throw_state_error(env, "DAK_CONTINUUM_VENTU_INVALID_ARGUMENT");
        return nullptr;
    }

    dak_ventu_preview_request_v1 request{};
    request.struct_size = static_cast<uint32_t>(sizeof(request));
    request.style = style < 0 ? UINT32_MAX : static_cast<uint32_t>(style);
    request.sample_rate_hz = sample_rate < 0 ? 0u : static_cast<uint32_t>(sample_rate);
    request.bars = bars < 0 ? 0u : static_cast<uint32_t>(bars);
    request.bpm = bpm < 0 ? 0u : static_cast<uint32_t>(bpm);
    request.seed = static_cast<int32_t>(seed);

    dak_ventu_preview_info_v1 info{};
    const uint64_t timestamp = timestamp_ns > 0
        ? static_cast<uint64_t>(timestamp_ns)
        : UINT64_C(0);
    const dak_continuum_result status =
        dak_ventu_preview_render(store, &request, timestamp, &info);
    if (status != DAK_CONTINUUM_OK) {
        jclass exception = env->FindClass(
            status == DAK_CONTINUUM_NO_MEMORY
                ? "java/lang/OutOfMemoryError"
                : "java/lang/IllegalArgumentException");
        if (exception != nullptr) {
            env->ThrowNew(exception, "VentuSample rejected or could not render the bounded offline preview");
        }
        return nullptr;
    }

    const jlong values[5] = {
        static_cast<jlong>(info.token),
        static_cast<jlong>(info.generation),
        static_cast<jlong>(info.frame_count),
        static_cast<jlong>(info.sample_rate_hz),
        static_cast<jlong>(info.channels)
    };
    jlongArray result = env->NewLongArray(5);
    if (result == nullptr) {
        (void)dak_ventu_preview_release(store, info.token, info.generation, timestamp);
        return nullptr;
    }
    env->SetLongArrayRegion(result, 0, 5, values);
    return result;
}

extern "C" JNIEXPORT jdoubleArray JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeVentuPreviewLevels(
    JNIEnv *env, jobject, jlong handle, jlong token, jlong generation)
{
    dak_global_state_store *store = store_from_handle(handle);
    dak_global_state_view view{};
    if (store == nullptr ||
        dak_global_state_acquire(store, &view) != DAK_CONTINUUM_OK) {
        throw_state_error(env, "DAK_CONTINUUM_VENTU_STATE_UNAVAILABLE");
        return nullptr;
    }

    const dak_audio_snapshot_v1 *audio = &view.snapshot->audio;
    const bool matches =
        audio->status == static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE) &&
        audio->buffer_token == static_cast<uint64_t>(token) &&
        audio->buffer_generation == static_cast<uint64_t>(generation) &&
        (audio->valid_fields & DAK_AUDIO_FIELD_LEVELS) != 0u;
    const jdouble levels[2] = {
        matches ? static_cast<jdouble>(audio->peak) : 0.0,
        matches ? static_cast<jdouble>(audio->rms) : 0.0
    };
    const dak_continuum_result released = dak_global_state_release(&view);
    if (released != DAK_CONTINUUM_OK || !matches) {
        throw_state_error(env, "DAK_CONTINUUM_VENTU_PREVIEW_STALE");
        return nullptr;
    }

    jdoubleArray result = env->NewDoubleArray(2);
    if (result != nullptr) {
        env->SetDoubleArrayRegion(result, 0, 2, levels);
    }
    return result;
}

extern "C" JNIEXPORT jobject JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativePinVentuPcm(
    JNIEnv *env, jobject, jlong, jlong token, jlong generation)
{
    const float *samples = nullptr;
    uint64_t sample_count = 0u;
    const dak_continuum_result status = dak_ventu_preview_pin(
        static_cast<uint64_t>(token),
        static_cast<uint64_t>(generation),
        &samples,
        &sample_count);
    if (status != DAK_CONTINUUM_OK || samples == nullptr ||
        sample_count > static_cast<uint64_t>(std::numeric_limits<jlong>::max()) / sizeof(float)) {
        throw_state_error(env, "DAK_CONTINUUM_VENTU_BUFFER_PIN_FAILED");
        return nullptr;
    }

    const jlong bytes = static_cast<jlong>(sample_count * sizeof(float));
    jobject buffer = env->NewDirectByteBuffer(
        const_cast<float *>(samples),
        bytes);
    if (buffer == nullptr) {
        (void)dak_ventu_preview_unpin(static_cast<uint64_t>(token), static_cast<uint64_t>(generation));
    }
    return buffer;
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeUnpinVentuPcm(
    JNIEnv *env, jobject, jlong, jlong token, jlong generation)
{
    const dak_continuum_result status = dak_ventu_preview_unpin(
        static_cast<uint64_t>(token),
        static_cast<uint64_t>(generation));
    if (status != DAK_CONTINUUM_OK) {
        throw_state_error(env, "DAK_CONTINUUM_VENTU_BUFFER_UNPIN_FAILED");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeReleaseVentuPreview(
    JNIEnv *env, jobject, jlong handle, jlong token, jlong generation, jlong timestamp_ns)
{
    dak_global_state_store *store = store_from_handle(handle);
    const uint64_t timestamp = timestamp_ns > 0
        ? static_cast<uint64_t>(timestamp_ns)
        : UINT64_C(0);
    const dak_continuum_result status = dak_ventu_preview_release(
        store,
        static_cast<uint64_t>(token),
        static_cast<uint64_t>(generation),
        timestamp);
    if (status != DAK_CONTINUUM_OK) {
        throw_state_error(env, "DAK_CONTINUUM_VENTU_PREVIEW_RELEASE_FAILED");
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeRefreshProcessorSnapshot(
    JNIEnv *, jobject, jlong handle, jlong timestamp_ns)
{
    dak_global_state_store *store = store_from_handle(handle);
    if (store == nullptr) {
        return static_cast<jint>(DAK_CONTINUUM_INVALID_ARGUMENT);
    }
    const uint64_t timestamp = timestamp_ns > 0
        ? static_cast<uint64_t>(timestamp_ns)
        : UINT64_C(0);
    return static_cast<jint>(dak_continuum_refresh_pytyliki(store, timestamp));
}

extern "C" JNIEXPORT jintArray JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativeLayoutOffsets(
    JNIEnv *env, jobject)
{
    uint32_t offsets[DAK_LAYOUT_OFFSET_COUNT]{};
    if (dak_global_state_layout_offsets(offsets, DAK_LAYOUT_OFFSET_COUNT) != DAK_CONTINUUM_OK) {
        throw_state_error(env, "DAK_CONTINUUM_LAYOUT_UNAVAILABLE");
        return nullptr;
    }

    jintArray result = env->NewIntArray(static_cast<jsize>(DAK_LAYOUT_OFFSET_COUNT));
    if (result == nullptr) {
        return nullptr;
    }

    jint values[DAK_LAYOUT_OFFSET_COUNT]{};
    for (size_t index = 0u; index < DAK_LAYOUT_OFFSET_COUNT; ++index) {
        values[index] = static_cast<jint>(offsets[index]);
    }
    env->SetIntArrayRegion(result, 0, static_cast<jsize>(DAK_LAYOUT_OFFSET_COUNT), values);
    return result;
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeContinuumState_nativePublishDeviceContext(
    JNIEnv *env,
    jobject,
    jlong handle,
    jint width_px,
    jint height_px,
    jint density_dpi,
    jboolean hardware_keyboard,
    jboolean pointing_device,
    jboolean external_display,
    jint battery_percent,
    jboolean charging,
    jint thermal_state,
    jboolean reduced_motion)
{
    dak_global_state_store *store = store_from_handle(handle);
    if (store == nullptr) {
        return static_cast<jint>(DAK_CONTINUUM_INVALID_ARGUMENT);
    }
    if (width_px <= 0 || height_px <= 0 || density_dpi <= 0 ||
        width_px > 32768 || height_px > 32768 ||
        (battery_percent < -1 || battery_percent > 100) ||
        (thermal_state < -1 || thermal_state > static_cast<jint>(DAK_THERMAL_SHUTDOWN))) {
        return static_cast<jint>(DAK_CONTINUUM_OUT_OF_RANGE);
    }

    dak_device_context_v1 context{};
    context.struct_size = static_cast<uint32_t>(sizeof(context));
    context.status = static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE);
    context.valid_fields =
        DAK_DEVICE_FIELD_DISPLAY |
        DAK_DEVICE_FIELD_DENSITY |
        DAK_DEVICE_FIELD_KEYBOARD |
        DAK_DEVICE_FIELD_POINTER |
        DAK_DEVICE_FIELD_EXTERNAL_DISPLAY |
        DAK_DEVICE_FIELD_REDUCED_MOTION;
    context.width_px = static_cast<uint32_t>(width_px);
    context.height_px = static_cast<uint32_t>(height_px);
    context.density_dpi = static_cast<uint32_t>(density_dpi);
    context.hardware_keyboard = hardware_keyboard == JNI_TRUE ? 1u : 0u;
    context.pointing_device = pointing_device == JNI_TRUE ? 1u : 0u;
    context.external_display = external_display == JNI_TRUE ? 1u : 0u;
    context.reduce_motion = reduced_motion == JNI_TRUE ? 1u : 0u;

    if (battery_percent >= 0) {
        context.valid_fields |= DAK_DEVICE_FIELD_BATTERY;
        context.battery_percent = static_cast<uint32_t>(battery_percent);
        context.charging = charging == JNI_TRUE ? 1u : 0u;
    }
    if (thermal_state >= 0) {
        context.valid_fields |= DAK_DEVICE_FIELD_THERMAL;
        context.thermal_state = static_cast<uint32_t>(thermal_state);
    }

    return static_cast<jint>(dak_global_state_publish_device(store, &context));
}


#include <memento/rift.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace {

struct memento_mobile_workspace {
    std::mutex mutex;
    rift_workspace workspace{};
    std::string path;
};

memento_mobile_workspace *memento_from_handle(jlong handle)
{
    if (handle == 0) return nullptr;
    return reinterpret_cast<memento_mobile_workspace *>(static_cast<uintptr_t>(handle));
}

jlong memento_handle_to_long(memento_mobile_workspace *workspace)
{
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(workspace));
}

void throw_memento(JNIEnv *env, const char *class_name, const char *message)
{
    jclass exception = env->FindClass(class_name);
    if (exception != nullptr) env->ThrowNew(exception, message);
}

/* Convert UTF-16 explicitly: JNI's modified UTF-8 is not valid UTF-8 for NUL
 * and supplementary code points, while the RIFT Capsule stores UTF-8 bytes. */
bool copy_java_utf8(JNIEnv *env, jstring source, char *destination, size_t capacity)
{
    if (source == nullptr || destination == nullptr || capacity == 0u) return false;
    const jsize length = env->GetStringLength(source);
    const jchar *units = env->GetStringChars(source, nullptr);
    if (units == nullptr) return false;

    size_t written = 0u;
    bool valid = true;
    for (jsize index = 0; index < length && valid; ++index) {
        uint32_t codepoint = static_cast<uint32_t>(units[index]);
        if (codepoint == 0u) {
            valid = false;
            break;
        }
        if (codepoint >= 0xd800u && codepoint <= 0xdbffu) {
            if (index + 1 >= length) {
                valid = false;
                break;
            }
            const uint32_t low = static_cast<uint32_t>(units[index + 1]);
            if (low < 0xdc00u || low > 0xdfffu) {
                valid = false;
                break;
            }
            codepoint = 0x10000u + ((codepoint - 0xd800u) << 10u) + (low - 0xdc00u);
            ++index;
        } else if (codepoint >= 0xdc00u && codepoint <= 0xdfffu) {
            valid = false;
            break;
        }

        char bytes[4];
        size_t count = 0u;
        if (codepoint <= 0x7fu) {
            bytes[0] = static_cast<char>(codepoint);
            count = 1u;
        } else if (codepoint <= 0x7ffu) {
            bytes[0] = static_cast<char>(0xc0u | (codepoint >> 6u));
            bytes[1] = static_cast<char>(0x80u | (codepoint & 0x3fu));
            count = 2u;
        } else if (codepoint <= 0xffffu) {
            bytes[0] = static_cast<char>(0xe0u | (codepoint >> 12u));
            bytes[1] = static_cast<char>(0x80u | ((codepoint >> 6u) & 0x3fu));
            bytes[2] = static_cast<char>(0x80u | (codepoint & 0x3fu));
            count = 3u;
        } else {
            bytes[0] = static_cast<char>(0xf0u | (codepoint >> 18u));
            bytes[1] = static_cast<char>(0x80u | ((codepoint >> 12u) & 0x3fu));
            bytes[2] = static_cast<char>(0x80u | ((codepoint >> 6u) & 0x3fu));
            bytes[3] = static_cast<char>(0x80u | (codepoint & 0x3fu));
            count = 4u;
        }

        if (count >= capacity || written > capacity - count - 1u) {
            valid = false;
            break;
        }
        std::memcpy(destination + written, bytes, count);
        written += count;
    }

    env->ReleaseStringChars(source, units);
    if (!valid) return false;
    destination[written] = '\0';
    return true;
}

jstring new_java_string_utf8(JNIEnv *env, const std::string &value)
{
    std::vector<jchar> utf16;
    utf16.reserve(value.size());
    const auto *bytes = reinterpret_cast<const unsigned char *>(value.data());
    size_t index = 0u;
    while (index < value.size()) {
        uint32_t codepoint = 0u;
        size_t width = 0u;
        const unsigned char first = bytes[index];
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
            throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_CAPSULE_CONTAINS_INVALID_UTF8");
            return nullptr;
        }
        if (index + width > value.size()) {
            throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_CAPSULE_CONTAINS_TRUNCATED_UTF8");
            return nullptr;
        }
        for (size_t offset = 1u; offset < width; ++offset) {
            const unsigned char continuation = bytes[index + offset];
            if ((continuation & 0xc0u) != 0x80u) {
                throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_CAPSULE_CONTAINS_INVALID_UTF8");
                return nullptr;
            }
            codepoint = (codepoint << 6u) | static_cast<uint32_t>(continuation & 0x3fu);
        }
        const uint32_t minimum = width == 1u ? 0u :
            width == 2u ? 0x80u :
            width == 3u ? 0x800u : 0x10000u;
        if (codepoint < minimum || codepoint > 0x10ffffu ||
            (codepoint >= 0xd800u && codepoint <= 0xdfffu)) {
            throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_CAPSULE_CONTAINS_NONCANONICAL_UTF8");
            return nullptr;
        }
        if (codepoint <= 0xffffu) {
            utf16.push_back(static_cast<jchar>(codepoint));
        } else {
            const uint32_t scalar = codepoint - 0x10000u;
            utf16.push_back(static_cast<jchar>(0xd800u + (scalar >> 10u)));
            utf16.push_back(static_cast<jchar>(0xdc00u + (scalar & 0x3ffu)));
        }
        index += width;
    }
    if (utf16.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_JSON_RESULT_TOO_LARGE");
        return nullptr;
    }
    return env->NewString(utf16.data(), static_cast<jsize>(utf16.size()));
}

void append_json_string(std::string &output, const char *value)
{
    static constexpr char hex[] = "0123456789abcdef";
    output.push_back('"');
    if (value != nullptr) {
        for (const unsigned char ch : std::string(value)) {
            switch (ch) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default:
                if (ch < 0x20u) {
                    output += "\\u00";
                    output.push_back(hex[(ch >> 4u) & 0x0fu]);
                    output.push_back(hex[ch & 0x0fu]);
                } else {
                    output.push_back(static_cast<char>(ch));
                }
                break;
            }
        }
    }
    output.push_back('"');
}

bool persist_candidate(
    JNIEnv *env,
    memento_mobile_workspace *owner,
    const rift_workspace &candidate)
{
    const rift_result result = rift_workspace_save(owner->path.c_str(), &candidate);
    if (result != RIFT_OK) {
        const std::string message = "MEMENTO_CAPSULE_SAVE_FAILED: " + std::string(rift_result_name(result));
        throw_memento(env, "java/io/IOException", message.c_str());
        return false;
    }
    owner->workspace = candidate;
    return true;
}

std::string sticker_json(const rift_sticker &sticker)
{
    std::string output = "{";
    output += "\"id\":";
    append_json_string(output, sticker.id);
    output += ",\"title\":";
    append_json_string(output, sticker.title);
    output += ",\"body\":";
    append_json_string(output, sticker.body);
    output += ",\"type\":" + std::to_string(static_cast<unsigned>(sticker.type));
    output += ",\"status\":" + std::to_string(static_cast<unsigned>(sticker.status));
    output += ",\"priority\":" + std::to_string(sticker.priority);
    output += ",\"createdMs\":" + std::to_string(sticker.created_ms);
    output += ",\"updatedMs\":" + std::to_string(sticker.updated_ms);
    output += ",\"dueEpochMs\":" + std::to_string(sticker.due_epoch_ms);
    output += "}";
    return output;
}

} // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_MementoRiftStore_nativeCreate(
    JNIEnv *env, jobject, jstring path_value)
{
    char path[512]{};
    if (!copy_java_utf8(env, path_value, path, sizeof(path)) || path[0] == '\0') {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_CAPSULE_PATH_INVALID");
        return 0;
    }

    std::unique_ptr<memento_mobile_workspace> owner(
        new (std::nothrow) memento_mobile_workspace());
    if (!owner) {
        throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_WORKSPACE_ALLOCATION_FAILED");
        return 0;
    }
    owner->path.assign(path);

    struct stat file_info {};
    if (::stat(path, &file_info) == 0) {
        if (!S_ISREG(file_info.st_mode)) {
            throw_memento(env, "java/io/IOException", "MEMENTO_CAPSULE_PATH_IS_NOT_A_FILE");
            return 0;
        }
        const rift_result loaded = rift_workspace_load(path, &owner->workspace);
        if (loaded != RIFT_OK) {
            const std::string message = "MEMENTO_CAPSULE_LOAD_FAILED: " + std::string(rift_result_name(loaded));
            throw_memento(env, "java/io/IOException", message.c_str());
            return 0;
        }
    } else {
        if (errno != ENOENT) {
            throw_memento(env, "java/io/IOException", "MEMENTO_CAPSULE_STAT_FAILED");
            return 0;
        }
        rift_workspace_init(&owner->workspace);
        const rift_result saved = rift_workspace_save(path, &owner->workspace);
        if (saved != RIFT_OK) {
            const std::string message = "MEMENTO_CAPSULE_INITIALIZE_FAILED: " + std::string(rift_result_name(saved));
            throw_memento(env, "java/io/IOException", message.c_str());
            return 0;
        }
    }
    return memento_handle_to_long(owner.release());
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_MementoRiftStore_nativeClose(
    JNIEnv *, jobject, jlong handle)
{
    delete memento_from_handle(handle);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_ivanvhs_dakanthem_MementoRiftStore_nativeSnapshot(
    JNIEnv *env, jobject, jlong handle, jstring query_value)
{
    memento_mobile_workspace *owner = memento_from_handle(handle);
    if (owner == nullptr) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_WORKSPACE_CLOSED");
        return nullptr;
    }

    char query_text[512]{};
    if (query_value != nullptr &&
        !copy_java_utf8(env, query_value, query_text, sizeof(query_text))) {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_QUERY_INVALID");
        return nullptr;
    }

    try {
        std::lock_guard<std::mutex> lock(owner->mutex);
        const rift_query query{
            query_text[0] == '\0' ? nullptr : query_text,
            nullptr,
            -1,
            -1,
            -1,
            -1
        };
        const rift_sticker *matches[RIFT_MAX_RESULTS]{};
        const size_t count = rift_workspace_query(
            &owner->workspace, &query, matches, RIFT_MAX_RESULTS);
        std::string output = "{\"revision\":" + std::to_string(owner->workspace.revision);
        output += ",\"count\":" + std::to_string(count) + ",\"items\":[";
        const size_t bounded_count = count < RIFT_MAX_RESULTS ? count : RIFT_MAX_RESULTS;
        for (size_t index = 0u; index < bounded_count; ++index) {
            if (index > 0u) output.push_back(',');
            output += sticker_json(*matches[index]);
        }
        output += "]}";
        return new_java_string_utf8(env, output);
    } catch (const std::bad_alloc &) {
        throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_SNAPSHOT_ALLOCATION_FAILED");
        return nullptr;
    } catch (...) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_SNAPSHOT_FAILED");
        return nullptr;
    }
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_MementoRiftStore_nativeAdd(
    JNIEnv *env, jobject, jlong handle,
    jstring id_value, jstring title_value, jstring body_value,
    jint type, jint priority, jlong created_ms, jlong due_epoch_ms)
{
    memento_mobile_workspace *owner = memento_from_handle(handle);
    if (owner == nullptr) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_WORKSPACE_CLOSED");
        return -1;
    }
    if (created_ms < 0 || due_epoch_ms < 0 || type < 0 || type > 2 ||
        priority < 0 || priority > 10) {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_RECORD_METADATA_INVALID");
        return -1;
    }

    rift_sticker sticker{};
    if (!copy_java_utf8(env, id_value, sticker.id, sizeof(sticker.id)) ||
        !copy_java_utf8(env, title_value, sticker.title, sizeof(sticker.title)) ||
        !copy_java_utf8(env, body_value, sticker.body, sizeof(sticker.body))) {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_TEXT_INVALID_OR_TOO_LONG");
        return -1;
    }
    sticker.type = static_cast<uint8_t>(type);
    sticker.status = static_cast<uint8_t>(RIFT_STATUS_ACTIVE);
    sticker.priority = static_cast<int>(priority);
    sticker.created_ms = static_cast<uint64_t>(created_ms);
    sticker.updated_ms = static_cast<uint64_t>(created_ms);
    sticker.due_epoch_ms = static_cast<uint64_t>(due_epoch_ms);
    sticker.mass = 1.0;

    try {
        std::lock_guard<std::mutex> lock(owner->mutex);
        std::unique_ptr<rift_workspace> candidate(
            new (std::nothrow) rift_workspace(owner->workspace));
        if (!candidate) {
            throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_TRANSACTION_ALLOCATION_FAILED");
            return -1;
        }
        const rift_result added = rift_workspace_add(candidate.get(), &sticker);
        if (added != RIFT_OK) {
            const std::string message = "MEMENTO_ADD_REJECTED: " + std::string(rift_result_name(added));
            throw_memento(env, "java/lang/IllegalArgumentException", message.c_str());
            return -1;
        }
        if (!persist_candidate(env, owner, *candidate)) return -1;
        return static_cast<jlong>(owner->workspace.revision);
    } catch (const std::bad_alloc &) {
        throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_TRANSACTION_ALLOCATION_FAILED");
        return -1;
    } catch (...) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_ADD_FAILED");
        return -1;
    }
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_MementoRiftStore_nativeTransition(
    JNIEnv *env, jobject, jlong handle,
    jstring id_value, jint target_status, jlong event_time_ms)
{
    memento_mobile_workspace *owner = memento_from_handle(handle);
    if (owner == nullptr) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_WORKSPACE_CLOSED");
        return -1;
    }
    if (target_status < 0 || target_status > 2 || event_time_ms < 0) {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_TRANSITION_ARGUMENT_INVALID");
        return -1;
    }
    char id[ RIFT_ID_CAP ]{};
    if (!copy_java_utf8(env, id_value, id, sizeof(id))) {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_ID_INVALID");
        return -1;
    }

    try {
        std::lock_guard<std::mutex> lock(owner->mutex);
        std::unique_ptr<rift_workspace> candidate(
            new (std::nothrow) rift_workspace(owner->workspace));
        if (!candidate) {
            throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_TRANSACTION_ALLOCATION_FAILED");
            return -1;
        }
        const rift_result transitioned = rift_workspace_transition(
            candidate.get(), id, static_cast<rift_status>(target_status),
            static_cast<uint64_t>(event_time_ms));
        if (transitioned != RIFT_OK) {
            const std::string message = "MEMENTO_TRANSITION_REJECTED: " + std::string(rift_result_name(transitioned));
            throw_memento(env, "java/lang/IllegalArgumentException", message.c_str());
            return -1;
        }
        if (!persist_candidate(env, owner, *candidate)) return -1;
        return static_cast<jlong>(owner->workspace.revision);
    } catch (const std::bad_alloc &) {
        throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_TRANSACTION_ALLOCATION_FAILED");
        return -1;
    } catch (...) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_TRANSITION_FAILED");
        return -1;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_ivanvhs_dakanthem_MementoRiftStore_nativeNotifications(
    JNIEnv *env, jobject, jlong handle, jlong now_ms, jlong horizon_ms)
{
    memento_mobile_workspace *owner = memento_from_handle(handle);
    if (owner == nullptr) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_WORKSPACE_CLOSED");
        return nullptr;
    }
    if (now_ms < 0 || horizon_ms < 0) {
        throw_memento(env, "java/lang/IllegalArgumentException", "MEMENTO_TIME_WINDOW_INVALID");
        return nullptr;
    }

    try {
        std::lock_guard<std::mutex> lock(owner->mutex);
        rift_notification notifications[RIFT_MAX_RESULTS]{};
        const size_t count = rift_workspace_notifications(
            &owner->workspace,
            static_cast<uint64_t>(now_ms),
            static_cast<uint64_t>(horizon_ms),
            notifications,
            RIFT_MAX_RESULTS);
        const size_t bounded_count = count < RIFT_MAX_RESULTS ? count : RIFT_MAX_RESULTS;
        std::string output = "[";
        for (size_t index = 0u; index < bounded_count; ++index) {
            const rift_notification &item = notifications[index];
            if (index > 0u) output.push_back(',');
            output += "{\"id\":";
            append_json_string(output, item.sticker_id);
            output += ",\"title\":";
            append_json_string(output, item.title);
            output += ",\"dueEpochMs\":" + std::to_string(item.due_epoch_ms);
            output += ",\"remainingMs\":" + std::to_string(item.remaining_ms);
            output += ",\"overdue\":";
            output += item.overdue != 0u ? "true" : "false";
            output += ",\"urgency\":" + std::to_string(static_cast<unsigned>(item.urgency));
            output += "}";
        }
        output += "]";
        return new_java_string_utf8(env, output);
    } catch (const std::bad_alloc &) {
        throw_memento(env, "java/lang/OutOfMemoryError", "MEMENTO_NOTIFICATION_ALLOCATION_FAILED");
        return nullptr;
    } catch (...) {
        throw_memento(env, "java/lang/IllegalStateException", "MEMENTO_NOTIFICATION_PROJECTION_FAILED");
        return nullptr;
    }
}
