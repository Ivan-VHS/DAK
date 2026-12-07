#include <jni.h>
#include <dak/mobile/capability.h>
#include <cstdint>
#include <cstdlib>

namespace {
dak_mobile_cap_session *session_from_handle(jlong handle)
{
    if (handle == 0) return nullptr;
    return reinterpret_cast<dak_mobile_cap_session *>(static_cast<uintptr_t>(handle));
}
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeCreate(
    JNIEnv *, jobject, jlong epoch)
{
    dak_mobile_cap_session *session;
    if (epoch <= 0) return 0;
    session = static_cast<dak_mobile_cap_session *>(std::calloc(1u, sizeof(*session)));
    if (session == nullptr) return 0;
    if (dak_mobile_cap_session_init(session, static_cast<uint64_t>(epoch)) != DAK_MOBILE_CAP_OK) {
        std::free(session);
        return 0;
    }
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(session));
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeGrant(
    JNIEnv *env, jobject, jlong handle, jstring capability, jlong expiry, jint limit)
{
    dak_mobile_cap_session *session = session_from_handle(handle);
    const char *id;
    dak_mobile_cap_status status;
    if (session == nullptr || capability == nullptr || expiry < 0 || limit < 0) {
        return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    }
    id = env->GetStringUTFChars(capability, nullptr);
    if (id == nullptr) return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    status = dak_mobile_cap_grant(session, id, static_cast<uint64_t>(expiry), static_cast<uint32_t>(limit));
    env->ReleaseStringUTFChars(capability, id);
    return static_cast<jint>(status);
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeAuthorize(
    JNIEnv *env, jobject, jlong handle, jstring capability, jlong epoch, jlong now, jlong payloadBytes)
{
    dak_mobile_cap_session *session = session_from_handle(handle);
    const char *id;
    dak_mobile_cap_status status;
    if (session == nullptr || capability == nullptr || epoch < 0 || now < 0 || payloadBytes < 0) {
        return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    }
    id = env->GetStringUTFChars(capability, nullptr);
    if (id == nullptr) return static_cast<jint>(DAK_MOBILE_CAP_INVALID_ARGUMENT);
    status = dak_mobile_cap_authorize(session, id, static_cast<uint64_t>(epoch),
        static_cast<uint64_t>(now), static_cast<size_t>(payloadBytes));
    env->ReleaseStringUTFChars(capability, id);
    return static_cast<jint>(status);
}

extern "C" JNIEXPORT jint JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeRevokeAll(
    JNIEnv *, jobject, jlong handle)
{
    return static_cast<jint>(dak_mobile_cap_revoke_all(session_from_handle(handle)));
}

extern "C" JNIEXPORT void JNICALL
Java_org_ivanvhs_dakanthem_NativeCapabilitySession_nativeDestroy(
    JNIEnv *, jobject, jlong handle)
{
    std::free(session_from_handle(handle));
}
