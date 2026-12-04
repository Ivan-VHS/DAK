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
