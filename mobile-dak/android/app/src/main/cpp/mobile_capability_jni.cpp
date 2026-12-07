#include <jni.h>
#include <dak/mobile/capability.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>

namespace {
constexpr size_t kSessionSlots = 8u;
std::array<dak_mobile_cap_session, kSessionSlots> sessions{};
std::array<bool, kSessionSlots> occupied{};
std::mutex sessions_mutex;

bool decode_handle(jlong handle, size_t *out_slot)
{
    if (out_slot == nullptr || handle <= 0 ||
        static_cast<uint64_t>(handle) > static_cast<uint64_t>(kSessionSlots)) {
        return false;
    }
    *out_slot = static_cast<size_t>(handle - 1);
    return true;
}
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeCreate(
    JNIEnv *, jobject, jlong epoch)
{
    size_t i;
    if (epoch <= 0) return 0;
    std::lock_guard<std::mutex> lock(sessions_mutex);
    for (i = 0u; i < kSessionSlots; ++i) {
        if (!occupied[i] &&
            dak_mobile_cap_session_init(&sessions[i], static_cast<uint64_t>(epoch)) ==
                DAK_MOBILE_CAP_OK) {
            occupied[i] = true;
            return static_cast<jlong>(i + 1u);
        }
    }
    return 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeGrant(
    JNIEnv *env, jobject, jlong handle, jstring capability, jlong expiry, jint limit)
{
    size_t slot;
    const char *id;
    dak_mobile_cap_status status;
    if (capability == nullptr || expiry < 0 || limit < 0 ||
        !decode_handle(handle, &slot)) {
        return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    }
    id = env->GetStringUTFChars(capability, nullptr);
    if (id == nullptr) return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    {
        std::lock_guard<std::mutex> lock(sessions_mutex);
        status = occupied[slot]
            ? dak_mobile_cap_grant(&sessions[slot], id, static_cast<uint64_t>(expiry),
                static_cast<uint32_t>(limit))
            : DAK_MOBILE_CAP_INVALID_ARGUMENT;
    }
    env->ReleaseStringUTFChars(capability, id);
    return static_cast<jint>(status);
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeAuthorize(
    JNIEnv *env, jobject, jlong handle, jstring capability,
    jlong epoch, jlong now, jlong payload_bytes)
{
    size_t slot;
    const char *id;
    dak_mobile_cap_status status;
    if (capability == nullptr || epoch < 0 || now < 0 || payload_bytes < 0 ||
        !decode_handle(handle, &slot) ||
        static_cast<uint64_t>(payload_bytes) >
            static_cast<uint64_t>(DAK_MOBILE_CAP_MAX_PAYLOAD_BYTES) + 1u) {
        return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    }
    id = env->GetStringUTFChars(capability, nullptr);
    if (id == nullptr) return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    {
        std::lock_guard<std::mutex> lock(sessions_mutex);
        status = occupied[slot]
            ? dak_mobile_cap_authorize(&sessions[slot], id, static_cast<uint64_t>(epoch),
                static_cast<uint64_t>(now), static_cast<size_t>(payload_bytes))
            : DAK_MOBILE_CAP_INVALID_ARGUMENT;
    }
    env->ReleaseStringUTFChars(capability, id);
    return static_cast<jint>(status);
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeRevokeAll(
    JNIEnv *, jobject, jlong handle)
{
    size_t slot;
    if (!decode_handle(handle, &slot)) return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    std::lock_guard<std::mutex> lock(sessions_mutex);
    return static_cast<jint>(occupied[slot]
        ? dak_mobile_cap_revoke_all(&sessions[slot])
        : DAK_MOBILE_CAP_INVALID_ARGUMENT);
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeDestroy(
    JNIEnv *, jobject, jlong handle)
{
    size_t slot;
    if (!decode_handle(handle, &slot)) return;
    std::lock_guard<std::mutex> lock(sessions_mutex);
    if (occupied[slot]) {
        std::memset(&sessions[slot], 0, sizeof(sessions[slot]));
        occupied[slot] = false;
    }
}
